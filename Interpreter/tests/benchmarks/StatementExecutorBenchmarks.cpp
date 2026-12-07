#include "RuntimeSupport.h"
#include "ProgramCases.h"

namespace minilang::bench {
namespace {
class StatementExecutorBenchmarks : public testing::TestWithParam<ScriptCase> {};
TEST_P(StatementExecutorBenchmarks, PreparedAstWithFreshContext) {
  const auto item = GetParam();
  const auto ast = Parser::parse(Lexer::tokenize(item.source));
  std::string result;
  measure([&] {
    Runtime runtime(item.input);
    runtime.statements.executeStatements(ast);
    result = runtime.output.str();
  }, [&] { ASSERT_EQ(result, item.expected); }, "executeStatementsWithFreshContext");
}
INSTANTIATE_TEST_SUITE_P(Language, StatementExecutorBenchmarks, testing::ValuesIn(programs), caseName);

class StatementErrorBenchmarks : public testing::TestWithParam<ErrorCase> {};
TEST_P(StatementErrorBenchmarks, PreparedAstWithFreshContext) {
  const auto item = GetParam();
  const auto ast = Parser::parse(Lexer::tokenize(item.source));
  const auto action = [&] {
    Runtime runtime(item.input);
    runtime.statements.executeStatements(ast);
  };
  if (std::string(item.name).starts_with("ReadNumber") || std::string(item.name) == "ReadLineEof") {
    measureError<std::runtime_error>(action, item.message, "rejectRuntimeError");
  } else {
    measureError(action, item.message, "rejectRuntimeError");
  }
}
INSTANTIATE_TEST_SUITE_P(Errors, StatementErrorBenchmarks, testing::ValuesIn(runtimeErrors), errorName);

TEST(StatementControlBenchmarks, DirectFunctionRestoresCallerState) {
  const auto ast = Parser::parse(Lexer::tokenize("function f(x) -> x + 1 end"));
  const auto* function = dynamic_cast<const ast::Function*>(ast[0].get());
  ASSERT_NE(function, nullptr);
  Runtime runtime;
  Optional<Value> callerReturn;
  runtime.context.currentReturn = &callerReturn;
  runtime.context.loopControl = ExecutionContext::LoopControl::Continue;
  Array<Value> arguments;
  arguments.push_back(2.0);
  Value result;
  measure([&] { result = runtime.statements.executeFunction(*function, arguments); }, [&] {
    ASSERT_EQ(std::get<double>(result), 3.0);
    ASSERT_EQ(runtime.context.currentReturn, &callerReturn);
    ASSERT_EQ(runtime.context.loopControl, ExecutionContext::LoopControl::Continue);
  }, "executeFunction");
}

TEST(StatementControlBenchmarks, RejectsNullStatement) {
  Array<UniquePtr<ast::Statement>> ast;
  ast.push_back(UniquePtr<ast::Statement>{});
  Runtime runtime;
  measureError([&] { runtime.statements.executeStatements(ast); }, "пустая инструкция", "rejectNullStatement");
}

TEST(StatementControlBenchmarks, OutputFailure) {
  const auto ast = Parser::parse(Lexer::tokenize("print 1"));
  Runtime runtime;
  runtime.output.setstate(std::ios::badbit);
  measureError<std::runtime_error>([&] { runtime.statements.executeStatements(ast); }, "записать результат", "rejectOutputFailure");
}
}
}
