// ReSharper disable CppTooWideScopeInitStatement
// ReSharper disable CppUseStructuredBinding
#include "runtime/interpreter.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <ostream>
#include <istream>
#include <fstream>
#include <sstream>
#include <locale>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <variant>

namespace {
bool isBuiltin(const std::string& name) {
  return name == "readLine" || name == "readNumber" || name == "readText" || name == "writeText";
}

Interpreter::Value& lookupField(Interpreter::Value& object, const std::string& field,
                                const bool allowUninitialized = false) {
  auto* structure = std::get_if<minilang::StructValue>(&object);
  if (!structure) throw std::invalid_argument("Ошибка выполнения: поле доступно только у структуры");
  auto& fields = structure->get().fields;
  if (!fields.containsKey(field)) throw std::invalid_argument("Ошибка выполнения: неизвестное поле: " + field);
  auto& value = fields.at(field);
  if (!allowUninitialized && std::holds_alternative<minilang::UninitializedField>(value)) {
    throw std::invalid_argument("Ошибка выполнения: поле не инициализировано: " + field);
  }
  return value;
}

std::string formatValue(const Interpreter::Value& value) {
  if (const auto* number = std::get_if<double>(&value)) {
    char buffer[128];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), *number);
    if (result.ec != std::errc{}) {
      throw std::runtime_error("Ошибка выполнения: не удалось вывести число");
    }
    std::string text(buffer, result.ptr);
    if (std::isfinite(*number) && text.find('.') == std::string::npos) {
      const auto exponent = text.find_first_of("eE");
      text.insert(exponent == std::string::npos ? text.size() : exponent, ".0");
    }
    return text;
  }
  if (const auto* boolean = std::get_if<bool>(&value)) return *boolean ? "true" : "false";
  if (const auto* text = std::get_if<std::string>(&value)) return *text;
  throw std::invalid_argument("Ошибка выполнения: вывод структуры не поддерживается");
}

Interpreter::Value applyNumericOperation(const TokenType operation, const double left, const double right) {
  switch (operation) {
    case TokenType::Plus: return left + right;
    case TokenType::Minus: return left - right;
    case TokenType::Star: return left * right;
    case TokenType::Slash:
      if (right == 0.0) throw std::invalid_argument("Ошибка выполнения: деление на ноль");
      return left / right;
    case TokenType::Percent: {
      if (right == 0.0) throw std::invalid_argument("Ошибка выполнения: деление на ноль");
      if (!std::isfinite(left) || !std::isfinite(right) || std::trunc(left) != left || std::trunc(right) != right ||
          left < static_cast<double>(INT64_MIN) || left >= -static_cast<double>(INT64_MIN) ||
          right < static_cast<double>(INT64_MIN) || right >= -static_cast<double>(INT64_MIN)) {
        throw std::invalid_argument("Ошибка выполнения: оператор % ожидает целые числа");
      }
      const auto lhs = static_cast<std::int64_t>(left);
      const auto rhs = static_cast<std::int64_t>(right);
      if (lhs == INT64_MIN && rhs == -1) return 0.0;
      return static_cast<double>(lhs % rhs);
    }
    case TokenType::Less: return left < right;
    case TokenType::LessEqual: return left <= right;
    case TokenType::Greater: return left > right;
    case TokenType::GreaterEqual: return left >= right;
    case TokenType::EqualEqual: return left == right;
    case TokenType::BangEqual: return left != right;
    default: throw std::invalid_argument("Ошибка выполнения: неподдерживаемый оператор");
  }
}
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& outputStream,
                          Observer* trace) {
  std::istringstream emptyInput;
  execute(statements, emptyInput, outputStream, trace);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& inputStream,
                          std::ostream& outputStream, Observer* trace) {
  FunctionTable declarations;
  StructTable structDeclarations;
  structures = &structDeclarations;
  environment.reset();
  lastValue.reset();
  currentReturn = nullptr;
  loopControl = LoopControl::None;
  functions = &declarations;
  input = &inputStream;
  output = &outputStream;
  observer = trace;

  try {
    executeStatements(statements);
  } catch (...) {
    // Поток и наблюдатель принадлежат вызывающему коду.
    functions = nullptr;
    structures = nullptr;
    input = nullptr;
    output = nullptr;
    observer = nullptr;
    lastValue.reset();
    currentReturn = nullptr;
    loopControl = LoopControl::None;
    throw;
  }
  functions = nullptr;
  structures = nullptr;
  input = nullptr;
  output = nullptr;
  observer = nullptr;
  lastValue.reset();
  currentReturn = nullptr;
  loopControl = LoopControl::None;
}

