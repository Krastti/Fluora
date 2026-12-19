#include "BenchmarkSupport.h"
#include "ProgramCases.h"
#include "ast/visitors.h"

namespace fluora::bench {
namespace {
ast::ExpressionTree number() {
  return ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1")));
}

TEST(ExpressionTreeBenchmarks, LeafBinaryIndexFieldAndMoves) {
  ast::ExpressionTree result;
  bool consumed = false;
  measure([&] {
    auto left = number();
    auto right = number();
    auto sum = ast::ExpressionTree::makeBinary(TokenType::Plus, std::move(left), std::move(right));
    auto index = ast::ExpressionTree::makeIndex("a", std::move(sum));
    auto field = ast::ExpressionTree::makeField(std::move(index), "x");
    ast::ExpressionTree moved(std::move(field));
    result = std::move(moved);
    consumed = !left.getRoot() && !right.getRoot() && !sum.getRoot() && !index.getRoot() && !field.getRoot();
  }, [&] { ASSERT_TRUE(consumed); ASSERT_EQ(result.size(), 5u); ASSERT_NE(result.getRoot(), nullptr); }, "buildAndMoveTree");
}

TEST(ExpressionTreeBenchmarks, DeepConstructionAndDestruction) {
  std::size_t count = 0;
  measure([&] {
    auto tree = number();
    for (int i = 0; i < 1024; ++i) tree = ast::ExpressionTree::makeBinary(TokenType::Plus, std::move(tree), number());
    count = tree.size();
  }, [&] { ASSERT_EQ(count, 2049u); }, "buildAndDestroyDeepTree");
}

TEST(ExpressionTreeBenchmarks, RejectsInvalidOwnership) {
  measureError([&] { ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>{}); }, "лист", "rejectNullLeaf");
  measureError([&] { ast::ExpressionTree::makeBinary(TokenType::Plus, {}, number()); }, "два отдельных", "rejectMissingOperand");
  auto tree = number();
  measureError([&] { ast::ExpressionTree::makeBinary(TokenType::Plus, std::move(tree), std::move(tree)); }, "два отдельных", "rejectSharedOperands");
  ASSERT_EQ(tree.size(), 1u);
  measureError([&] { ast::ExpressionTree::makeField({}, "x"); }, "объект", "rejectMissingObject");
  measureError([&] { ast::ExpressionTree::makeIndex("a", {}); }, "индекса", "rejectMissingIndex");
}

struct AstWalker : ast::ExprVisitor, ast::StatementVisitor {
  static constexpr std::size_t kindCount = 25;
  std::size_t counts[kindCount]{};
  void walk(const ast::Expr* node) { if (node) node->accept(*this); }
  void walk(const ast::ExpressionTree& tree) { walk(tree.getRoot()); }
  void walk(const Array<UniquePtr<ast::Statement>>& body) { for (const auto& node : body) node->accept(*this); }
  void visit(const ast::NumberLiteral&) override { ++counts[0]; }
  void visit(const ast::IntegerLiteral&) override { ++counts[0]; }
  void visit(const ast::Identifier&) override { ++counts[1]; }
  void visit(const ast::StringLiteral&) override { ++counts[2]; }
  void visit(const ast::Update&) override { ++counts[3]; }
  void visit(const ast::Call& node) override { ++counts[4]; for (const auto& arg : node.arguments) walk(arg); }
  void visit(const ast::Binary& node) override { ++counts[5]; walk(node.leftOperand()); walk(node.rightOperand()); }
  void visit(const ast::IndexAccess& node) override { ++counts[6]; walk(node.index()); }
  void visit(const ast::FieldAccess& node) override { ++counts[7]; walk(node.object()); }
  void visit(const ast::ArrayDeclaration& node) override {
    ++counts[8]; if (node.size.has_value()) walk(node.size.value());
    for (const auto& value : node.initializers) walk(value);
  }
  void visit(const ast::IndexAssignment& node) override { ++counts[9]; walk(node.index); walk(node.right); }
  void visit(const ast::StructDeclaration& node) override { ++counts[10]; for (const auto& value : node.defaults) walk(value); }
  void visit(const ast::FieldAssignment& node) override { ++counts[11]; walk(node.target); walk(node.right); }
  void visit(const ast::Global&) override { ++counts[12]; }
  void visit(const ast::Remember& node) override { ++counts[13]; walk(node.right); }
  void visit(const ast::Print& node) override { ++counts[14]; walk(node.forOutput); }
  void visit(const ast::Return& node) override { ++counts[15]; walk(node.expression); }
  void visit(const ast::TryExcept& node) override { ++counts[23]; walk(node.body); walk(node.handler); }
  void visit(const ast::Throw& node) override { ++counts[24]; walk(node.expression); }
  void visit(const ast::When& node) override { ++counts[16]; walk(node.condition); walk(node.thenBranch); walk(node.otherwiseBranch); }
  void visit(const ast::RepeatWhile& node) override { ++counts[17]; walk(node.condition); walk(node.body); }
  void visit(const ast::For& node) override { ++counts[18]; walk(node.stop); walk(node.body); }
  void visit(const ast::Function& node) override { ++counts[19]; walk(node.body); walk(node.result); }
  void visit(const ast::UpdateStatement& node) override { ++counts[20]; walk(node.expression); }
  void visit(const ast::BreakStatement&) override { ++counts[21]; }
  void visit(const ast::ContinueStatement&) override { ++counts[22]; }
};

TEST(AstBenchmarks, DispatchesEveryExpressionAndStatementKind) {
  using Statements = Array<UniquePtr<ast::Statement>>;
  Array<UniquePtr<Statements>> corpus;
  for (const auto& item : programs) corpus.push_back(UniquePtr<Statements>(new Statements(Parser::parse(Lexer::tokenize(item.source)))));
  AstWalker visitor;
  measure([&] {
    visitor = AstWalker{};
    for (const auto& ast : corpus) visitor.walk(*ast);
  }, [&] {
    for (std::size_t i = 0; i < AstWalker::kindCount; ++i) ASSERT_GT(visitor.counts[i], 0u) << "Не посещён вид AST " << i;
  }, "walkAllAstKinds");
}
}
}
