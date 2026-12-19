#include <gtest/gtest.h>

#include "ast/statements.h"
#include "environment/value.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "runtime/interpreter.h"
#include "runtime/modules/expressionEvaluator.h"
#include "runtime/runtimeError.h"

#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace {
std::string run(const std::string& source) {
  Parser parser;
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parser.parse(Lexer::tokenize(source)), output);
  return output.str();
}
}

TEST(MiniLangArrayRuntime, CreatesMixedEmptyAndSingleArrays) {
  EXPECT_EQ(run("remember a[] = {1, \"два\", 1 < 2}\n"
                "print a\n"
                "remember b[] = {}\n"
                "print b\n"
                "remember c[] = 0\n"
                "print c"), "{1.0, \"два\", true}\n{}\n{0.0}\n");
}

TEST(MiniLangArrayRuntime, PadsAndUpdatesByIndex) {
  EXPECT_EQ(run("remember a[4] = 7\na[3] = a[0] + 2\nprint a\nprint a[3]"), "{7.0, 0.0, 0.0, 9.0}\n9.0\n");
}

TEST(MiniLangArrayRuntime, EvaluatesInitializersOnceInOrder) {
  EXPECT_EQ(run("remember n = 0\nremember a[] = {n++, n++}\nprint a\nprint n"), "{0.0, 1.0}\n2.0\n");
}

TEST(MiniLangArrayValue, PreservesIntegersInScalarsAndArrayElements) {
  const fluora::Value value = -42;
  const auto scalar = fluora::toScalar(value);
  EXPECT_EQ(std::get<int>(fluora::fromScalar(scalar)), -42);
  fluora::ArrayValue array;
  array.elements.push_back(fluora::scalarElement(value));
  array.elements.push_back(2.0);
  EXPECT_EQ(std::get<int>(fluora::elementValue(array.elements[0])), -42);
  EXPECT_EQ(fluora::ExpressionEvaluator::formatValue(array), "{-42, 2.0}");
}

TEST(MiniLangArrayValue, ChecksIntegerPositionsBeforeUnsignedConversion) {
  EXPECT_EQ(fluora::arrayPosition(0), 0u);
  EXPECT_EQ(fluora::arrayPosition(std::numeric_limits<int>::max()), std::numeric_limits<int>::max());
  EXPECT_THROW(fluora::arrayPosition(-1), fluora::EvaluationError);
  EXPECT_THROW(fluora::arrayPosition(true), fluora::EvaluationError);
}

TEST(MiniLangArrayValue, CopiesIndependentlyAndEscapesStrings) {
  fluora::ArrayValue a;
  a.elements.push_back(std::string("\n\r\t\"\\\0\177", 7) + "Привет\\n");
  fluora::Value value = a;
  a.elements[0] = 1.0;
  EXPECT_EQ(fluora::ExpressionEvaluator::formatValue(value), "{\"\\n\\r\\t\\\"\\\\\\u0000\\u007FПривет\\\\n\"}");
  fluora::Value moved = std::move(value);
  EXPECT_TRUE(std::holds_alternative<fluora::ArrayValue>(moved));
}

TEST(MiniLangArrayParser, OwnsSizeAndIndexTrees) {
  Parser parser;
  auto program = parser.parse(Lexer::tokenize("remember a[2] = {1}\nprint a[0]"));
  auto* declaration = dynamic_cast<ast::ArrayDeclaration*>(program[0].get());
  ASSERT_NE(declaration, nullptr);
  EXPECT_TRUE(declaration->size.has_value());
  EXPECT_EQ(declaration->initializers.size(), 1);
  auto* print = dynamic_cast<ast::Print*>(program[1].get());
  ASSERT_NE(print, nullptr);
  EXPECT_NE(dynamic_cast<const ast::IndexAccess*>(print->forOutput.getRoot()), nullptr);
}

TEST(MiniLangArrayLexer, PreservesBracketsAndEof) {
  auto tokens = Lexer::tokenize("[]{}");
  ASSERT_EQ(tokens.size(), 5);
  EXPECT_EQ(tokens[0].type, TokenType::LeftBracket);
  EXPECT_EQ(tokens[1].type, TokenType::RightBracket);
  EXPECT_EQ(tokens[2].type, TokenType::LeftBrace);
  EXPECT_EQ(tokens[3].type, TokenType::RightBrace);
  EXPECT_EQ(tokens[4].type, TokenType::EndOfFile);
}

