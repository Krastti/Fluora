// ReSharper disable CppOverrideWithDifferentVisibility
#ifndef DATASTRUCTURES_STATEMENT_EXECUTOR_H
#define DATASTRUCTURES_STATEMENT_EXECUTOR_H

#include "ds/optional/Optional.h"
#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include "fluora/ast/visitors.h"
#include "fluora/runtime/value.h"

namespace ast {
struct Statement;
}

namespace fluora {

struct ExecutionContext;
class ExpressionEvaluator;

class StatementExecutor : private ast::StatementVisitor {
public:
  StatementExecutor(ExecutionContext& context, ExpressionEvaluator& expressions);

  void executeStatements(const Array<UniquePtr<ast::Statement>>& statements);
  Optional<Value> executeFunction(const ast::Function& function, const Array<Value>& arguments);

private:
  ExecutionContext& context;
  ExpressionEvaluator& expressions;

  void executeStatement(const ast::Statement& statement);

  void visit(const ast::StructDeclaration& node) override;
  void visit(const ast::FieldAssignment& node) override;
  void visit(const ast::Global& node) override;
  void visit(const ast::ArrayDeclaration& node) override;
  void visit(const ast::IndexAssignment& node) override;
  void visit(const ast::Remember& node) override;
  void visit(const ast::UpdateStatement& node) override;
  void visit(const ast::Print& node) override;
  void visit(const ast::Return& node) override;
  void visit(const ast::TryExcept& node) override;
  void visit(const ast::Throw& node) override;
  void visit(const ast::When& node) override;
  void visit(const ast::RepeatWhile& node) override;
  void visit(const ast::For& node) override;
  void visit(const ast::Function& node) override;
  void visit(const ast::BreakStatement& node) override;
  void visit(const ast::ContinueStatement& node) override;
};

}

#endif //DATASTRUCTURES_STATEMENT_EXECUTOR_H
