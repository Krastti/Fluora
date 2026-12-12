#include "RuntimeSupport.h"
#include "ProgramCases.h"

namespace minilang::bench {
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

TEST(ObserverBenchmarks, BalancedStatementExpressionAndResultEvents) {
  const auto ast = Parser::parse(Lexer::tokenize("remember x = 1\nprint x + 2"));
  CountingObserver observer;
  std::string result;
  measure([&] {
    observer = CountingObserver{};
    std::ostringstream output;
    Interpreter::execute(ast, output, &observer);
    result = output.str();
  }, [&] {
    ASSERT_EQ(result, "3.0\n");
    ASSERT_EQ(observer.statements, 2u);
    ASSERT_EQ(observer.expressions, 4u);
    ASSERT_EQ(observer.results, 4u);
    ASSERT_EQ(observer.leaves, 6u);
  }, "executeWithObserver");
}

TEST(ObserverBenchmarks, UnwindsFailedExpressionAndStatement) {
  const auto ast = Parser::parse(Lexer::tokenize("print 1 / 0"));
  CountingObserver observer;
  bool caught = false;
  measure([&] {
    observer = CountingObserver{};
    std::ostringstream output;
    caught = false;
    try { Interpreter::execute(ast, output, &observer); }
    catch (const std::invalid_argument&) { caught = true; }
  }, [&] {
    ASSERT_TRUE(caught);
    ASSERT_EQ(observer.expressions, 3u);
    ASSERT_EQ(observer.leaves, observer.statements + observer.expressions);
    ASSERT_EQ(observer.results, 2u);
  }, "unwindWithObserver");
}

TEST(ExecutionContextBenchmarks, ConstructionAndFailedCallWithNoObserver) {
  std::istringstream input;
  std::ostringstream output;
  bool valid = false;
  measure([&] {
    ExecutionContext context(input, output, nullptr);
    context.leaveFailedCall();
    valid = &context.input == &input && &context.output == &output && &context.rootFrame == context.currentFrame &&
      context.currentFrame->control.kind() == ExecutionControl::Kind::Normal;
  }, [&] { ASSERT_TRUE(valid); }, "createContextAndLeaveCall");
}

TEST(ExecutionContextBenchmarks, FailedCallSuppressesObserverException) {
  Runtime runtime;
  CountingObserver observer;
  ExecutionContext context(runtime.input, runtime.output, &observer);
  measure([&] { observer.leaves = 0; context.leaveFailedCall(); }, [&] { ASSERT_EQ(observer.leaves, 1u); }, "notifyFailedCall");
  observer.throwOnLeave = true;
  measure([&] { observer.leaves = 0; context.leaveFailedCall(); }, [&] { ASSERT_EQ(observer.leaves, 1u); }, "suppressObserverException");
}
}
}

namespace minilang::bench {
TEST(ObserverBenchmarks, ArrayOutputEvents) {
  const auto ast = Parser::parse(Lexer::tokenize("remember a[] = {1, 2}\nprint a"));
  CountingObserver observer;
  std::string result;
  measure([&] {
    observer = CountingObserver{};
    std::ostringstream output;
    Interpreter::execute(ast, output, &observer);
    result = output.str();
  }, [&] {
    ASSERT_EQ(result, "{1.0, 2.0}\n");
    ASSERT_EQ(observer.expressions, 3u);
    ASSERT_EQ(observer.results, 3u);
    ASSERT_EQ(observer.leaves, 5u);
  }, "executeArrayWithObserver");
}

TEST(ObserverBenchmarks, FailedCallbacksPreserveOriginalException) {
  struct FailingObserver : CountingObserver {
    void leaveCall(const Value* value) override {
      CountingObserver::leaveCall(value);
      if (!value) throw std::runtime_error("observer failure");
    }
  } observer;
  const auto ast = Parser::parse(Lexer::tokenize("print 1 / 0"));
  measureError([&] {
    std::ostringstream output;
    Interpreter::execute(ast, output, &observer);
  }, "деление на ноль", "preserveOriginalException");
}
}
