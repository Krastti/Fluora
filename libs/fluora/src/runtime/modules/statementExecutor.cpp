// ReSharper disable CppUseStructuredBinding
#include "fluora/runtime/modules/statementExecutor.h"

#include "ds/hash_table/HashTable.h"
#include "fluora/ast/statements.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/runtimeError.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace fluora {

namespace {
using ControlKind = ExecutionControl::Kind;

bool isBuiltin(const std::string& name) {
  return name == "readLine" || name == "readNumber" || name == "readText" || name == "writeText";
}
}

StatementExecutor::StatementExecutor(ExecutionContext& context, ExpressionEvaluator& expressions)
  : context(context), expressions(expressions) {}

void StatementExecutor::executeStatements(const Array<UniquePtr<ast::Statement>>& statements) {
  for (const auto & statement : statements) {
    if (context.currentFrame->control.kind() != ControlKind::Normal) return;
    if (!statement) throw std::invalid_argument("Ошибка выполнения: пустая инструкция");
    executeStatement(*statement);
  }
}

void StatementExecutor::executeStatement(const ast::Statement& statement) {
  if (context.observer) context.observer->enterStatement(statement);
  try {
    statement.accept(*this);
  } catch (RuntimeDiagnostic& error) {
    context.leaveFailedCall();
    context.captureTrace(error, &statement, statement.position);
    throw;
  } catch (...) {
    context.leaveFailedCall();
    throw;
  }
  if (context.observer) context.observer->leaveCall(nullptr);
}

Optional<Value> StatementExecutor::executeFunction(const ast::Function& function, const Array<Value>& arguments) {
  return context.environment.withFunctionScope(function.parameters, arguments, &function.localSlotNames, [&]() -> Optional<Value> {
    ExecutionFrame functionFrame{ExecutionFrame::Kind::Function};
    functionFrame.caller = context.currentFrame;
    functionFrame.function = &function;

    // Охранник восстанавливает указатель до разрушения локального кадра при любом выходе
    const struct RestoreCaller {
      ExecutionContext& context;
      ExecutionFrame* previous;
      ~RestoreCaller() noexcept { context.currentFrame = previous; }
    } caller{context, context.currentFrame};
    context.currentFrame = &functionFrame;

    executeStatements(function.body);
    const auto kind = functionFrame.control.kind();
    if (kind == ControlKind::Return) return functionFrame.control.takeReturn();
    if (kind != ControlKind::Normal) {
      throw std::invalid_argument("Ошибка выполнения: управление циклом вне цикла функции: " + function.name);
    }

    if (const auto* result = function.result.getRoot()) return Optional<Value>(expressions.evaluate(*result));

    return {};
  });
}

void StatementExecutor::visit(const ast::StructDeclaration& node) {
  if (context.structures.containsKey(node.name) || context.functions.containsKey(node.name) || isBuiltin(node.name) ||
      (context.nativeFunctions && context.nativeFunctions->find(node.name))) {
    throw EvaluationError("Ошибка выполнения: имя уже занято: " + node.name);
  }
  HashTable<std::string_view, bool> seenNames;
  for (const auto & field : node.fields) {
    if (seenNames.contains(field)) {
      throw EvaluationError("Ошибка выполнения: повторное поле: " + field);
    }
    seenNames.insert(field, true);
  }
  context.structures.insert(node.name, &node);
}

void StatementExecutor::visit(const ast::FieldAssignment& node) {
  if (!dynamic_cast<const ast::FieldAccess*>(node.target.getRoot()) || !node.right.getRoot()) {
    throw std::invalid_argument("Ошибка выполнения: некорректное присваивание полю");
  }
  // Вызов в правой части может заменить объект, поэтому ссылку получаем после вычисления
  Value value = expressions.evaluate(*node.right.getRoot());
  rejectArray(value);
  expressions.resolveTarget(*node.target.getRoot(), true) = std::move(value);
}

