#include "BenchmarkSupport.h"
#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <string>
#include <utility>

namespace minilang::bench {
namespace {

TEST(StatementMachineSetupBenchmarks, ConstructParserAndDestroy) {
  const auto tokens = Lexer::tokenize("");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  measure([&] { StatementParser parser(context, expressions); }, [&] {
    ASSERT_EQ(context.position(), 0u);
    ASSERT_FALSE(context.machine().canUseLoopControl());
  }, "constructStatementParserAndDestroy");
}

TEST(StatementMachineSetupBenchmarks, ReuseParserForSimpleStatement) {
  const auto tokens = Lexer::tokenize("print 1");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser parser(context, expressions);
  UniquePtr<ast::Statement> result;
  measure([&] {
    result.reset();
    context.moveTo(0);
    result = parser.parseTopLevelStatement();
  }, [&] {
    ASSERT_NE(dynamic_cast<const ast::Print*>(result.get()), nullptr);
    ASSERT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
  }, "reuseParserAndReplaceStatement");
}

class StatementMachineScalingBenchmarks : public testing::TestWithParam<std::size_t> {};

TEST_P(StatementMachineScalingBenchmarks, FlatTopLevelAndSingleBody) {
  const auto count = GetParam();
  std::string source;
  for (std::size_t i = 0; i < count; ++i) source += "print 1\n";
  const auto flatTokens = Lexer::tokenize(source);
  const auto blockTokens = Lexer::tokenize("when 1 < 2\n" + source + "end");
  Array<UniquePtr<ast::Statement>> result;
  measure([&] { result = Parser::parse(flatTokens); }, [&] {
    ASSERT_EQ(result.size(), count);
    ASSERT_NE(dynamic_cast<const ast::Print*>(result[count - 1].get()), nullptr);
  }, "parseFlatAndReplaceAst");
  result = {};
  measure([&] { result = Parser::parse(blockTokens); }, [&] {
    ASSERT_EQ(result.size(), 1u);
    const auto* branch = dynamic_cast<const ast::When*>(result[0].get());
    ASSERT_NE(branch, nullptr);
    ASSERT_EQ(branch->thenBranch.size(), count);
  }, "parseSingleBodyAndReplaceAst");
}

TEST_P(StatementMachineScalingBenchmarks, UniqueFunctionParameters) {
  const auto count = GetParam();
  std::string source = "function f(";
  for (std::size_t i = 0; i < count; ++i) {
    if (i != 0) source += ',';
    source += "parameter_" + std::to_string(i);
  }
  source += ") -> 1 end";
  const auto tokens = Lexer::tokenize(source);
  Array<UniquePtr<ast::Statement>> result;
  measure([&] { result = Parser::parse(tokens); }, [&] {
    ASSERT_EQ(result.size(), 1u);
    const auto* function = dynamic_cast<const ast::Function*>(result[0].get());
    ASSERT_NE(function, nullptr);
    ASSERT_EQ(function->parameters.size(), count);
    ASSERT_EQ(function->parameters[count - 1], "parameter_" + std::to_string(count - 1));
  }, "parseUniqueParametersAndReplaceAst");
}

TEST_P(StatementMachineScalingBenchmarks, UniqueStructFields) {
  const auto count = GetParam();
  std::string source = "struct Wide\n";
  for (std::size_t i = 0; i < count; ++i) source += "field_" + std::to_string(i) + '\n';
  source += "end";
  const auto tokens = Lexer::tokenize(source);
  Array<UniquePtr<ast::Statement>> result;
  measure([&] { result = Parser::parse(tokens); }, [&] {
    ASSERT_EQ(result.size(), 1u);
    const auto* structure = dynamic_cast<const ast::StructDeclaration*>(result[0].get());
    ASSERT_NE(structure, nullptr);
    ASSERT_EQ(structure->fields.size(), count);
    ASSERT_EQ(structure->defaults.size(), count);
    ASSERT_EQ(structure->fields[count - 1], "field_" + std::to_string(count - 1));
  }, "parseUniqueFieldsAndReplaceAst");
}

INSTANTIATE_TEST_SUITE_P(Sizes, StatementMachineScalingBenchmarks,
  testing::Values(std::size_t{64}, std::size_t{256}, std::size_t{1024}, std::size_t{4096}),
  [](const auto& info) { return "N" + std::to_string(info.param); });

class StatementMachineDepthBenchmarks : public testing::TestWithParam<std::size_t> {};

TEST_P(StatementMachineDepthBenchmarks, MixedBlocksAndOtherwise) {
  const auto depth = GetParam();
  std::string source;
  for (std::size_t i = 0; i < depth; ++i) {
    if (i % 3 == 0) source += "when 1 < 2\n";
    else if (i % 3 == 1) source += "repeat while 1 < 2\n";
    else source += "for i in range(1)\n";
  }
  source += "print 7\n";
  for (std::size_t i = depth; i > 0; --i) {
    if ((i - 1) % 3 == 0) source += "otherwise\nprint 8\n";
    source += "end\n";
  }
  const auto tokens = Lexer::tokenize(source);
  Array<UniquePtr<ast::Statement>> result;
  // Замена включает обычное уничтожение предыдущего AST; глубина ограничена 1024
  measure([&] { result = Parser::parse(tokens); }, [&] {
    ASSERT_EQ(result.size(), 1u);
    const ast::Statement* current = result[0].get();
    for (std::size_t i = 0; i < depth; ++i) {
      const Array<UniquePtr<ast::Statement>>* body = nullptr;
      if (i % 3 == 0) {
        const auto* branch = dynamic_cast<const ast::When*>(current);
        ASSERT_NE(branch, nullptr);
        ASSERT_EQ(branch->otherwiseBranch.size(), 1u);
        body = &branch->thenBranch;
      } else if (i % 3 == 1) {
        const auto* loop = dynamic_cast<const ast::RepeatWhile*>(current);
        ASSERT_NE(loop, nullptr);
        body = &loop->body;
      } else {
        const auto* loop = dynamic_cast<const ast::For*>(current);
        ASSERT_NE(loop, nullptr);
        body = &loop->body;
      }
      ASSERT_EQ(body->size(), 1u);
      current = (*body)[0].get();
    }
    ASSERT_NE(dynamic_cast<const ast::Print*>(current), nullptr);
  }, "parseMixedBlocksAndReplaceAst");
}

TEST_P(StatementMachineDepthBenchmarks, ReuseParserAfterUnclosedBlocks) {
  const auto depth = GetParam();
  std::string source = "function f() ->\n";
  for (std::size_t i = 0; i < depth; ++i) source += "for i in range(1)\n";
  source += "return 1\n";
  const auto tokens = Lexer::tokenize(source);
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser parser(context, expressions);
  measureError([&] {
    context.moveTo(0);
    (void)parser.parseTopLevelStatement();
  }, "Ожидался end", "parseAndUnwindUnclosedBlocks");
  EXPECT_FALSE(context.machine().canUseLoopControl());
  EXPECT_FALSE(context.machine().canUseFunctionControl());
}

INSTANTIATE_TEST_SUITE_P(Depths, StatementMachineDepthBenchmarks,
  testing::Values(std::size_t{16}, std::size_t{64}, std::size_t{256}, std::size_t{1024}),
  [](const auto& info) { return "D" + std::to_string(info.param); });

}
}
