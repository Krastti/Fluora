#include <gtest/gtest.h>

#include "lexer/lexer.h"
#include "parser/parser.h"
#include "parser/modules/StatementParser.h"
#include "parser/modules/ParseContext.h"
#include "ast/visitors.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace {
auto parse(const std::string& source) {
  return Parser::parse(Lexer::tokenize(source));
}
}

TEST(ParserTests, ParsesEmptyProgramAndBlankLines) {
  EXPECT_EQ(parse("").size(), 0u);
  EXPECT_EQ(parse("\n\r\n\n").size(), 0u);
}

TEST(ParserTests, ParsesRememberAndPrintInOrder) {
  const auto program = parse("remember x = 42\r\n\nprint x");
  ASSERT_EQ(program.size(), 2u);
  const auto* remember = dynamic_cast<const ast::Remember*>(program[0].get());
  ASSERT_NE(remember, nullptr);
  EXPECT_EQ(remember->variable, "x");
  const auto* number = dynamic_cast<const ast::NumberLiteral*>(remember->right.getRoot());
  ASSERT_NE(number, nullptr);
  EXPECT_EQ(number->lexeme, "42");
  const auto* print = dynamic_cast<const ast::Print*>(program[1].get());
  ASSERT_NE(print, nullptr);
  const auto* name = dynamic_cast<const ast::Identifier*>(print->forOutput.getRoot());
  ASSERT_NE(name, nullptr);
  EXPECT_EQ(name->name, "x");
}

TEST(ParserTests, RequiresClosingParenthesisForCall) {
  EXPECT_THROW(parse("print f("), std::invalid_argument);
  EXPECT_THROW(parse("print f(1"), std::invalid_argument);
}

TEST(ParserTests, AcceptsFunctionEndImmediatelyBeforeEof) {
  EXPECT_EQ(parse("function f() -> 1 end").size(), 1u);
}

TEST(ParserTests, RejectsRepeatedFunctionParameterNames) {
  EXPECT_THROW(parse("function f(a, b, a) -> a end"), std::invalid_argument);
}

TEST(ParserTests, PreservesQuotedStringLexemes) {
  const auto program = parse("remember text = \"hello world\"\nprint (\"\")");
  ASSERT_EQ(program.size(), 2u);
  const auto* remember = dynamic_cast<const ast::Remember*>(program[0].get());
  ASSERT_NE(remember, nullptr);
  const auto* text = dynamic_cast<const ast::StringLiteral*>(remember->right.getRoot());
  ASSERT_NE(text, nullptr);
  EXPECT_EQ(text->lexeme, "\"hello world\"");
  const auto* print = dynamic_cast<const ast::Print*>(program[1].get());
  ASSERT_NE(print, nullptr);
  const auto* empty = dynamic_cast<const ast::StringLiteral*>(print->forOutput.getRoot());
  ASSERT_NE(empty, nullptr);
  EXPECT_EQ(empty->lexeme, "\"\"");
}

TEST(ParserTests, CanBeReusedAfterParseError) {
  Parser parser;
  EXPECT_THROW(parser.parse(Lexer::tokenize("print 1\nprint (")), std::invalid_argument);
  const auto program = Parser::parse(Lexer::tokenize("print 2"));
  EXPECT_EQ(program.size(), 1u);
}

TEST(ParserTests, DirectsLegacyParserToLoaderForImports) {
  try {
    parse("using \"lib/math.mini\"\nprint square(5)");
    FAIL() << "Ожидалась ошибка с указанием загрузчика";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("загрузчик"), std::string::npos);
  }
}

TEST(ParserTests, RequiresNumberAfterMinusInOperandPosition) {
  for (const auto* source : {"print -", "print -(2 + 3)", "print -x", "print -f(1)",
                             "print - -5", "print -+1", "print -1++", "print ++-x",
                             "print -\n1", "print -f(1, -)", "print -\"hello\""}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(BasicExpressionParser, ParseOperand) {
  const auto tokens = Lexer::tokenize("2");
  ParseContext context(tokens);
  const ExpressionParser expressions(context);
  const auto tree = expressions.parseOperand();
  EXPECT_EQ(tree.size(), 1u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParsePrimary) {
  const auto tokens = Lexer::tokenize("2");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parsePrimary();
  EXPECT_EQ(tree.size(), 1u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParsePostfix) {
  const auto tokens = Lexer::tokenize("x");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parsePostfix();
  EXPECT_EQ(tree.size(), 1u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParseUnary) {
  const auto tokens = Lexer::tokenize("-2");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parseUnary();
  EXPECT_EQ(tree.size(), 1u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParseMultiplication) {
  const auto tokens = Lexer::tokenize("2 * 3");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parseMultiplication();
  EXPECT_EQ(tree.size(), 3u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParseAddition) {
  const auto tokens = Lexer::tokenize("2 + 3");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parseAddition();
  EXPECT_EQ(tree.size(), 3u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParseComparison) {
  const auto tokens = Lexer::tokenize("2 < 3");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parseComparison();
  EXPECT_EQ(tree.size(), 3u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParseEquality) {
  const auto tokens = Lexer::tokenize("2 == 3");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parseEquality();
  EXPECT_EQ(tree.size(), 3u);
  EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
}

TEST(BasicExpressionParser, ParsesBinaryChain) {
  const auto tokens = Lexer::tokenize("2 + 3");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const auto tree = expressions.parseBinaryChain(&ExpressionParser::parsePrimary, {TokenType::Plus});
  EXPECT_EQ(tree.size(), 3u);
}

TEST(BasicStatementParser, ParsesStatement) {
  const auto tokens = Lexer::tokenize("print 2");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser statements(context, expressions);
  const auto statement = statements.parseStatement(false, false);
  EXPECT_NE(statement.get(), nullptr);
  EXPECT_NO_THROW(statements.requireStatementEnd());
}

TEST(BasicStatementParser, ParsesFunction) {
  const auto tokens = Lexer::tokenize("function f() -> 2 end");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser statements(context, expressions);
  const auto statement = statements.parseFunction();
  EXPECT_NE(statement.get(), nullptr);
  EXPECT_NO_THROW(statements.requireStatementEnd());
}

TEST(BasicStatementParser, ParsesStruct) {
  const auto tokens = Lexer::tokenize("struct P\nx\nend");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  const StatementParser statements(context, expressions);
  const auto statement = statements.parseStruct();
  EXPECT_NE(statement.get(), nullptr);
  EXPECT_NO_THROW(statements.requireStatementEnd());
}

TEST(BasicStatementParser, ParsesBodyUntilEnd) {
  const auto tokens = Lexer::tokenize("print 2\nend");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser statements(context, expressions);
  const auto body = statements.parseBody({TokenType::End}, "when", false, false);
  EXPECT_EQ(body.size(), 1u);
}

TEST(ParserTests, ParsesConstantsInLibraries) {
  const auto tokens = Lexer::tokenize("const limit = 10");
  EXPECT_EQ(tokens[0].type, TokenType::Const);
  const auto file = Parser::parseFile(tokens, Parser::SourceKind::Library);
  ASSERT_EQ(file.statements.size(), 1u);
  const auto* declaration = dynamic_cast<const ast::Remember*>(file.statements[0].get());
  ASSERT_NE(declaration, nullptr);
  EXPECT_TRUE(declaration->isConstant);
  EXPECT_EQ(declaration->variable, "limit");
  for (const auto* source : {"const x", "const = 1", "const x.y = 1", "const x += 1"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}
