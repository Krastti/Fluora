#include "fluora/runtime/modules/structFactory.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/runtimeError.h"

#include <stdexcept>
#include <utility>
namespace fluora {
Value StructFactory::construct(const ast::StructDeclaration& declaration, std::size_t count,
    const std::function<Value(std::size_t)>& argument, const std::function<Value(const ast::Expr&)>& evaluate) {
  if ((declaration.defaults.size() && declaration.defaults.size() != declaration.fields.size()) ||
      count > declaration.fields.size()) {
    throw EvaluationError("Ошибка выполнения: неверное число аргументов структуры: " + declaration.name);
  }
  UniquePtr<StructInstance> instance(new StructInstance);
  instance->typeName = declaration.name;
  for (std::size_t i = 0; i < declaration.fields.size(); ++i) {
    const auto* fallback = declaration.defaults.size() ? declaration.defaults[i].getRoot() : nullptr;
    Value value = i < count ? argument(i) : fallback ? evaluate(*fallback) : Value{UninitializedField{}};
    rejectArray(value); instance->fields.insert(declaration.fields[i], std::move(value));
  }
  return StructValue(std::move(instance));
}
Value StructFactory::named(ExecutionContext& context, const std::string& type, const Array<std::string>& names, const Array<Value>& values) {
  const auto* found = context.structures.find(type);
  if (!found || names.size() != values.size()) throw std::invalid_argument("Неизвестный тип структуры: " + type);
  const auto& declaration = **found;
  Dict<std::string, const Value*> supplied;
  for (std::size_t i = 0; i < names.size(); ++i) {
    bool known = false;
    for (const auto& field : declaration.fields) if (field == names[i]) known = true;
    if (!known || supplied.containsKey(names[i])) throw std::invalid_argument("Неизвестное или повторное поле: " + names[i]);
    rejectArray(values[i]); supplied.insert(names[i], &values[i]);
  }
  ExpressionEvaluator expressions(context);
  return construct(declaration, declaration.fields.size(), [&](std::size_t i) -> Value {
    if (const auto* value = supplied.find(declaration.fields[i])) return **value;
    const auto* fallback = declaration.defaults.size() == declaration.fields.size() ? declaration.defaults[i].getRoot() : nullptr;
    if (!fallback) throw std::invalid_argument("Поле не инициализировано: " + declaration.fields[i]);
    return expressions.evaluate(*fallback);
  }, [&](const ast::Expr& expr) { return expressions.evaluate(expr); });
}
}
