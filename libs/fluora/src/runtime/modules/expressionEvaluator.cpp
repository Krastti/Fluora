// ReSharper disable CppTooWideScopeInitStatement
#include "fluora/runtime/modules/expressionEvaluator.h"

#include "fluora/ast/statements.h"
#include "fluora/runtime/modules/structFactory.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/runtime/modules/executionContext.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <istream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <utility>
#include <variant>

namespace minilang {

namespace {
// Сохраняем быстрый разбор там, где он доступен, и поддерживаем libc++ без from_chars для double
template<typename Number>
bool parseNumberLiteral(const std::string& text, Number& number) {
  if (text.empty() || text.front() == '+') return false;
  if constexpr (requires { std::from_chars(text.data(), text.data() + text.size(), number); }) {
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end;
  } else {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    input >> std::noskipws >> number;
    if (!input || !input.eof()) return false;
    // Ненулевая мантисса не должна незаметно округляться в ноль при выходе за диапазон
    return number != 0 || text.find_first_of("123456789") >= text.find_first_of("eE");
  }
}

double numericAccumulatorOperand(const Value& operand) {
  const auto* number = std::get_if<double>(&operand);
  if (!number) throw std::invalid_argument("Ошибка выполнения: составное присваивание ожидает число");
  return *number;
}

template<typename Object>
auto& lookupField(Object& object, const std::string& field,
                   const bool allowUninitialized = false) {
  auto* structure = std::get_if<minilang::StructValue>(&object);
  if (!structure) throw std::invalid_argument("Ошибка выполнения: поле доступно только у структуры");
  auto& fields = structure->get().fields;
  auto* found = fields.find(field);
  if (!found) throw std::invalid_argument("Ошибка выполнения: неизвестное поле: " + field);
  auto& value = *found;
  if (!allowUninitialized && std::holds_alternative<minilang::UninitializedField>(value)) {
    throw std::invalid_argument("Ошибка выполнения: поле не инициализировано: " + field);
  }
  return value;
}
}

ExpressionEvaluator::ExpressionEvaluator(ExecutionContext& context)
  : context(context) {}

Value ExpressionEvaluator::evaluate(const ast::Expr& expression) {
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
    ~RestoreSource() { context.source = source; }
  } sourceGuard{context, context.source};
  if (context.sources) if (const auto* source = context.sources->find(&expression)) context.source = *source;
  if (context.observer) context.observer->enterExpression(expression);

  Value result;
  try {
    expression.accept(*this);
    if (!lastValue.has_value()) {
      throw std::logic_error("Ошибка выполнения: выражение не вернуло значение");
    }
    result = std::move(lastValue.value());
  } catch (...) {
    lastValue.reset();
    context.leaveFailedCall();
    throw;
  }
  lastValue.reset();
  if (context.observer) context.observer->leaveCall(&result);
  return result;
}

double ExpressionEvaluator::evaluateNumericAccumulatorOperand(const ast::Expr& expression) {
  // Вызовы и трассировку оставляем общему вычислителю.
  if (!context.observer) {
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
            if (index && typeid(*index) == typeid(ast::Identifier)) {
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
            return operand.array
                ? std::get_if<double>(&lookupArrayElement(*operand.array, arrayPosition(value)))
                : std::get_if<double>(&value);
          };
          // Не проверяем тип слева до чтения справа: правый операнд может сообщить свою ошибку.
          const auto* leftNumber = read(left);
          const auto* rightNumber = read(right);
          if (!leftNumber || !rightNumber) {
            throw std::invalid_argument("Ошибка выполнения: оператор ожидает два числа");
          }
          return *leftNumber * *rightNumber;
        }
      }
    }
  }

  return numericAccumulatorOperand(evaluate(expression));
}

void ExpressionEvaluator::evaluateDiscarded(const ast::Expr& expression) {
  if (const auto* call = dynamic_cast<const ast::Call*>(&expression); call && call->name == "writeText") {
    // writeText работает как инструкция и не возвращает значение
    call->accept(*this);
    lastValue.reset();
    return;
  }
  evaluate(expression);
}

double ExpressionEvaluator::lookupNumber(const std::string& name, std::size_t slot) const {
  const auto* number = std::get_if<double>(&context.environment.lookup(name, slot));
  if (!number) throw std::invalid_argument("Ошибка выполнения: переменная должна быть числом: " + name);
  return *number;
}

