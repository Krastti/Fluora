#include "RuntimeSupport.h"
#include "ProgramCases.h"

namespace fluora::bench {
namespace {
class InterpreterBenchmarks : public testing::TestWithParam<ScriptCase> {};
TEST_P(InterpreterBenchmarks, ExecutePreparedProgram) {
  const auto item = GetParam();
  const auto ast = Parser::parse(Lexer::tokenize(item.source));
  std::string result;
  measure([&] {
    std::istringstream input(item.input);
    std::ostringstream output;
    Interpreter::execute(ast, input, output);
    result = output.str();
  }, [&] { ASSERT_EQ(result, item.expected); }, "executePreparedAst");
}
INSTANTIATE_TEST_SUITE_P(Language, InterpreterBenchmarks, testing::ValuesIn(programs), caseName);

TEST(InterpreterFacadeBenchmarks, OutputOnlyOverloadStartsWithEmptyEnvironment) {
  const auto ast = Parser::parse(Lexer::tokenize("remember x = 1\nprint x"));
  std::string result;
  measure([&] {
    std::ostringstream output;
    Interpreter::execute(ast, output);
    result = output.str();
  }, [&] { ASSERT_EQ(result, "1.0\n"); }, "executeWithFreshEnvironment");
  const auto missing = Parser::parse(Lexer::tokenize("print x"));
  measureError([&] { std::ostringstream output; Interpreter::execute(missing, output); }, "неизвестная переменная", "rejectMissingVariable");
}

TEST(InterpreterFacadeBenchmarks, LongArithmeticLoop) {
  const auto ast = Parser::parse(Lexer::tokenize(
    "remember sum = 0\nfor i in range(10000)\nremember sum = sum + i\nend\nprint sum"));
  std::string result;
  measure([&] {
    std::ostringstream output;
    Interpreter::execute(ast, output);
    result = output.str();
  }, [&] { ASSERT_EQ(result, "49995000.0\n"); }, "execute10000IterationLoop");
}

TEST(InterpreterFacadeBenchmarks, ReusesPreparedFractionInLoop) {
  const auto ast = Parser::parse(Lexer::tokenize(
    "remember sum = 0\nfor i in range(100000)\n sum += -0.125\nend\nprint sum"));
  std::string result;
  measure([&] {
    std::ostringstream output;
    Interpreter::execute(ast, output);
    result = output.str();
  }, [&] { ASSERT_EQ(result, "-12500.0\n"); }, "execute100000LiteralAdditions");
}

TEST(ExecutionContextBenchmarks, Construction) {
  std::istringstream input;
  std::ostringstream output;
  bool valid = false;
  measure([&] {
    ExecutionContext context(input, output);
    valid = &context.input == &input && &context.output == &output && &context.rootFrame == context.currentFrame &&
      context.currentFrame->control.kind() == ExecutionControl::Kind::Normal;
  }, [&] { ASSERT_TRUE(valid); }, "createContext");
}
}
}
