#include <gtest/gtest.h>

#include "fluora/ast/statements.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/runtime/interpreter.h"
#include "fluora/runtime/modules/expressionEvaluator.h"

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

TEST(MiniLangArrayValue, CopiesIndependentlyAndEscapesStrings) {
  minilang::ArrayValue a;
  a.elements.push_back(std::string("\n\r\t\"\\\0\177", 7) + "Привет\\n");
  minilang::Value value = a;
  a.elements[0] = 1.0;
  EXPECT_EQ(minilang::ExpressionEvaluator::formatValue(value), "{\"\\n\\r\\t\\\"\\\\\\u0000\\u007FПривет\\\\n\"}");
  minilang::Value moved = std::move(value);
  EXPECT_TRUE(std::holds_alternative<minilang::ArrayValue>(moved));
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
                "function f() ->\n"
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
    void leaveCall(const minilang::Value* value) override {
      if (!value) return;
      if (std::holds_alternative<minilang::ArrayValue>(*value)) ++arrays;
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
  EXPECT_EQ(run("function f() ->\n"
                "remember a[2]\n"
                "return a[1]\n"
                "end\n"
                "print f()"), "0.0\n");
}