void Interpreter::executeStatements(const Array<UniquePtr<ast::Statement>>& statements) {
  for (std::size_t i = 0; i < statements.size(); ++i) {
    if (!statements[i]) throw std::invalid_argument("Ошибка выполнения: пустая инструкция");
    executeStatement(*statements[i]);
    if (currentReturn && currentReturn->has_value()) return;
    if (loopControl != LoopControl::None) return;
  }
}

void Interpreter::executeStatement(const ast::Statement& statement) {
  if (observer) observer->enterStatement(statement);
  try {
    statement.accept(*this);
  } catch (...) {
    if (observer) observer->leaveCall(nullptr);
    throw;
  }
  if (observer) observer->leaveCall(nullptr);
}

Interpreter::Value Interpreter::evaluate(const ast::Expr& expression) {
  if (observer) observer->enterExpression(expression);
  lastValue.reset();
  expression.accept(*this);
  if (!lastValue.has_value()) {
    throw std::logic_error("Ошибка выполнения: выражение не вернуло значение");
  }
  Value result = std::move(lastValue.value());
  lastValue.reset();
  if (observer) observer->leaveCall(&result);
  return result;
}

double Interpreter::lookupNumber(const std::string& name) const {
  const auto* number = std::get_if<double>(&environment.lookup(name));
  if (!number) throw std::invalid_argument("Ошибка выполнения: переменная должна быть числом: " + name);
  return *number;
}

bool Interpreter::evaluateCondition(const ast::ExpressionTree& condition, const char* instruction) {
  const auto* expression = condition.getRoot();
  if (!expression) {
    throw std::invalid_argument(std::string("Ошибка выполнения: отсутствует условие ") + instruction);
  }
  const Value value = evaluate(*expression);
  const auto* boolean = std::get_if<bool>(&value);
  if (!boolean) {
    throw std::invalid_argument(std::string("Ошибка выполнения: условие ") + instruction +
                                " должно быть логическим");
  }
  return *boolean;
}

void Interpreter::visit(const ast::StructDeclaration& node) {
  if (!structures || !functions) throw std::logic_error("Struct можно выполнять только во время execute");
  if (structures->containsKey(node.name) || functions->containsKey(node.name) || isBuiltin(node.name)) {
    throw std::invalid_argument("Ошибка выполнения: имя уже занято: " + node.name);
  }
  for (std::size_t i = 0; i < node.fields.size(); ++i) {
    for (std::size_t j = 0; j < i; ++j) {
      if (node.fields[i] == node.fields[j]) throw std::invalid_argument("Ошибка выполнения: повторное поле: " + node.fields[i]);
    }
  }
  structures->insert(node.name, &node);
}

