#include "fluora/ast/statements.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/modules/statementExecutor.h"

#include <gtest/gtest.h>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace {
using Statements = Array<UniquePtr<ast::Statement>>;
using Tree = ast::ExpressionTree;
using Control = minilang::ExecutionControl;

template<typename... Nodes>
Statements block(Nodes*... nodes) {
  Statements result;
  (result.push_back(UniquePtr<ast::Statement>(nodes)), ...);
  return result;
}

Tree number(const char* value) {
  return Tree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral(value)));
}

Tree name(const char* value) {
  return Tree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier(value)));
}

Tree less(Tree left, Tree right) {
  return Tree::makeBinary(TokenType::Less, std::move(left), std::move(right));
}

Tree call(const char* function, Array<Tree> arguments = {}) {
  return Tree::makeLeaf(UniquePtr<ast::Expr>(new ast::Call(function, std::move(arguments))));
}

// Оба вида цикла получают одинаковое тело; счётчик repeat меняется самим телом
ast::Statement* loop(bool useFor, const char* counter, Statements body) {
  if (useFor) return new ast::For(std::string(counter) + "Index", number("3"), std::move(body));
  return new ast::RepeatWhile(less(name(counter), number("3")), std::move(body));
}

class AutomataStatementExecutor : public testing::Test {
protected:
  std::istringstream input;
  std::ostringstream output;
  minilang::ExecutionContext context{input, output, nullptr};
  minilang::ExpressionEvaluator expressions{context};
  minilang::StatementExecutor executor{context, expressions};

  void SetUp() override {
    context.executeFunction = [this](const ast::Function& function, const Array<minilang::Value>& arguments) {
      return executor.executeFunction(function, arguments);
    };
  }
};

static_assert(!std::is_copy_constructible_v<minilang::ExecutionContext>);
static_assert(!std::is_move_constructible_v<minilang::ExecutionContext>);
}

TEST_F(AutomataStatementExecutor, NestedLoopsConsumeTheirOwnConditionalSignal) {
  for (bool outerFor : {false, true}) {
    for (bool innerFor : {false, true}) {
      for (bool useBreak : {false, true}) {
        SCOPED_TRACE(testing::Message() << outerFor << innerFor << useBreak);
        output.str("");
        context.environment.assign("outer", 0.0);
        context.environment.assign("inner", 0.0);
        ast::Statement* signal = useBreak
          ? static_cast<ast::Statement*>(new ast::BreakStatement)
          : static_cast<ast::Statement*>(new ast::ContinueStatement);
        auto inner = block(
          new ast::Remember("inner", number("1"), TokenType::PlusEquals),
          new ast::When(less(number("0"), number("1")), block(signal), {}),
          new ast::Print(number("99")));
        auto outer = block(
          new ast::Remember("outer", number("1"), TokenType::PlusEquals),
          new ast::Remember("inner", number("0")),
          loop(innerFor, "inner", std::move(inner)),
          new ast::Print(number("5")));
        const auto program = block(loop(outerFor, "outer", std::move(outer)));
        executor.executeStatements(program);
        EXPECT_EQ(output.str(), "5.0\n5.0\n5.0\n");
        EXPECT_EQ(expressions.lookupNumber("inner"), useBreak ? 1.0 : 3.0);
        EXPECT_EQ(context.currentFrame, &context.rootFrame);
        EXPECT_EQ(context.rootFrame.control.kind(), Control::Kind::Normal);
      }
    }
  }
}

TEST_F(AutomataStatementExecutor, ReturnPassesThroughTwoLoopsAndSkipsRemainder) {
  auto inner = block(new ast::Return(number("7")), new ast::Print(number("99")));
  auto outer = block(new ast::RepeatWhile(less(number("0"), number("1")), std::move(inner)),
                     new ast::Print(number("98")));
  ast::Function function("nested", {}, {}, block(new ast::For("i", number("3"), std::move(outer)),
                                                new ast::Print(number("97"))));
  EXPECT_EQ(std::get<double>(executor.executeFunction(function, {})), 7.0);
  EXPECT_TRUE(output.str().empty());
  EXPECT_EQ(context.currentFrame, &context.rootFrame);
}