bool ExpressionEvaluator::evaluateCondition(const ast::ExpressionTree& condition, const char* instruction) {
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

Value& ExpressionEvaluator::resolveTarget(const ast::Expr& expression, const bool allowUninitialized) {
  if (const auto* name = dynamic_cast<const ast::Identifier*>(&expression)) {
    return context.environment.lookupMutable(name->name, name->localSlot);
  }
  if (const auto* field = dynamic_cast<const ast::FieldAccess*>(&expression)) {
    if (!field->object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
    return lookupField(resolveTarget(*field->object()), field->field, allowUninitialized);
  }
  throw std::invalid_argument("Ошибка выполнения: ожидался путь к полю переменной");
}

std::string ExpressionEvaluator::formatOutput(const ast::Expr& expression) {
  if (const auto* name = dynamic_cast<const ast::Identifier*>(&expression)) {
    const Value& value = context.environment.lookup(name->name, name->localSlot);
    if (std::holds_alternative<ArrayValue>(value)) {
      if (context.observer) context.observer->enterExpression(expression);
      std::string text;
      try {
        text = formatValue(value);
      } catch (...) {
        context.leaveFailedCall();
        throw;
      }
      if (context.observer) context.observer->leaveCall(&value);
      return text;
    }
  }
  return formatValue(evaluate(expression));
}

std::string ExpressionEvaluator::formatValue(const Value& value) {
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
  if (const auto* array = std::get_if<ArrayValue>(&value)) {
    std::string result = "{";
    for (std::size_t i = 0; i < array->elements.size(); ++i) {
      if (i > 0) result += ", ";
      if (const auto* text = std::get_if<std::string>(&array->elements[i])) {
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
      } else result += formatValue(fromScalar(array->elements[i]));
    }
    return result + "}";
  }
  if (std::holds_alternative<ResourceValue>(value)) throw std::invalid_argument("Ошибка выполнения: вывод ресурса запрещён");
  throw std::invalid_argument("Ошибка выполнения: вывод структуры не поддерживается");
}

Value ExpressionEvaluator::applyNumericOperation(const TokenType operation, const double left, const double right) {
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

const Value& ExpressionEvaluator::evaluateObject(const ast::Expr& expression, Value& owner) {
  if (const auto* name = dynamic_cast<const ast::Identifier*>(&expression)) return lookupIdentifier(*name);
  if (const auto* field = dynamic_cast<const ast::FieldAccess*>(&expression)) {
    if (!field->object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
    return lookupField(evaluateObject(*field->object(), owner), field->field);
  }
  owner = evaluate(expression);
  return owner;
}

void ExpressionEvaluator::visit(const ast::FieldAccess& node) {
  if (!node.object()) throw std::invalid_argument("Ошибка выполнения: отсутствует объект поля");
  // Читает поле объекта; с наблюдателем вычисляет объект через evaluate, чтобы сохранить события вложенных выражений
  // Без наблюдателя проходит цепочку по ссылкам и копирует в lastValue только итоговое поле
  if (context.observer) {
    Value object = evaluate(*node.object());
    lastValue = lookupField(object, node.field);
    return;
  }
  Value owner;
  lastValue = lookupField(evaluateObject(*node.object(), owner), node.field);
}

void ExpressionEvaluator::visit(const ast::NumberLiteral& node) {
  double number = 0.0;
  if (!parseNumberLiteral(node.lexeme, number) || !std::isfinite(number)) {
    throw std::invalid_argument("Ошибка выполнения: некорректное число: " + node.lexeme);
  }
  lastValue = Value{number};
}

const Value& ExpressionEvaluator::lookupIdentifier(const ast::Identifier& node) const {
  const auto& value = context.environment.lookup(node.name, node.localSlot);
  rejectArray(value);
  return value;
}

void ExpressionEvaluator::visit(const ast::Identifier& node) {
  lastValue = lookupIdentifier(node);
}

const ScalarValue& ExpressionEvaluator::lookupArrayElement(const ast::IndexAccess& node, const std::size_t index) const {
  const auto* array = std::get_if<ArrayValue>(&context.environment.lookup(node.variable, node.localSlot));
  if (!array) throw std::invalid_argument("Ошибка выполнения: ожидался массив");
  if (index >= array->elements.size()) throw std::invalid_argument("Ошибка выполнения: индекс вне массива");
  return array->elements[index];
}

void ExpressionEvaluator::visit(const ast::IndexAccess& node) {
  const auto index = arrayPosition(evaluate(*node.index()));
  lastValue = fromScalar(lookupArrayElement(node, index));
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

    if (node.arguments.size() != count) throw std::invalid_argument("Ошибка выполнения: неверное число аргументов: " + node.name);

    if (console) {
      std::string line;

      if (!std::getline(context.input, line) || context.input.bad()) {
        throw std::runtime_error("Ошибка ввода: " + node.name);
      }

      if (!line.empty() && line.back() == '\r' && !context.input.eof()) line.pop_back();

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
      // На macOS файловый поток может принять каталог за пустой файл.
      std::error_code fileError;
      if (std::filesystem::is_directory(path, fileError)) throw std::runtime_error(error);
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
  if (context.nativeFunctions) {
    if (const auto* function = context.nativeFunctions->find(node.name)) {
      if (node.arguments.size() != function->arity()) {
        throw std::invalid_argument("Ошибка выполнения: неверное число аргументов: " + node.name);
      }
      Array<Value> arguments;
      for (const auto& tree : node.arguments) {
        const auto* argument = tree.getRoot();
        if (!argument) throw std::invalid_argument("Ошибка выполнения: отсутствует аргумент функции: " + node.name);
        if (function->acceptsArrays()) {
          if (const auto* identifier = dynamic_cast<const ast::Identifier*>(argument);
              identifier && std::holds_alternative<ArrayValue>(context.environment.lookup(identifier->name, identifier->localSlot))) {
            const auto& value = context.environment.lookup(identifier->name, identifier->localSlot);
            if (context.observer) context.observer->enterExpression(*argument);
            try { arguments.push_back(value); }
            catch (...) { context.leaveFailedCall(); throw; }
            if (context.observer) context.observer->leaveCall(&arguments[arguments.size() - 1]);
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
    throw std::invalid_argument("Ошибка выполнения: неизвестная функция: " + node.name);
  }
  const auto& function = **found;
  if (function.parameters.size() != node.arguments.size()) {
    throw std::invalid_argument("Ошибка выполнения: неверное число аргументов: " + node.name);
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

  const auto* left = std::get_if<double>(&leftValue);
  const auto* right = std::get_if<double>(&rightValue);
  if (!left || !right) {
    throw std::invalid_argument("Ошибка выполнения: оператор ожидает два числа");
  }
  lastValue = applyNumericOperation(node.operation, *left, *right);
}

void ExpressionEvaluator::visit(const ast::Update& node) {
  const double previous = lookupNumber(node.variable, node.localSlot);
  const double change = node.operation == TokenType::Increment ? 1.0 : -1.0;
  const double updated = previous + change;
  context.environment.assign(node.variable, updated, node.localSlot);
  lastValue = Value{node.postfix ? previous : updated};
}

}
