// ReSharper disable CppTooWideScopeInitStatement
#include "runtime/modules/expressionEvaluator.h"

#include "ast/statements.h"
#include "runtime/modules/structFactory.h"
#include "native/errors/nativeError.h"
#include "runtime/modules/executionContext.h"
#include "runtime/runtimeError.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <istream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <utility>
#include <variant>

namespace fluora {

namespace {
struct ArrayPath {
  std::size_t first;
  Array<std::size_t> remaining;
};

auto& arrayElementAt(auto& root, const ArrayPath& path) {
  auto* array = std::get_if<ArrayValue>(&root);
  auto index = path.first;
  for (std::size_t level = 0; ; ++level) {
    if (!array) throw EvaluationError("Ошибка выполнения: ожидался массив");
    if (index >= array->elements.size()) throw EvaluationError("Ошибка выполнения: индекс вне массива");
    auto& element = array->elements[index];
    if (level == path.remaining.size()) return element;
    array = std::get_if<ArrayValue>(&element);
    index = path.remaining[level];
  }
}

// Не держим ссылки на элементы при вычислении следующего индекса: вызов может заменить массив
ArrayPath evaluateIndices(ExpressionEvaluator& evaluator, const auto& root, const ast::Expr& first,
                          const Array<ast::ExpressionTree>& remaining) {
  ArrayPath path{arrayPosition(evaluator.evaluate(first)), {}};
  for (const auto& index : remaining) {
    if (!std::holds_alternative<ArrayValue>(arrayElementAt(root(), path))) {
      throw EvaluationError("Ошибка выполнения: ожидался массив");
    }
    path.remaining.push_back(arrayPosition(evaluator.evaluate(*index.getRoot())));
  }
  return path;
}

std::string formatArray(const ArrayValue& array) {
  std::string result = "{";
  for (std::size_t i = 0; i < array.elements.size(); ++i) {
    if (i > 0) result += ", ";
    if (const auto* text = std::get_if<std::string>(&array.elements[i])) {
      result += '"';
      for (const unsigned char c : *text) {
        switch (c) {
          case '\\': result += "\\\\"; break;
          case '"': result += "\\\""; break;
          case '\n': result += "\\n"; break;
          case '\r': result += "\\r"; break;
          case '\t': result += "\\t"; break;
          default:
            if (c < 32 || c == 127) {
              result += "\\u00";
              result += "0123456789ABCDEF"[c >> 4];
              result += "0123456789ABCDEF"[c & 15];
            } else result += static_cast<char>(c);
        }
      }
      result += '"';
    } else if (const auto* child = std::get_if<ArrayValue>(&array.elements[i])) {
      result += formatArray(*child);
    } else {
      result += ExpressionEvaluator::formatValue(elementValue(array.elements[i]));
    }
  }
  return result + "}";
}

bool isNumeric(const Value& value) {
  return std::holds_alternative<int>(value) || std::holds_alternative<double>(value);
}

Value numericAccumulatorOperand(const Value& operand) {
  if (!isNumeric(operand)) throw EvaluationError("Ошибка выполнения: составное присваивание ожидает число");
  return operand;
}

// Произведение двух int должно помещаться в промежуточный тип до проверки результата
int checkedInteger(std::int64_t result) {
  static_assert(2 * std::numeric_limits<int>::digits < std::numeric_limits<std::int64_t>::digits);
  if (!std::in_range<int>(result)) throw EvaluationError("Ошибка выполнения: переполнение int");
  return static_cast<int>(result);
}

template<typename Object>
auto& lookupField(Object& object, const std::string& field,
                   const bool allowUninitialized = false) {
  auto* structure = std::get_if<fluora::StructValue>(&object);
  if (!structure) throw EvaluationError("Ошибка выполнения: поле доступно только у структуры");
  auto& fields = structure->get().fields;
  auto* found = fields.find(field);
  if (!found) throw EvaluationError("Ошибка выполнения: неизвестное поле: " + field);
  auto& value = *found;
  if (!allowUninitialized && std::holds_alternative<fluora::UninitializedField>(value)) {
    throw EvaluationError("Ошибка выполнения: поле не инициализировано: " + field);
  }
  return value;
}
}

ExpressionEvaluator::ExpressionEvaluator(ExecutionContext& context)
  : context(context) {}

Value ExpressionEvaluator::evaluate(const ast::Expr& expression) {
  return std::move(evaluateExpression(expression, true).value());
}

Optional<Value> ExpressionEvaluator::evaluateExpression(const ast::Expr& expression, const bool requireValue) {
  auto previousValue = std::move(lastValue);
  const struct RestoreValue {
    Optional<Value>& target;
    Optional<Value>& previous;
    ~RestoreValue() { target = std::move(previous); }
  } restore{lastValue, previousValue};
  lastValue.reset();
  const struct RestoreSource {
    ExecutionContext& context;
    std::string_view source;
    const ast::Expr* previous;
    ~RestoreSource() {
      context.source = source;
      context.currentFrame->activeExpression = previous;
    }
  } sourceGuard{context, context.source, context.currentFrame->activeExpression};
  context.currentFrame->activeExpression = &expression;
  if (context.sources) if (const auto* source = context.sources->find(&expression)) context.source = *source;

  try {
    expression.accept(*this);
    if (requireValue && !lastValue.has_value()) {
      if (const auto* call = dynamic_cast<const ast::Call*>(&expression)) {
        throw EvaluationError("Ошибка выполнения: функция не вернула значение: " + call->name);
      }
      throw std::logic_error("Ошибка выполнения: выражение не вернуло значение");
    }
  } catch (RuntimeDiagnostic& error) {
    context.captureTrace(error, &expression, expression.position);
    throw;
  }
  return std::move(lastValue);
}

Value ExpressionEvaluator::evaluateNumericAccumulatorOperand(const ast::Expr& expression) {
  const auto& kind = typeid(expression);
  if (kind == typeid(ast::Identifier)) {
    return numericAccumulatorOperand(lookupIdentifier(static_cast<const ast::Identifier&>(expression)));
  }
  if (kind == typeid(ast::Binary)) {
    const auto& product = static_cast<const ast::Binary&>(expression);
    if (product.operation == TokenType::Star) {
      struct SimpleRead {
        const ast::Identifier* identifier = nullptr;
        const ast::IndexAccess* array = nullptr;
      };
      const auto classify = [](const ast::Expr* operand) -> SimpleRead {
        if (!operand) return {};
        const auto& operandKind = typeid(*operand);
        if (operandKind == typeid(ast::Identifier)) {
          return {static_cast<const ast::Identifier*>(operand)};
        }
        if (operandKind == typeid(ast::IndexAccess)) {
          const auto* array = static_cast<const ast::IndexAccess*>(operand);
          const auto* index = array->index();
          if (array->additionalIndices.size() == 0 && index && typeid(*index) == typeid(ast::Identifier)) {
            return {static_cast<const ast::Identifier*>(index), array};
          }
        }
        return {};
      };
      const auto left = classify(product.leftOperand());
      const auto right = classify(product.rightOperand());
      if (left.identifier && right.identifier) {
        const auto read = [this](const SimpleRead& operand) {
          const auto& value = lookupIdentifier(*operand.identifier);
          const auto number = [](const auto& source) -> Optional<Value> {
            if (const auto* integer = std::get_if<int>(&source)) return Optional<Value>{Value{*integer}};
            if (const auto* real = std::get_if<double>(&source)) return Optional<Value>{Value{*real}};
            return {};
          };
          if (!operand.array) return number(value);
          return number(arrayElementAt(context.environment.lookup(operand.array->variable,
              operand.array->localSlot), {arrayPosition(value), {}}));
        };
        // Сначала читаем оба операнда, чтобы сохранить порядок ошибок
        const auto leftNumber = read(left);
        const auto rightNumber = read(right);
        if (!leftNumber.has_value() || !rightNumber.has_value()) {
          throw EvaluationError("Ошибка выполнения: оператор ожидает два числа");
        }
        return applyNumericOperation(TokenType::Star, leftNumber.value(), rightNumber.value());
      }
    }
  }

  return numericAccumulatorOperand(evaluate(expression));
}

void ExpressionEvaluator::evaluateDiscarded(const ast::Expr& expression) {
  evaluateExpression(expression, false);
}

Value ExpressionEvaluator::lookupNumber(const std::string& name, std::size_t slot) const {
  const auto& number = context.environment.lookup(name, slot);
  if (!isNumeric(number)) throw EvaluationError("Ошибка выполнения: переменная должна быть числом: " + name);
  return number;
}

bool ExpressionEvaluator::evaluateCondition(const ast::ExpressionTree& condition, const char* instruction) {
  const auto* expression = condition.getRoot();
  if (!expression) {
    throw std::invalid_argument(std::string("Ошибка выполнения: отсутствует условие ") + instruction);
  }
  const Value value = evaluate(*expression);
  const auto* boolean = std::get_if<bool>(&value);
  if (!boolean) {
    throw EvaluationError(std::string("Ошибка выполнения: условие ") + instruction +
                                " должно быть логическим");
  }
  return *boolean;
}

Value& ExpressionEvaluator::resolveTarget(const ast::Expr& expression, const bool allowUninitialized) {
  if (const auto* name = dynamic_cast<const ast::Identifier*>(&expression)) {
    return context.environment.lookupMutable(name->name, name->localSlot);
  }
  if (const auto* field = dynamic_cast<const ast::FieldAccess*>(&expression)) {
    if (!field->object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
    return lookupField(resolveTarget(*field->object()), field->field, allowUninitialized);
  }
  throw EvaluationError("Ошибка выполнения: ожидался путь к полю переменной");
}

std::string ExpressionEvaluator::formatOutput(const ast::Expr& expression) {
  if (const auto* name = dynamic_cast<const ast::Identifier*>(&expression)) {
    const Value& value = context.environment.lookup(name->name, name->localSlot);
    if (std::holds_alternative<ArrayValue>(value)) {
      return formatValue(value);
    }
  }
  return formatValue(evaluate(expression));
}

std::string ExpressionEvaluator::formatValue(const Value& value) {
  if (const auto* integer = std::get_if<int>(&value)) return std::to_string(*integer);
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
  if (const auto* array = std::get_if<ArrayValue>(&value)) return formatArray(*array);
  if (std::holds_alternative<ResourceValue>(value)) throw EvaluationError("Ошибка выполнения: вывод ресурса запрещён");
  throw EvaluationError("Ошибка выполнения: вывод структуры не поддерживается");
}

Value ExpressionEvaluator::applyNumericOperation(const TokenType operation, const Value& lhs, const Value& rhs) {
  if (!isNumeric(lhs) || !isNumeric(rhs)) {
    throw EvaluationError("Ошибка выполнения: оператор ожидает два числа");
  }
  const auto* leftInteger = std::get_if<int>(&lhs);
  const auto* rightInteger = std::get_if<int>(&rhs);
  if (leftInteger && rightInteger) {
    const std::int64_t a = *leftInteger;
    const std::int64_t b = *rightInteger;
    switch (operation) {
      case TokenType::Plus: return checkedInteger(a + b);
      case TokenType::Minus: return checkedInteger(a - b);
      case TokenType::Star: return checkedInteger(a * b);
      case TokenType::Percent:
        if (b == 0) throw EvaluationError("Ошибка выполнения: деление на ноль");
        return static_cast<int>(a % b);
      default: break;
    }
  }

  // Деление всегда вещественное, сравнения и смешанные операции используют общий тип
  const double left = leftInteger ? *leftInteger : std::get<double>(lhs);
  const double right = rightInteger ? *rightInteger : std::get<double>(rhs);
  switch (operation) {
    case TokenType::Plus: return left + right;
    case TokenType::Minus: return left - right;
    case TokenType::Star: return left * right;
    case TokenType::Slash:
      if (right == 0.0) throw EvaluationError("Ошибка выполнения: деление на ноль");
      return left / right;
    case TokenType::Percent: {
      if (right == 0.0) throw EvaluationError("Ошибка выполнения: деление на ноль");
      if (!std::isfinite(left) || !std::isfinite(right) || std::trunc(left) != left || std::trunc(right) != right ||
          left < static_cast<double>(INT64_MIN) || left >= -static_cast<double>(INT64_MIN) ||
          right < static_cast<double>(INT64_MIN) || right >= -static_cast<double>(INT64_MIN)) {
        throw EvaluationError("Ошибка выполнения: оператор % ожидает целые числа");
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

const Value& ExpressionEvaluator::evaluateObject(const ast::Expr& expression, Value& owner) {
  // Наследники могут переопределять accept, поэтому вычисляем их через посетителя
  const auto& kind = typeid(expression);
  if (kind == typeid(ast::Identifier)) {
    return lookupIdentifier(static_cast<const ast::Identifier&>(expression));
  }
  if (kind == typeid(ast::FieldAccess)) {
    const auto& field = static_cast<const ast::FieldAccess&>(expression);
    if (!field.object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
    return lookupField(evaluateObject(*field.object(), owner), field.field);
  }
  owner = evaluate(expression);
  return owner;
}

void ExpressionEvaluator::visit(const ast::FieldAccess& node) {
  if (!node.object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
  // Проходим цепочку по ссылкам и копируем только итоговое поле
  Value owner;
  lastValue = lookupField(evaluateObject(*node.object(), owner), node.field);
}

void ExpressionEvaluator::visit(const ast::IntegerLiteral& node) {
  const auto& integer = node.integer();
  if (!integer.has_value()) {
    throw EvaluationError("Ошибка выполнения: некорректное число: " + node.lexeme);
  }
  lastValue = Value{integer.value()};
}

void ExpressionEvaluator::visit(const ast::NumberLiteral& node) {
  const auto& number = node.number();
  if (!number.has_value()) {
    throw EvaluationError("Ошибка выполнения: некорректное число: " + node.lexeme);
  }
  lastValue = Value{number.value()};
}

const Value& ExpressionEvaluator::lookupIdentifier(const ast::Identifier& node) const {
  const auto& value = context.environment.lookup(node.name, node.localSlot);
  rejectArray(value);
  return value;
}

void ExpressionEvaluator::visit(const ast::Identifier& node) {
  lastValue = lookupIdentifier(node);
}

ArrayElement ExpressionEvaluator::evaluateInitializer(const ast::ExpressionTree& tree) {
  const auto& expression = *tree.getRoot();
  auto value = evaluate(expression);
  if (dynamic_cast<const ast::ArrayInitializer*>(&expression)) return std::get<ArrayValue>(std::move(value));
  return scalarElement(value);
}

void ExpressionEvaluator::visit(const ast::ArrayInitializer& node) {
  ArrayValue array;
  for (const auto& element : node.elements) array.elements.push_back(evaluateInitializer(element));
  lastValue = Value{std::move(array)};
}

void ExpressionEvaluator::visit(const ast::IndexAccess& node) {
  const auto root = [&]() -> const Value& { return context.environment.lookup(node.variable, node.localSlot); };
  const auto path = evaluateIndices(*this, root, *node.index(), node.additionalIndices);
  lastValue = elementValue(arrayElementAt(root(), path));
}

void ExpressionEvaluator::assignElement(const ast::IndexAssignment& node) {
  const auto root = [&]() -> Value& { return context.environment.lookupMutable(node.variable, node.localSlot); };
  (void)root();
  const auto path = evaluateIndices(*this, root, *node.index.getRoot(), node.additionalIndices);
  const auto target = [&]() -> ArrayElement& {
    auto& element = arrayElementAt(root(), path);
    if (std::holds_alternative<ArrayValue>(element)) {
      throw EvaluationError("Ошибка выполнения: нельзя заменить вложенный массив");
    }
    return element;
  };

  target();
  auto value = scalarElement(evaluate(*node.right.getRoot()));
  // Правая часть могла заменить массив, поэтому ищем элемент заново по готовым индексам
  target() = std::move(value);
}

void ExpressionEvaluator::visit(const ast::StringLiteral& node) {
  if (node.lexeme.size() < 2 || node.lexeme.front() != '"' || node.lexeme.back() != '"') {
    throw std::invalid_argument("Ошибка выполнения: некорректный строковый литерал");
  }
  lastValue = Value{node.lexeme.substr(1, node.lexeme.size() - 2)};
}

void ExpressionEvaluator::visit(const ast::Call& node) {
  const bool console = node.name == "readLine" || node.name == "readNumber";
  const bool readFile = node.name == "readText";
  const bool writeFile = node.name == "writeText";

  if (console || readFile || writeFile) {
    const std::size_t count = console ? 0 : (readFile ? 1 : 2);

    if (node.arguments.size() != count) throw EvaluationError("Ошибка выполнения: неверное число аргументов: " + node.name);

    if (console) {
      std::string line;

      if (!std::getline(context.input, line) || context.input.bad()) {
        throw InputOutputError("Ошибка ввода: " + node.name);
      }

      if (!line.empty() && line.back() == '\r' && !context.input.eof()) line.pop_back();

      if (node.name == "readLine") {
        lastValue = Value{std::move(line)};
      } else {
        std::istringstream numberInput(line);
        numberInput.imbue(std::locale::classic());
        double number;
        if (!(numberInput >> number) || !std::isfinite(number)) {
          throw InputOutputError("Ошибка ввода: readNumber ожидает число");
        }
        numberInput >> std::ws;
        if (!numberInput.eof()) throw InputOutputError("Ошибка ввода: readNumber: лишние символы");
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
        throw EvaluationError("Ошибка выполнения: " + node.name + " ожидает строки");
      }
    }

    const auto& path = std::get<std::string>(arguments[0]);
    const std::string error = "Ошибка выполнения: " + node.name + ": " + path;

    if (path.find('\0') != std::string::npos) throw InputOutputError(error);

    if (readFile) {
      // На macOS файловый поток может принять каталог за пустой файл.
      std::error_code fileError;
      if (std::filesystem::is_directory(path, fileError)) throw InputOutputError(error);
      std::ifstream file(path, std::ios::binary);
      if (!file) throw InputOutputError(error);
      std::string text;
      char buffer[4096];
      while (file.read(buffer, sizeof(buffer)) || file.gcount() != 0) {
        text.append(buffer, static_cast<std::size_t>(file.gcount()));
      }
      if (file.bad() || !file.eof()) throw InputOutputError(error);
      lastValue = Value{std::move(text)};
    } else {
      std::ofstream file(path, std::ios::binary | std::ios::trunc);
      if (!file) throw InputOutputError(error);
      const auto& text = std::get<std::string>(arguments[1]);
      file.write(text.data(), static_cast<std::streamsize>(text.size()));
      file.close();
      if (!file) throw InputOutputError(error);
      lastValue.reset();
    }
    return;
  }
  if (context.nativeFunctions) {
    if (const auto* function = context.nativeFunctions->find(node.name)) {
      if (node.arguments.size() != function->arity()) {
        throw EvaluationError("Ошибка выполнения: неверное число аргументов: " + node.name);
      }
      Array<Value> arguments;
      for (const auto& tree : node.arguments) {
        const auto* argument = tree.getRoot();
        if (!argument) throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент функции: " + node.name);
        if (function->acceptsArrays()) {
          if (const auto* identifier = dynamic_cast<const ast::Identifier*>(argument);
              identifier && std::holds_alternative<ArrayValue>(context.environment.lookup(identifier->name, identifier->localSlot))) {
            const auto& value = context.environment.lookup(identifier->name, identifier->localSlot);
            arguments.push_back(value);
            continue;
          }
        }
        arguments.push_back(evaluate(*argument));
      }
      try { lastValue = function->invoke(arguments, context); }
      catch (const NativeError& error) {
        std::string message(context.source);
        message += ": ";
        message += error.what();
        throw NativeError(error.originalStatus, message);
      }
      return;
    }
  }
  if (const auto* found = context.structures.find(node.name)) {
    lastValue = StructFactory::construct(**found, node.arguments.size(), [&](std::size_t i) {
      const auto* argument = node.arguments[i].getRoot();
      if (!argument) throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент структуры: " + node.name);
      return evaluate(*argument);
    }, [&](const ast::Expr& expression) { return evaluate(expression); });
    return;
  }
  const auto* found = context.functions.find(node.name);
  if (!found) {
    throw EvaluationError("Ошибка выполнения: неизвестная функция: " + node.name);
  }
  const auto& function = **found;
  if (function.parameters.size() != node.arguments.size()) {
    throw EvaluationError("Ошибка выполнения: неверное число аргументов: " + node.name);
  }

  Array<Value> arguments;
  for (std::size_t i = 0; i < node.arguments.size(); ++i) {
    const auto* argument = node.arguments[i].getRoot();
    if (!argument) throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент функции: " + node.name);
    arguments.push_back(evaluate(*argument));
    rejectArray(arguments[arguments.size() - 1]);
  }

  lastValue = context.executeFunction(function, arguments);
}

void ExpressionEvaluator::visit(const ast::Binary& node) {
  // Сохраняем левое значение до обхода правого: тот тоже использует lastValue.
  const Value leftValue = evaluate(*node.leftOperand());
  const Value rightValue = evaluate(*node.rightOperand());
  rejectArray(leftValue);
  rejectArray(rightValue);

  // holds_alternative проверяет тип внутри Value: строка с любой стороны включает конкатенацию
  if (node.operation == TokenType::Plus &&
      (std::holds_alternative<std::string>(leftValue) || std::holds_alternative<std::string>(rightValue))) {
    lastValue = formatValue(leftValue) + formatValue(rightValue);
    return;
  }

  lastValue = applyNumericOperation(node.operation, leftValue, rightValue);
}

void ExpressionEvaluator::visit(const ast::Update& node) {
  const Value previous = lookupNumber(node.variable, node.localSlot);
  const auto operation = node.operation == TokenType::Increment ? TokenType::Plus : TokenType::Minus;
  const Value updated = applyNumericOperation(operation, previous, 1);
  context.environment.assign(node.variable, updated, node.localSlot);
  lastValue = Value{node.postfix ? previous : updated};
}

}
