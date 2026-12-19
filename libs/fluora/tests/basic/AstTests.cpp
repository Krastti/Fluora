#include <gtest/gtest.h>

#include "ast/statements.h"
#include "ast/visitors.h"

#include <stdexcept>
#include <utility>

namespace {
class BasicExpressionVisitor : public ast::ExprVisitor {
public:
  const ast::Expr* lastExpression = nullptr;
  void visit(const ast::IndexAccess& node) override { lastExpression = &node; }
  void visit(const ast::FieldAccess& node) override { lastExpression = &node; }
  void visit(const ast::NumberLiteral&) override {}
  void visit(const ast::IntegerLiteral&) override {}
  void visit(const ast::Identifier&) override {}
  void visit(const ast::StringLiteral&) override {}
  void visit(const ast::Call&) override {}
  void visit(const ast::Binary&) override {}
  void visit(const ast::Update&) override {}
};

class BasicStatementVisitor : public ast::StatementVisitor {
public:
  const ast::Statement* lastStatement = nullptr;
  void visit(const ast::ArrayDeclaration& node) override { lastStatement = &node; }
  void visit(const ast::IndexAssignment& node) override { lastStatement = &node; }
  void visit(const ast::StructDeclaration& node) override { lastStatement = &node; }
  void visit(const ast::FieldAssignment& node) override { lastStatement = &node; }
  void visit(const ast::Global& node) override { lastStatement = &node; }
  void visit(const ast::Remember&) override {}
  void visit(const ast::Print&) override {}
  void visit(const ast::Return&) override {}
  void visit(const ast::TryExcept&) override {}
  void visit(const ast::Throw&) override {}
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

TEST(BasicAstVisitor, DispatchesArrayDeclaration) {
  BasicStatementVisitor visitor;
  Array<ast::ExpressionTree> values;
  values.push_back(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1"))));
  ast::ArrayDeclaration declaration("a", {}, std::move(values));
  EXPECT_EQ(declaration.initializers.size(), 1u);
  EXPECT_FALSE(declaration.size.has_value());
  declaration.accept(visitor);
  EXPECT_EQ(visitor.lastStatement, &declaration);
}

TEST(BasicAstVisitor, IndexAccessOwnsIndexAsChildAndDispatchesVisitor) {
  BasicExpressionVisitor visitor;
  auto index = ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1")));
  const auto* indexRoot = index.getRoot();
  auto tree = ast::ExpressionTree::makeIndex("a", std::move(index));
  const auto* access = dynamic_cast<const ast::IndexAccess*>(tree.getRoot());
  ASSERT_NE(access, nullptr);
  EXPECT_EQ(access->variable, "a");
  EXPECT_EQ(access->index(), indexRoot);
  EXPECT_EQ(tree.size(), 2u);
  EXPECT_EQ(index.getRoot(), nullptr);
  EXPECT_EQ(index.size(), 0u);
  access->accept(visitor);
  EXPECT_EQ(visitor.lastExpression, access);
  auto moved = std::move(tree);
  EXPECT_EQ(dynamic_cast<const ast::IndexAccess*>(moved.getRoot())->index(), indexRoot);
  EXPECT_THROW(ast::ExpressionTree::makeIndex("a", std::move(index)), std::invalid_argument);
}

TEST(BasicAstVisitor, DispatchesIndexAssignment) {
  BasicStatementVisitor visitor;
  ast::IndexAssignment assignment("a", {}, {});
  assignment.accept(visitor);
  EXPECT_EQ(visitor.lastStatement, &assignment);
}