void StatementExecutor::visit(const ast::Function& node) {
  if (context.functions.containsKey(node.name) || context.structures.containsKey(node.name) || isBuiltin(node.name) ||
      (context.nativeFunctions && context.nativeFunctions->find(node.name))) {
    throw EvaluationError("Ошибка выполнения: повторное объявление функции: " + node.name);
  }
  context.functions.insert(node.name, &node);
}

void StatementExecutor::visit(const ast::Global& node) {
  context.environment.bindGlobal(node.variable);
}

void StatementExecutor::visit(const ast::ArrayDeclaration& node) {
  if (!node.isDeclaration) context.environment.requireMutable(node.variable, node.localSlot);

  // До публикации временного массива прежнее значение имени остаётся доступным
  const std::size_t count = node.size.has_value()
    ? arrayPosition(expressions.evaluate(*node.size.value().getRoot())) : node.initializers.size();
  if (node.initializers.size() > count) throw EvaluationError("Ошибка выполнения: избыток элементов массива");
  if (count > std::numeric_limits<std::size_t>::max() / sizeof(ScalarValue)) {
    throw EvaluationError("Ошибка выполнения: недопустимая ёмкость массива");
  }

  ArrayValue value;
  try {
    for (std::size_t i = 0; i < count; ++i) {
      value.elements.push_back(i < node.initializers.size()
        ? toScalar(expressions.evaluate(*node.initializers[i].getRoot())) : ScalarValue{0.0});
    }
  } catch (const std::bad_alloc&) {
    throw std::runtime_error("Ошибка выполнения: недостаточно памяти для массива");
  } catch (const std::length_error&) {
    throw std::runtime_error("Ошибка выполнения: недопустимая ёмкость массива");
  }
  if (node.isDeclaration) {
    context.environment.declareVariable(node.variable, std::move(value), node.localSlot);
  } else {
    context.environment.assign(node.variable, std::move(value), node.localSlot);
  }
}

void StatementExecutor::visit(const ast::IndexAssignment& node) {
  (void)context.environment.lookupMutable(node.variable, node.localSlot);
  const auto index = arrayPosition(expressions.evaluate(*node.index.getRoot()));
  const auto target = [&]() -> ScalarValue& {
    auto* array = std::get_if<ArrayValue>(&context.environment.lookupMutable(node.variable, node.localSlot));
    if (!array) throw EvaluationError("Ошибка выполнения: ожидался массив");
    if (index >= array->elements.size()) throw EvaluationError("Ошибка выполнения: индекс вне массива");
    return array->elements[index];
  };

  target();
  ScalarValue value = toScalar(expressions.evaluate(*node.right.getRoot()));
  // Повторный поиск защищает от замены имени при вычислении правой части
  target() = std::move(value);
}

void StatementExecutor::visit(const ast::Remember& node) {
  const auto* expression = node.right.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение присваивания");
  if (node.isConstant || node.operation == TokenType::Equals) {
    Value value = expressions.evaluate(*expression);
    const auto* call = dynamic_cast<const ast::Call*>(expression);
    const auto* native = call && context.nativeFunctions ? context.nativeFunctions->find(call->name) : nullptr;
    if (!native || !native->acceptsArrays()) rejectArray(value);
    if (node.isConstant) {
      context.environment.declareConstant(node.variable, std::move(value), node.localSlot);
    } else {
      switch (node.write) {
        case ast::VariableWrite::Declaration:
          context.environment.declareVariable(node.variable, std::move(value), node.localSlot);
          break;
        case ast::VariableWrite::Assignment:
          context.environment.assignExisting(node.variable, std::move(value), node.localSlot);
          break;
        case ast::VariableWrite::Legacy:
          context.environment.assign(node.variable, std::move(value), node.localSlot);
          break;
      }
    }
    return;
  }

  // Правая часть может изменить ту же переменную, поэтому сохраняем левое значение заранее.
  const double previous = expressions.lookupNumber(node.variable, node.localSlot);
  const double operand = expressions.evaluateNumericAccumulatorOperand(*expression);
  const double result = node.operation == TokenType::PlusEquals ? previous + operand : previous - operand;
  context.environment.assign(node.variable, result, node.localSlot);
}