void Interpreter::visit(const ast::FieldAccess& node) {
  if (!node.object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
  Value object = evaluate(*node.object());
  lastValue = lookupField(object, node.field);
}

Interpreter::Value& Interpreter::resolveTarget(const ast::Expr& expression, const bool allowUninitialized) {
  if (const auto* name = dynamic_cast<const ast::Identifier*>(&expression)) {
    return environment.lookupMutable(name->name);
  }
  if (const auto* field = dynamic_cast<const ast::FieldAccess*>(&expression)) {
    if (!field->object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
    return lookupField(resolveTarget(*field->object()), field->field, allowUninitialized);
  }
  throw std::invalid_argument("Ошибка выполнения: ожидался путь к полю переменной");
}

void Interpreter::visit(const ast::FieldAssignment& node) {
  if (!dynamic_cast<const ast::FieldAccess*>(node.target.getRoot()) || !node.right.getRoot()) {
    throw std::invalid_argument("Ошибка выполнения: некорректное присваивание полю");
  }
  // Вызов в правой части может заменить объект, поэтому ссылку получаем после вычисления
  Value value = evaluate(*node.right.getRoot());
  resolveTarget(*node.target.getRoot(), true) = std::move(value);
}

void Interpreter::visit(const ast::NumberLiteral& node) {
  double number = 0.0;
  const char* end = node.lexeme.data() + node.lexeme.size();
  const auto result = std::from_chars(node.lexeme.data(), end, number);
  if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(number)) {
    throw std::invalid_argument("Ошибка выполнения: некорректное число: " + node.lexeme);
  }
  lastValue = Value{number};
}

void Interpreter::visit(const ast::Identifier& node) {
  lastValue = environment.lookup(node.name);
}

void Interpreter::visit(const ast::StringLiteral& node) {
  if (node.lexeme.size() < 2 || node.lexeme.front() != '"' || node.lexeme.back() != '"') {
    throw std::invalid_argument("Ошибка выполнения: некорректный строковый литерал");
  }
  lastValue = Value{node.lexeme.substr(1, node.lexeme.size() - 2)};
}

void Interpreter::visit(const ast::Call& node) {
  const bool console = node.name == "readLine" || node.name == "readNumber";
  const bool readFile = node.name == "readText";
  const bool writeFile = node.name == "writeText";

  if (console || readFile || writeFile) {
    const std::size_t count = console ? 0 : (readFile ? 1 : 2);

    if (node.arguments.size() != count) throw std::invalid_argument("Ошибка выполнения: неверное число аргументов: " + node.name);
    
    if (console) {
      std::string line;

      if (!input || !std::getline(*input, line) || input->bad()) {
        throw std::runtime_error("Ошибка ввода: " + node.name);
      }

      if (!line.empty() && line.back() == '\r' && !input->eof()) line.pop_back();

      if (node.name == "readLine") {
        lastValue = Value{std::move(line)};
      } else {
        std::istringstream numberInput(line);
        numberInput.imbue(std::locale::classic());
        double number;
        if (!(numberInput >> number) || !std::isfinite(number)) {
          throw std::runtime_error("Ошибка ввода: readNumber ожидает число");
        }
        numberInput >> std::ws;
        if (!numberInput.eof()) throw std::runtime_error("Ошибка ввода: readNumber: лишние символы");
        lastValue = Value{number};
      }
      return;
    }

    Array<Value> arguments;

    for (std::size_t i = 0; i < count; ++i) {
      const auto* expression = node.arguments[i].getRoot();
      if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент: " + node.name);
      arguments.push_back(evaluate(*expression));
      if (!std::holds_alternative<std::string>(arguments[i])) {
        throw std::invalid_argument("Ошибка выполнения: " + node.name + " ожидает строки");
      }
    }

    const auto& path = std::get<std::string>(arguments[0]);
    const std::string error = "Ошибка выполнения: " + node.name + ": " + path;

    if (path.find('\0') != std::string::npos) throw std::runtime_error(error);

    if (readFile) {
      std::ifstream file(path, std::ios::binary);
      if (!file) throw std::runtime_error(error);
      std::string text;
      char buffer[4096];
      while (file.read(buffer, sizeof(buffer)) || file.gcount() != 0) {
        text.append(buffer, static_cast<std::size_t>(file.gcount()));
      }
      if (file.bad() || !file.eof()) throw std::runtime_error(error);
      lastValue = Value{std::move(text)};
    } else {
      std::ofstream file(path, std::ios::binary | std::ios::trunc);
      if (!file) throw std::runtime_error(error);
      const auto& text = std::get<std::string>(arguments[1]);
      file.write(text.data(), static_cast<std::streamsize>(text.size()));
      file.close();
      if (!file) throw std::runtime_error(error);
      lastValue.reset();
    }
    return;
  }
  if (structures && structures->containsKey(node.name)) {
    const auto& declaration = *structures->at(node.name);
    if (declaration.defaults.size() != 0 && declaration.defaults.size() != declaration.fields.size()) {
      throw std::invalid_argument("Ошибка выполнения: неверное число значений полей по умолчанию: " + node.name);
    }
    if (node.arguments.size() > declaration.fields.size()) {
      throw std::invalid_argument("Ошибка выполнения: неверное число аргументов структуры: " + node.name);
    }
    UniquePtr<minilang::StructInstance> instance(new minilang::StructInstance);
    instance->typeName = node.name;
    for (std::size_t i = 0; i < declaration.fields.size(); ++i) {
      const auto* argument = i < node.arguments.size() ? node.arguments[i].getRoot()
        : declaration.defaults.size() != 0 ? declaration.defaults[i].getRoot() : nullptr;
      if (i < node.arguments.size() && !argument) {
        throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент структуры: " + node.name);
      }
      instance->fields.insert(declaration.fields[i],
                             argument ? evaluate(*argument) : Value{minilang::UninitializedField{}});
    }
    lastValue = Value{minilang::StructValue(std::move(instance))};
    return;
  }
  if (!functions || !functions->containsKey(node.name)) {
    throw std::invalid_argument("Ошибка выполнения: неизвестная функция: " + node.name);
  }
  const auto& function = *functions->at(node.name);
  if (function.parameters.size() != node.arguments.size()) {
    throw std::invalid_argument("Ошибка выполнения: неверное число аргументов: " + node.name);
  }

  Array<Value> arguments;
  for (std::size_t i = 0; i < node.arguments.size(); ++i) {
    const auto* argument = node.arguments[i].getRoot();
    if (!argument) throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент функции: " + node.name);
    arguments.push_back(evaluate(*argument));
  }

  lastValue = environment.withFunctionScope(function.parameters, arguments, [&]() -> Value {
    Optional<Value> returnValue;
    // Вложенный вызов временно использует свой слот, не затрагивая результат внешнего
    struct RestoreReturn {
      Optional<Value>*& current;
      Optional<Value>* previous;
      ~RestoreReturn() { current = previous; }
    } guard{currentReturn, currentReturn};
    const LoopControl callerControl = loopControl;
    loopControl = LoopControl::None;
    currentReturn = &returnValue;
    try {
      executeStatements(function.body);
      loopControl = callerControl;
      if (returnValue.has_value()) return std::move(returnValue.value());
      if (const auto* result = function.result.getRoot()) {
        const Value value = evaluate(*result);
        loopControl = callerControl;
        return value;
      }
      throw std::invalid_argument("Ошибка выполнения: функция завершилась без return: " + node.name);
    } catch (...) {
      loopControl = callerControl;
      throw;
    }
  });
}

void Interpreter::visit(const ast::Return& node) {
  if (!currentReturn) throw std::invalid_argument("Ошибка выполнения: return вне вызова функции");
  const auto* expression = node.expression.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение return");
  // Вычисление может вызвать другую функцию, поэтому записываем результат после его завершения
  Value result = evaluate(*expression);
  *currentReturn = std::move(result);
}

void Interpreter::visit(const ast::Binary& node) {
  // Сохраняем левое значение до обхода правого: тот тоже использует lastValue.
  const Value leftValue = evaluate(*node.leftOperand());
  const Value rightValue = evaluate(*node.rightOperand());

  // holds_alternative проверяет тип внутри Value: строка с любой стороны включает конкатенацию
  if (node.operation == TokenType::Plus &&
      (std::holds_alternative<std::string>(leftValue) || std::holds_alternative<std::string>(rightValue))) {
    lastValue = formatValue(leftValue) + formatValue(rightValue);
    return;
  }

  const auto* left = std::get_if<double>(&leftValue);
  const auto* right = std::get_if<double>(&rightValue);
  if (!left || !right) {
    throw std::invalid_argument("Ошибка выполнения: оператор ожидает два числа");
  }
  lastValue = applyNumericOperation(node.operation, *left, *right);
}

void Interpreter::visit(const ast::Update& node) {
  const double previous = lookupNumber(node.variable);
  const double change = node.operation == TokenType::Increment ? 1.0 : -1.0;
  const double updated = previous + change;
  environment.assign(node.variable, updated);
  lastValue = Value{node.postfix ? previous : updated};
}

void Interpreter::visit(const ast::Function& node) {
  if (!functions) throw std::logic_error("Function можно выполнять только во время execute");
  if (functions->containsKey(node.name) || (structures && structures->containsKey(node.name)) || isBuiltin(node.name)) {
    throw std::invalid_argument("Ошибка выполнения: повторное объявление функции: " + node.name);
  }
  functions->insert(node.name, &node);
}

void Interpreter::visit(const ast::Remember& node) {
  const auto* expression = node.right.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение remember");
  if (node.operation == TokenType::Equals) {
    environment.assign(node.variable, evaluate(*expression));
    return;
  }

  // Правая часть может изменить ту же переменную, поэтому сохраняем левое значение заранее.
  const double previous = lookupNumber(node.variable);
  const Value operand = evaluate(*expression);
  const auto* number = std::get_if<double>(&operand);
  if (!number) throw std::invalid_argument("Ошибка выполнения: составное присваивание ожидает число");
  const TokenType arithmetic = node.operation == TokenType::PlusEquals ? TokenType::Plus : TokenType::Minus;
  environment.assign(node.variable, applyNumericOperation(arithmetic, previous, *number));
}

void Interpreter::visit(const ast::UpdateStatement& node) {
  const auto* expression = node.expression.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение изменения переменной");
  if (const auto* call = dynamic_cast<const ast::Call*>(expression); call && call->name == "writeText") {
    call->accept(*this);
    lastValue.reset();
    return;
  }
  evaluate(*expression);
}

void Interpreter::visit(const ast::Print& node) {
  if (!output) throw std::logic_error("Print можно выполнять только во время execute");

  const auto* expression = node.forOutput.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение print");

  const std::string text = formatValue(evaluate(*expression));
  output->write(text.data(), static_cast<std::streamsize>(text.size()));
  output->put('\n');
  if (!*output) throw std::runtime_error("Ошибка выполнения: не удалось записать результат");
}

void Interpreter::visit(const ast::When& node) {
  const bool condition = evaluateCondition(node.condition, "when");
  executeStatements(condition ? node.thenBranch : node.otherwiseBranch);
}

void Interpreter::visit(const ast::RepeatWhile& node) {
  while (evaluateCondition(node.condition, "repeat while")) {
    executeStatements(node.body);
    if (currentReturn && currentReturn->has_value()) return;
    const LoopControl control = loopControl;
    loopControl = LoopControl::None;
    if (control == LoopControl::Break) return;
  }
}

void Interpreter::visit(const ast::For& node) {
  // node.stop хранит дерево аргумента range, например 1 + 2.
  const auto* expression = node.stop.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует граница range");

  const Value value = evaluate(*expression);
  // Stop указывает на вычисленное число внутри value.
  // Если значение имеет другой тип, get_if вернёт nullptr.
  const auto* stop = std::get_if<double>(&value);

  // До 2^53 каждое значение счётчика точно представимо в double.
  constexpr double maxStop = 0x1p53;
  // isfinite исключает NaN и бесконечности. Сравнение с trunc выявляет дробную часть, abs даёт модуль.
  if (!stop || !std::isfinite(*stop) || std::trunc(*stop) != *stop || std::abs(*stop) > maxStop) {
    throw std::invalid_argument("Ошибка выполнения: граница range должна быть конечным целым числом от -2^53 до 2^53");
  }

  if (*stop <= 0.0) return;

  // Переводим проверенную границу в целое число для сравнения со счётчиком.
  const auto limit = static_cast<std::uint64_t>(*stop);

  environment.withLoopVariable(node.variable, [&](Value& counter) {
    for (std::uint64_t index = 0; index < limit; ++index) {
      counter = static_cast<double>(index);
      executeStatements(node.body);
      if (currentReturn && currentReturn->has_value()) return;
      const LoopControl control = loopControl;
      loopControl = LoopControl::None;
      if (control == LoopControl::Break) return;
    }
  });
}

void Interpreter::visit(const ast::BreakStatement&) { loopControl = LoopControl::Break; }
void Interpreter::visit(const ast::ContinueStatement&) { loopControl = LoopControl::Continue; }
