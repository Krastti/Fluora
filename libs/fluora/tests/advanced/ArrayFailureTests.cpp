#include <gtest/gtest.h>

#include "support/AllocationFailure.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/runtime/interpreter.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/modules/statementExecutor.h"
#include "fluora/runtime/value.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

TEST(MiniLangArrayFailure, RejectsInvalidPrograms) {
  for (const auto* source : {
      "remember a[] = {1,}", "remember a[] = {1,,2}",
      "remember a[] = {{1}}", "const a[] = 0",
      "remember a[-1] = {}", "remember a[1.5] = {}",
      "remember a[0] = 1", "remember a[1] = {1,2}",
      "remember a[] = {1}\nprint a[1]", "remember a[] = {1}\na[-1] = 2",
      "remember a[] = {1}\nremember b = a", "remember a[] = {1}\nprint a + \"x\"",
      "remember a[] = {1}\nremember b[] = {a}", "remember a = 1\nprint a[0]"}) {
    SCOPED_TRACE(source);
    Parser parser;
    Interpreter interpreter;
    std::ostringstream output;
    EXPECT_THROW(interpreter.execute(parser.parse(Lexer::tokenize(source)), output), std::invalid_argument);
  }
}

TEST(MiniLangArrayFailure, RejectsUnsafeNumericConversions) {
  for (const double n : {-1.0, 0.5, std::numeric_limits<double>::infinity(),
      std::ldexp(1.0, std::numeric_limits<std::size_t>::digits)}) {
    EXPECT_THROW(minilang::arrayPosition(minilang::Value{n}), std::invalid_argument);
  }
  EXPECT_THROW(minilang::arrayPosition(minilang::Value{true}), std::invalid_argument);
}

TEST(MiniLangArrayFailure, RevalidatesTargetAfterRightHandSide) {
  for (const auto* replacement : {"remember a[] = {4,5}", "remember a = 0", "remember a[] = {}"}) {
    Parser parser;
    Interpreter interpreter;
    std::ostringstream output;
    const std::string source = std::string("remember a[] = {1,2}\n"
                                           "function change() ->\n"
                                           "global a\n") + replacement + "\nreturn 9\nend\na[1] = change()\nprint a";
    if (std::string(replacement) == "remember a[] = {4,5}") {
      interpreter.execute(parser.parse(Lexer::tokenize(source)), output);
      EXPECT_EQ(output.str(), "{4.0, 9.0}\n");
    } else {
      EXPECT_THROW(interpreter.execute(parser.parse(Lexer::tokenize(source)), output), std::invalid_argument);
    }
  }
}

TEST(MiniLangArrayFailure, RejectsExcessBeforeInitializerEffects) {
  Parser parser;
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parser.parse(Lexer::tokenize(
    "function effect() ->\nprint 99\nreturn 1\nend\nremember a[0] = effect()")), output), std::invalid_argument);
  EXPECT_EQ(output.str(), "");
}

TEST(MiniLangArrayFailure, ReleasesPartialArrayOnElementError) {
  auto tokens = Lexer::tokenize("remember a[] = {\"long string exceeding small string storage\", 1 / 0}");
  auto program = Parser::parse(tokens);
  Interpreter interpreter;
  std::ostringstream output;
  std::ptrdiff_t balance = 0;
  bool failed = false;
  {
    test::TrackAllocations guard(balance);
    try {
      interpreter.execute(program, output);
    } catch (const std::invalid_argument&) {
      failed = true;
    }
  }
  EXPECT_TRUE(failed);
  EXPECT_EQ(balance, 0);
}

TEST(MiniLangArrayFailure, FailedStringCopyKeepsOriginalElement) {
  minilang::Value value = std::string(100, 'a');
  bool failed = false;
  {
    test::RejectAllocations guard;
    try {
      (void)minilang::toScalar(value);
    } catch (const std::bad_alloc&) {
      failed = true;
    }
  }
  EXPECT_TRUE(failed);
  EXPECT_EQ(std::get<std::string>(value), std::string(100, 'a'));
}

TEST(MiniLangArrayFailure, RejectsWholeArraysAcrossLanguageBoundaries) {
  for (const auto* suffix : {"const b = a", "print \"x\" + a", "print a == a",
      "when a\nprint 1\nend", "function f(x) -> x\nprint f(a)",
      "function f() -> a\nprint f()", "function f() ->\nreturn a\nend\nprint f()",
      "struct S ->\nx\nend\nremember s = S(a)",
      "remember b[] = {a}", "a[0] += 1", "print a[0][0]"}) {
    SCOPED_TRACE(suffix);
    std::ostringstream output;
    EXPECT_THROW(Interpreter::execute(
      Parser::parse(Lexer::tokenize(std::string("remember a[] = {1}\n") + suffix)), output),
      std::invalid_argument);
  }
}

TEST(MiniLangArrayFailure, ChecksConstantBeforeSizeEffects) {
  std::ostringstream output;
  EXPECT_THROW(Interpreter::execute(Parser::parse(Lexer::tokenize(
    "const a = 1\n"
    "function size() ->\n"
    "print 99\n"
    "return 2\n"
    "end\n"
    "remember a[size()] = {}")), output), std::invalid_argument);
  EXPECT_EQ(output.str(), "");
}

TEST(MiniLangArrayFailure, KeepsPreviousValueAndInitializerEffectsOnFailure) {
  std::istringstream input;
  std::ostringstream output;
  minilang::ExecutionContext context(input, output, nullptr);
  minilang::ExpressionEvaluator expressions(context);
  minilang::StatementExecutor statements(context, expressions);
  context.environment.assign("a", 42.0);
  auto program = Parser::parse(Lexer::tokenize("remember n = 0\nremember a[] = {n++, 1 / 0}"));
  EXPECT_THROW(statements.executeStatements(program), std::invalid_argument);
  EXPECT_EQ(std::get<double>(context.environment.lookup("a")), 42.0);
  EXPECT_EQ(std::get<double>(context.environment.lookup("n")), 1.0);
}

TEST(MiniLangArrayFailure, ResolvesCurrentArrayAfterIndexEffects) {
  for (const auto* replacement : {"remember a[] = {4,5}", "remember a = 0", "remember a[] = {}"}) {
    for (const auto* operation : {"print a[index()]", "a[index()] = 9"}) {
      std::ostringstream output;
      const std::string source = std::string("remember a[] = {1,2}\n"
                                             "function index() ->\n"
                                             "global a\n") + replacement + "\nprint 7\nreturn 1\nend\n" + operation;
      auto program = Parser::parse(Lexer::tokenize(source));
      if (std::string(replacement) == "remember a[] = {4,5}") {
        Interpreter::execute(program, output);
        EXPECT_EQ(output.str(), std::string(operation).starts_with("print") ? "7.0\n5.0\n" : "7.0\n");
      } else {
        EXPECT_THROW(Interpreter::execute(program, output), std::invalid_argument);
        EXPECT_EQ(output.str(), "7.0\n");
      }
    }
  }
}
