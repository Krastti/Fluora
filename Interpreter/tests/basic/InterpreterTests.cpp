#include <gtest/gtest.h>

#include "runtime/interpreter.h"
#include "lexer/lexer.h"
#include "parser/parser.h"

#include <sstream>
#include <stdexcept>
#include <string>

namespace {
auto parseProgram(const std::string& source) {
  Parser parser;
  return parser.parse(Lexer::tokenize(source));
}

std::string runProgram(const std::string& source) {
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parseProgram(source), output);
  return output.str();
}
}

TEST(InterpreterTests, RejectsFractionalRemainderOperands) {
  EXPECT_THROW(runProgram("print 7.5 % 2"), std::invalid_argument);
}

TEST(InterpreterTests, AllowsMultilineFunctionWithOnlyAReturnLine) {
  EXPECT_EQ(runProgram("function f() ->\nreturn 2\nend\nprint f()"), "2.0\n");
}

TEST(InterpreterTests, EvaluatesDecimalLiteralsInExpressions) {
  EXPECT_EQ(runProgram("print 0.25 + 2.5 * 2\nprint 3.0 - 4.5\nprint 1.25 < 1.5"),
            "5.25\n-1.5\ntrue\n");
}

TEST(InterpreterTests, RepeatWhileSkipsTheBodyWhenInitiallyFalse) {
  EXPECT_EQ(runProgram("repeat while 1 > 2\nprint missing\nend\nprint 3"), "3.0\n");
}

TEST(InterpreterTests, PrintsStringsWithoutQuotesAndPreservesContents) {
  EXPECT_EQ(runProgram("remember text = \"hello world\"\r\nprint text\nprint \"\"\n"
                       "print \"a\tb\\c\"\nprint \"Привет\""),
            "hello world\n\na\tb\\c\nПривет\n");
}

TEST(InterpreterTests, EmptyProgramProducesNoOutput) {
  EXPECT_EQ(runProgram("\n\r\n"), "");
}

TEST(InterpreterTests, ReportsUnknownAndCaseSensitiveVariableNames) {
  EXPECT_THROW(runProgram("print unknown"), std::invalid_argument);
  EXPECT_THROW(runProgram("remember x = 1\nprint X"), std::invalid_argument);
}

TEST(InterpreterTests, RejectsDivisionByPositiveAndNegativeZero) {
  EXPECT_THROW(runProgram("print 1 / 0"), std::invalid_argument);
  EXPECT_THROW(runProgram("print 1 / (0 / (0 - 1))"), std::invalid_argument);
}

TEST(InterpreterTests, RejectsDivisionByNegativeZeroLiteral) {
  for (const auto* source : {"print 1 / -0", "print 1 / -0.0"}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
}

TEST(BasicInterpreter, Adds) {
  EXPECT_EQ(runProgram("print 2 + 3"), "5.0\n");
}

TEST(BasicInterpreter, Subtracts) {
  EXPECT_EQ(runProgram("print 3 - 2"), "1.0\n");
}

TEST(BasicInterpreter, Multiplies) {
  EXPECT_EQ(runProgram("print 2 * 3"), "6.0\n");
}

TEST(BasicInterpreter, Divides) {
  EXPECT_EQ(runProgram("print 6 / 2"), "3.0\n");
}

TEST(BasicInterpreter, Remainder) {
  EXPECT_EQ(runProgram("print 5 % 2"), "1.0\n");
}

TEST(BasicInterpreter, Compares) {
  EXPECT_EQ(runProgram("print 2 < 3"), "true\n");
}

TEST(BasicInterpreter, Assigns) {
  EXPECT_EQ(runProgram("remember x = 2\nprint x"), "2.0\n");
}

TEST(BasicInterpreter, SelectsWhen) {
  EXPECT_EQ(runProgram("when 2 < 3\nprint 1\nend"), "1.0\n");
}

TEST(BasicInterpreter, SelectsOtherwise) {
  EXPECT_EQ(runProgram("when 2 > 3\nprint 1\notherwise\nprint 2\nend"), "2.0\n");
}

TEST(BasicInterpreter, Repeats) {
  EXPECT_EQ(runProgram("remember x = 0\nrepeat while x < 1\nremember x = x + 1\nend\nprint x"), "1.0\n");
}

TEST(BasicInterpreter, RunsFor) {
  EXPECT_EQ(runProgram("for i in range(1)\nprint i\nend"), "0.0\n");
}

TEST(BasicInterpreter, CallsFunction) {
  EXPECT_EQ(runProgram("function f(x) -> x end\nprint f(2)"), "2.0\n");
}

TEST(BasicInterpreter, Updates) {
  EXPECT_EQ(runProgram("remember x = 2\nx++\nprint x"), "3.0\n");
}

TEST(BasicInterpreter, Concatenates) {
  EXPECT_EQ(runProgram("print \"a\" + \"b\""), "ab\n");
}

TEST(BasicInterpreter, ReadsStructField) {
  EXPECT_EQ(runProgram("struct P\nx\nend\nremember p = P(2)\nprint p.x"), "2.0\n");
}

TEST(BasicInterpreter, ReadsFromSuppliedStream) {
  std::istringstream input("hello\n");
  std::ostringstream output;
  Interpreter::execute(parseProgram("print readLine()"), input, output);
  EXPECT_EQ(output.str(), "hello\n");
}

TEST(BasicInterpreter, AssignsStructField) {
  EXPECT_EQ(runProgram("struct P\nx\nend\nremember p = P(1)\nremember p.x = 2\nprint p.x"), "2.0\n");
}

TEST(BasicInterpreter, BreakStopsLoop) {
  EXPECT_EQ(runProgram("for i in range(2)\nprint i\nbreak\nend"), "0.0\n");
}

TEST(BasicInterpreter, ContinueSkipsRemainingBody) {
  EXPECT_EQ(runProgram("for i in range(2)\nprint i\ncontinue\nprint 9\nend"), "0.0\n1.0\n");
}