TEST_F(AutomataStatementExecutor, RecursiveAndNestedCallsPreserveCallerControl) {
  Array<std::string> parameters;
  parameters.push_back("n");
  Array<Tree> next;
  next.push_back(Tree::makeBinary(TokenType::Minus, name("n"), number("1")));
  ast::Function recursive("recursive", std::move(parameters), {}, block(
    new ast::When(less(name("n"), number("1")), block(new ast::Return(number("7"))), {}),
    new ast::Return(call("recursive", std::move(next))), new ast::Print(number("99"))));
  context.functions.insert("recursive", &recursive);
  Array<Tree> start;
  start.push_back(number("3"));
  ast::Function wrapper("wrapper", {}, {}, block(new ast::Return(call("recursive", std::move(start)))));
  context.rootFrame.control.signalContinue();
  EXPECT_EQ(std::get<double>(executor.executeFunction(wrapper, {})), 7.0);
  EXPECT_EQ(context.currentFrame, &context.rootFrame);
  EXPECT_EQ(context.rootFrame.control.kind(), Control::Kind::Continue);
  EXPECT_TRUE(output.str().empty());
}

TEST_F(AutomataStatementExecutor, FailureRestoresCallerFrameAndItsSignal) {
  ast::Function bad("bad", {}, {}, block(new ast::Return(name("missing"))));
  context.functions.insert("bad", &bad);
  ast::Function wrapper("wrapper", {}, {}, block(new ast::Return(call("bad"))));
  context.rootFrame.control.signalBreak();
  EXPECT_THROW(executor.executeFunction(wrapper, {}), std::invalid_argument);
  EXPECT_EQ(context.currentFrame, &context.rootFrame);
  EXPECT_EQ(context.rootFrame.control.kind(), Control::Kind::Break);
  context.rootFrame.control.consumeLoopSignal();
  ast::Function valid("valid", {}, number("4"));
  EXPECT_EQ(std::get<double>(executor.executeFunction(valid, {})), 4.0);
}

TEST_F(AutomataStatementExecutor, RejectsReturnOutsideFunctionAndEscapingLoopSignals) {
  const auto outside = block(new ast::Return(number("1")));
  EXPECT_THROW(executor.executeStatements(outside), std::invalid_argument);
  for (bool useBreak : {false, true}) {
    ast::Statement* signal = useBreak
      ? static_cast<ast::Statement*>(new ast::BreakStatement)
      : static_cast<ast::Statement*>(new ast::ContinueStatement);
    ast::Function bad("bad", {}, number("8"), block(signal, new ast::Print(number("99"))));
    EXPECT_THROW(executor.executeFunction(bad, {}), std::invalid_argument);
    EXPECT_EQ(context.currentFrame, &context.rootFrame);
    EXPECT_EQ(context.rootFrame.control.kind(), Control::Kind::Normal);
  }
  EXPECT_TRUE(output.str().empty());
}

TEST_F(AutomataStatementExecutor, DoesNotEnterBlockWithPendingSignal) {
  context.rootFrame.control.signalBreak();
  const auto program = block(new ast::Print(number("99")));
  executor.executeStatements(program);
  EXPECT_TRUE(output.str().empty());
  EXPECT_EQ(context.rootFrame.control.kind(), Control::Kind::Break);
}

#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/parser/modules/StatementParser.h"

TEST(AutomataParser, AcceptsControlInBothBranchesAndNestedFunctionBlocks) {
  for (const std::string source : {
      "for i in range(2)\nwhen i == 0\nbreak\notherwise\ncontinue\nend\nend",
      "repeat while 1 < 2\nwhen 1 < 2\ncontinue\notherwise\nbreak\nend\nend",
      "function f() ->\nfor i in range(2)\nwhen i == 0\nglobal x\nreturn 1\notherwise\nglobal y\nreturn 2\nend\nend\nreturn 0\nend",
      "function f() -> 1 end"}) {
    EXPECT_NO_THROW(Parser::parse(Lexer::tokenize(source))) << source;
  }
}

TEST(AutomataParser, RejectsControlOutsideContextAndNestedFunctions) {
  for (const std::string source : {
      "break", "continue", "return 1", "global x",
      "for i in range(1)\nend\nbreak",
      "repeat while 1 < 2\nend\ncontinue",
      "function f() ->\nbreak\nend",
      "function f() ->\nfunction g() -> 1 end\nend"}) {
    EXPECT_THROW(Parser::parse(Lexer::tokenize(source)), std::invalid_argument) << source;
  }
}

TEST(AutomataParser, UnwindsUnclosedBlocksAndStartsNextParseAtRoot) {
  const auto tokens = Lexer::tokenize("for i in range(2)\nwhen i == 0\nbreak\n");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser statements(context, expressions);
  EXPECT_THROW(statements.parseStatement(), std::invalid_argument);
  EXPECT_FALSE(context.machine().canUseLoopControl());
  EXPECT_FALSE(context.machine().canUseFunctionControl());
  EXPECT_NO_THROW(Parser::parse(Lexer::tokenize("print 1")));
  EXPECT_THROW(Parser::parse(Lexer::tokenize("break")), std::invalid_argument);
}
