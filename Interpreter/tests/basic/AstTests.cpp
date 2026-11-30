#include <gtest/gtest.h>

#include "ast/statements.h"
#include "ast/visitors.h"

#include <stdexcept>
#include <utility>

namespace {
class BasicExpressionVisitor : public ast::ExprVisitor {
public:
  void visit(const ast::NumberLiteral&) override {}
  void visit(const ast::Identifier&) override {}
  void visit(const ast::StringLiteral&) override {}
  void visit(const ast::Call&) override {}
  void visit(const ast::Binary&) override {}
  void visit(const ast::Update&) override {}
};

class BasicStatementVisitor : public ast::StatementVisitor {
public:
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

TEST(BasicAstVisitor, DefaultFieldVisitorReportsUnsupportedAccess) {
  BasicExpressionVisitor visitor;
  auto object = ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier("p")));
  auto field = ast::ExpressionTree::makeField(std::move(object), "x");
  EXPECT_THROW(field.getRoot()->accept(visitor), std::logic_error);
}

TEST(BasicAstVisitor, DefaultStructVisitorReportsUnsupportedDeclaration) {
  BasicStatementVisitor visitor;
  ast::StructDeclaration declaration("P", {});
  EXPECT_THROW(declaration.accept(visitor), std::logic_error);
}

TEST(BasicAstVisitor, DefaultAssignmentVisitorReportsUnsupportedAssignment) {
  BasicStatementVisitor visitor;
  ast::FieldAssignment assignment({}, {});
  EXPECT_THROW(assignment.accept(visitor), std::logic_error);
}