TEST(MiniLangArrayRuntime, ResetsEnvironmentAndAllowsScalarReplacement) {
  EXPECT_EQ(run("remember a[] = {1}\nremember a = 3\nprint a"), "3.0\n");
  Parser parser;
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parser.parse(Lexer::tokenize("remember a[] = {1}")), output);
  EXPECT_THROW(interpreter.execute(parser.parse(Lexer::tokenize("print a")), output), std::invalid_argument);
  interpreter.execute(parser.parse(Lexer::tokenize("remember a[] = {}\nprint a")), output);
  EXPECT_EQ(output.str(), "{}\n");
}

TEST(MiniLangArrayRuntime, UsesLocalAndGlobalScopes) {
  EXPECT_EQ(run("remember a[] = {1}\n"
                "function f():\n"
                "global a\n"
                "a[0] = 8\n"
                "remember b[] = 2\n"
                "return b[0]\n"
                "end\n"
                "print f()\n"
                "print a"), "2.0\n{8.0}\n");
}

TEST(MiniLangArrayRuntime, ReportsArrayAndElementObserverValues) {
  struct Trace : Interpreter::Observer {
    int arrays = 0;
    int numbers = 0;
    void enterStatement(const ast::Statement&) override {}
    void enterExpression(const ast::Expr&) override {}
    void leaveCall(const fluora::Value* value) override {
      if (!value) return;
      if (std::holds_alternative<fluora::ArrayValue>(*value)) ++arrays;
      if (std::holds_alternative<double>(*value)) ++numbers;
    }
  } trace;
  std::ostringstream output;
  Interpreter::execute(Parser::parse(Lexer::tokenize("remember a[] = 1\nprint a\nprint a[0]")), output, &trace);
  EXPECT_EQ(trace.arrays, 1);
  EXPECT_EQ(trace.numbers, 3);
}

TEST(MiniLangArrayRuntime, ComputesSizeAndIndexOnce) {
  EXPECT_EQ(run("remember n = 2\n"
                "remember a[n++] = {7}\n"
                "print n\n"
                "a[n++ - 3] = 4\n"
                "print n\n"
                "print a"), "3.0\n4.0\n{4.0, 0.0}\n");
}

TEST(MiniLangArrayRuntime, HandlesSingleStringsAndLoopLocalNames) {
  EXPECT_EQ(run("remember x = 2\n"
                "remember a[] = x + 3\n"
                "remember b[] = \"s\"\n"
                "print a\n"
                "print b\n"
                "for i in range(1)\n"
                "remember i[] = {7}\n"
                "print i\n"
                "end\n"
                "print x"), "{5.0}\n{\"s\"}\n{7.0}\n2.0\n");
}

TEST(MiniLangArrayParser, DistinguishesInferredAndZeroSizeAndOwnsAssignment) {
  auto program = Parser::parse(Lexer::tokenize("remember a[] = {}\nremember b[0] = {}\na[0] = 2"));
  EXPECT_FALSE(dynamic_cast<const ast::ArrayDeclaration*>(program[0].get())->size.has_value());
  EXPECT_TRUE(dynamic_cast<const ast::ArrayDeclaration*>(program[1].get())->size.has_value());
  const auto* assignment = dynamic_cast<const ast::IndexAssignment*>(program[2].get());
  ASSERT_NE(assignment, nullptr);
  EXPECT_NE(assignment->index.getRoot(), nullptr);
  EXPECT_NE(assignment->right.getRoot(), nullptr);
}

TEST(MiniLangArrayParser, ParsesExplicitSizeWithoutInitializer) {
  auto program = Parser::parse(Lexer::tokenize("remember a[2]"));
  const auto* declaration = dynamic_cast<const ast::ArrayDeclaration*>(program[0].get());
  ASSERT_NE(declaration, nullptr);
  EXPECT_EQ(declaration->variable, "a");
  EXPECT_TRUE(declaration->size.has_value());
  EXPECT_EQ(declaration->initializers.size(), 0u);
}

TEST(MiniLangArrayRuntime, ZeroFillsArrayWithoutInitializerAndEvaluatesSizeOnce) {
  EXPECT_EQ(run("remember size = 3\n"
                "remember a[size++]\n"
                "print a\n"
                "print size\n"
                "a[2] = 7\n"
                "print a[2]\n"
                "remember empty[0]\n"
                "print empty"), "{0.0, 0.0, 0.0}\n4.0\n7.0\n{}\n");
}

