// ReSharper disable CppOverrideWithDifferentVisibility
#ifndef DATASTRUCTURES_EXPRESSION_EVALUATOR_H
#define DATASTRUCTURES_EXPRESSION_EVALUATOR_H

#include "ds/optional/Optional.h"
#include "ast/localSlot.h"
#include "ast/visitors.h"
#include "environment/value.h"
#include "lexer/tokenType.h"

#include <cstddef>
#include <string>

namespace ast {
struct Expr;
class ExpressionTree;
}

namespace fluora {

struct ExecutionContext;

class ExpressionEvaluator : private ast::ExprVisitor {
public:
  explicit ExpressionEvaluator(ExecutionContext& context);

  Value evaluate(const ast::Expr& expression);
  [[nodiscard]] Value evaluateNumericAccumulatorOperand(const ast::Expr& expression);
  void evaluateDiscarded(const ast::Expr& expression);
  bool evaluateCondition(const ast::ExpressionTree& condition, const char* instruction);
  [[nodiscard]] Value lookupNumber(const std::string& name, std::size_t slot = ast::noLocalSlot) const;

  // Только последнее поле пути присваивания может оставаться неинициализированным
  Value& resolveTarget(const ast::Expr& expression, bool allowUninitialized = false);

  ArrayElement evaluateInitializer(const ast::ExpressionTree& tree);
  void assignElement(const ast::IndexAssignment& node);

  static Value applyNumericOperation(TokenType operation, const Value& left, const Value& right);
  static std::string formatValue(const Value& value);
  std::string formatOutput(const ast::Expr& expression);

private:
  ExecutionContext& context;
  // ExprVisitor возвращает void, поэтому результат посещения храним отдельно
  Optional<Value> lastValue;

  // Инструкция может отбросить результат вызова, но его аргументам по-прежнему нужны значения
  Optional<Value> evaluateExpression(const ast::Expr& expression, bool requireValue);

  [[nodiscard]] const Value& lookupIdentifier(const ast::Identifier& node) const;
  void visit(const ast::ArrayInitializer& node) override;
  // Читает цепочку полей по ссылкам без промежуточных копий, результат другого выражения сохраняет в owner
  // Возвращённая ссылка действует до изменения окружения или уничтожения owner
  const Value& evaluateObject(const ast::Expr& expression, Value& owner);

  void visit(const ast::FieldAccess& node) override;
  void visit(const ast::IntegerLiteral& node) override;
  void visit(const ast::NumberLiteral& node) override;
  void visit(const ast::Identifier& node) override;
  void visit(const ast::IndexAccess& node) override;
  void visit(const ast::StringLiteral& node) override;
  void visit(const ast::Call& node) override;
  void visit(const ast::Binary& node) override;
  void visit(const ast::Update& node) override;
};

}

#endif //DATASTRUCTURES_EXPRESSION_EVALUATOR_H
