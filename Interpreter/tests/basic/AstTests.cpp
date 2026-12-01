#include <gtest/gtest.h>

#include "ast/statements.h"
#include "ast/visitors.h"

#include <utility>

namespace {
class BasicExpressionVisitor : public ast::ExprVisitor {
public:
  const ast::Expr* lastExpression = nullptr;
  void visit(const ast::FieldAccess& node) override { lastExpression = &node; }
  void visit(const ast::NumberLiteral&) override {}
  void visit(const ast::Identifier&) override {}
  void visit(const ast::StringLiteral&) override {}
  void visit(const ast::Call&) override {}
  void visit(const ast::Binary&) override {}
  void visit(const ast::Update&) override {}
};

class BasicStatementVisitor : public ast::StatementVisitor {
public:
  const ast::Statement* lastStatement = nullptr;
  void visit(const ast::StructDeclaration& node) override { lastStatement = &node; }
  void visit(const ast::FieldAssignment& node) override { lastStatement = &node; }
  void visit(const ast::Global& node) override { lastStatement = &node; }
  void visit(const ast::Remember&) override {}
  void visit(const ast::Print&) override {}
  void visit(const ast::Return&) override {}
  void visit(const ast::When&) override {}
  void visit(const ast::RepeatWhile&) override {}
  void visit(const ast::For&) override {}
  void visit(const ast::Function&) override {}
  void visit(const ast::UpdateStatement&) override {}
  void visit(const ast::BreakStatement&) override {}
  void visit(const ast::ContinueStatement&) override {}
};
}

TEST(BasicAstVisitor, DispatchesFieldAccess) {
  BasicExpressionVisitor visitor;
  auto object = ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier("p")));
  auto field = ast::ExpressionTree::makeField(std::move(object), "x");
  field.getRoot()->accept(visitor);
  EXPECT_EQ(visitor.lastExpression, field.getRoot());
}

TEST(BasicAstVisitor, DispatchesStructDeclaration) {
  BasicStatementVisitor visitor;
  ast::StructDeclaration declaration("P", {});
  declaration.accept(visitor);
  EXPECT_EQ(visitor.lastStatement, &declaration);
}

TEST(BasicAstVisitor, DispatchesFieldAssignment) {
  BasicStatementVisitor visitor;
  ast::FieldAssignment assignment({}, {});
  assignment.accept(visitor);
  EXPECT_EQ(visitor.lastStatement, &assignment);
}

TEST(BasicAstVisitor, DispatchesGlobal) {
  BasicStatementVisitor visitor;
  ast::Global global("x");
  global.accept(visitor);
  EXPECT_EQ(visitor.lastStatement, &global);
}