TEST(MiniLangArrayParser, RejectsMissingSizeAndIncompleteInitializers) {
  for (const auto* source : {"remember a[]", "remember a[2] =", "remember a[2] 7",
                             "const a[2]", "remember a[2"}) {
    SCOPED_TRACE(source);
    EXPECT_THROW(Parser::parse(Lexer::tokenize(source)), std::invalid_argument);
  }
}

TEST(MiniLangArrayRuntime, ValidatesSizeWithoutInitializer) {
  for (const auto* source : {"remember a[-1]", "remember a[1.5]", "remember a[1 < 2]",
                             "remember a[\"two\"]", "const a = 1\nremember a[2]"}) {
    SCOPED_TRACE(source);
    EXPECT_THROW(run(source), std::invalid_argument);
  }
}

TEST(MiniLangArrayRuntime, AllowsDeclarationWithoutInitializerInsideBlock) {
  EXPECT_EQ(run("function f():\n"
                "remember a[2]\n"
                "return a[1]\n"
                "end\n"
                "print f()"), "0.0\n");
}

TEST(MiniLangArrayRuntime, ReadsAndUpdatesRaggedRows) {
  EXPECT_EQ(run("remember grid[] = {{1, 2}, {3, 4, 5}, {}}\n"
                "print grid[1][0]\n"
                "grid[0][1] = 9\n"
                "print grid[0]\n"
                "print grid"), "3.0\n{1.0, 9.0}\n{{1.0, 9.0}, {3.0, 4.0, 5.0}, {}}\n");
}

TEST(MiniLangArrayRuntime, EvaluatesNestedInitializersAndIndicesOnceInOrder) {
  EXPECT_EQ(run("var i = 0\n"
                "var a[3] = {{i++, i++}, {i++}}\n"
                "print a\n"
                "i = 0\n"
                "a[i++][i++] = i\n"
                "i = 0\n"
                "print a[i++][i++]\n"
                "print i"), "{{0.0, 1.0}, {2.0}, 0.0}\n2.0\n2.0\n");
}

TEST(MiniLangArrayRuntime, UsesAllIndicesInLocalProducts) {
  EXPECT_EQ(run("function product(i):\n"
                "remember cube[] = {{{7}}}\n"
                "var result = 0\n"
                "result += cube[i][i][i] * cube[i][i][i]\n"
                "return result\nend\nprint product(0)"), "49.0\n");
}

TEST(MiniLangArrayValue, CopiesRowsIndependently) {
  fluora::ArrayValue row;
  row.elements.push_back(std::string("abc"));
  fluora::ArrayValue grid;
  grid.elements.push_back(row);
  grid.elements.push_back(row);
  fluora::Value copy = grid;
  std::get<fluora::ArrayValue>(grid.elements[0]).elements[0] = 9.0;
  EXPECT_EQ(fluora::ExpressionEvaluator::formatValue(grid), "{{9.0}, {\"abc\"}}");
  EXPECT_EQ(fluora::ExpressionEvaluator::formatValue(copy), "{{\"abc\"}, {\"abc\"}}");
}

TEST(MiniLangArrayRuntime, ChecksEachLevelAndRejectsWholeRowWrites) {
  const std::string source = "remember a[] = {{1}, {}}\n";
  for (const auto* statement : {"print a[2][0]", "print a[1][0]", "a[0][-1] = 2", "print a[0][0.5]",
                                "a[0] = 2", "a[0][0] = a[1]", "function f(): a[0] end\nprint f()"}) {
    SCOPED_TRACE(statement);
    EXPECT_THROW(run(source + statement), std::invalid_argument);
  }
  try {
    run(source + "print a[0][0][0]");
    FAIL();
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("ожидался массив"), std::string::npos);
  }
}

TEST(MiniLangArrayRuntime, RechecksPathAfterNestedIndexAndRightHandSide) {
  EXPECT_EQ(run("remember a[] = {{1}}\n"
                "function change(x):\nglobal a\nremember a[] = {{x}}\nreturn 0\nend\n"
                "print a[0][change(3)]\n"
                "a[0][0] = change(5)\nprint a"), "3.0\n{{0.0}}\n");
}