void StatementExecutor::visit(const ast::UpdateStatement& node) {
  const auto* expression = node.expression.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение изменения переменной");
  expressions.evaluateDiscarded(*expression);
}

void StatementExecutor::visit(const ast::Print& node) {
  const auto* expression = node.forOutput.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует выражение print");

  const std::string text = expressions.formatOutput(*expression);
  context.output.write(text.data(), static_cast<std::streamsize>(text.size()));
  context.output.put('\n');
  if (!context.output) throw InputOutputError("Ошибка выполнения: не удалось записать результат");
}

void StatementExecutor::visit(const ast::Return& node) {
  if (context.currentFrame->kind != ExecutionFrame::Kind::Function) throw std::invalid_argument("Ошибка выполнения: return вне вызова функции");
  const auto* expression = node.expression.getRoot();
  if (!expression) {
    context.currentFrame->control.signalReturn();
    return;
  }
  // Вычисление может вызвать другую функцию, поэтому записываем результат после его завершения
  Value result = expressions.evaluate(*expression);
  rejectArray(result);
  context.currentFrame->control.signalReturn(std::move(result));
}

void StatementExecutor::visit(const ast::TryExcept& node) {
  try {
    executeStatements(node.body);
  } catch (RuntimeError& original) {
    try {
      executeStatements(node.handler);
    } catch (RuntimeDiagnostic& error) {
      error.appendCause(original.what(), original);
      throw;
    }
  }
}

void StatementExecutor::visit(const ast::Throw& node) {
  const auto* expression = node.expression.getRoot();
  if (!expression) throw std::logic_error("Отсутствует выражение throw");
  const auto value = expressions.evaluate(*expression);
  const auto* message = std::get_if<std::string>(&value);
  if (!message) throw EvaluationError("Ошибка выполнения: throw ожидает строку");
  throw EvaluationError(*message);
}

void StatementExecutor::visit(const ast::When& node) {
  const bool condition = expressions.evaluateCondition(node.condition, "when");
  executeStatements(condition ? node.thenBranch : node.otherwiseBranch);
}

void StatementExecutor::visit(const ast::RepeatWhile& node) {
  while (expressions.evaluateCondition(node.condition, "while")) {
    executeStatements(node.body);
    const auto control = context.currentFrame->control.consumeLoopSignal();
    if (control == ControlKind::Return || control == ControlKind::Break) return;
  }
}

void StatementExecutor::visit(const ast::For& node) {
  // node.stop хранит дерево аргумента range, например 1 + 2.
  const auto* expression = node.stop.getRoot();
  if (!expression) throw std::invalid_argument("Ошибка выполнения: отсутствует граница range");

  const Value value = expressions.evaluate(*expression);
  // Stop указывает на вычисленное число внутри value.
  // Если значение имеет другой тип, get_if вернёт nullptr.
  const auto* stop = std::get_if<double>(&value);

  // До 2^53 каждое значение счётчика точно представимо в double.
  constexpr double maxStop = 0x1p53;
  // isfinite исключает NaN и бесконечности. Сравнение с trunc выявляет дробную часть, abs даёт модуль.
  if (!stop || !std::isfinite(*stop) || std::trunc(*stop) != *stop || std::abs(*stop) > maxStop) {
    throw EvaluationError("Ошибка выполнения: граница range должна быть конечным целым числом от -2^53 до 2^53");
  }

  if (*stop <= 0.0) return;

  // Переводим проверенную границу в целое число для сравнения со счётчиком.
  const auto limit = static_cast<std::uint64_t>(*stop);

  context.environment.withLoopVariable(node.variable, [&](Value& counter) {
    for (std::uint64_t index = 0; index < limit; ++index) {
      counter = static_cast<double>(index);
      executeStatements(node.body);
      const auto control = context.currentFrame->control.consumeLoopSignal();
      if (control == ControlKind::Return || control == ControlKind::Break) return;
    }
  });
}

void StatementExecutor::visit(const ast::BreakStatement&) { context.currentFrame->control.signalBreak(); }

void StatementExecutor::visit(const ast::ContinueStatement&) { context.currentFrame->control.signalContinue(); }

}
