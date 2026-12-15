#include <gtest/gtest.h>

#include "fluora/lexer/lexer.h"

#include <cstddef>
#include <stdexcept>
#include <string>





TEST(LexerTests, RecognizesEveryOperatorAndParenthesis) {
  Lexer lexer;
  const auto tokens = lexer.tokenize("+ - * / % = == != < <= > >= ( )");
  const TokenType types[] = {
    TokenType::Plus, TokenType::Minus, TokenType::Star, TokenType::Slash, TokenType::Percent,
    TokenType::Equals, TokenType::EqualEqual, TokenType::BangEqual,
    TokenType::Less, TokenType::LessEqual, TokenType::Greater,
    TokenType::GreaterEqual, TokenType::LeftParen, TokenType::RightParen
  };
  const std::string lexemes[] = {"+", "-", "*", "/", "%", "=", "==", "!=", "<", "<=", ">", ">=", "(", ")"};
  ASSERT_EQ(tokens.size(), 15u);
  for (std::size_t i = 0; i < 14; ++i) {
    EXPECT_EQ(tokens[i].type, types[i]);
    EXPECT_EQ(tokens[i].lexeme, lexemes[i]);
  }
  EXPECT_EQ(tokens[14].type, TokenType::EndOfFile);
}

TEST(LexerTests, RecognizesArrowOnlyWithAdjacentSymbols) {
  const auto tokens = Lexer::tokenize("a->b: - > >= -");
  const Token expected[] = {
    {TokenType::Identifier, "a"},
    {TokenType::Arrow, "->"},
    {TokenType::Identifier, "b"},
    {TokenType::Colon, ":"},
    {TokenType::Minus, "-"},
    {TokenType::Greater, ">"},
    {TokenType::GreaterEqual, ">="},
    {TokenType::Minus, "-"},
    {TokenType::EndOfFile, ""}
  };
  ASSERT_EQ(tokens.size(), sizeof(expected) / sizeof(expected[0]));
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    EXPECT_EQ(tokens[i].type, expected[i].type);
    EXPECT_EQ(tokens[i].lexeme, expected[i].lexeme);
  }
}



TEST(LexerTests, KeepsTokenBoundariesWithoutWhitespace) {
  const auto tokens = Lexer::tokenize("print2<=12_x==7>3");
  const Token expected[] = {
    {TokenType::Identifier, "print2"},
    {TokenType::LessEqual, "<="},
    {TokenType::Number, "12"},
    {TokenType::Identifier, "_x"},
    {TokenType::EqualEqual, "=="},
    {TokenType::Number, "7"},
    {TokenType::Greater, ">"},
    {TokenType::Number, "3"},
    {TokenType::EndOfFile, ""}
  };
  ASSERT_EQ(tokens.size(), sizeof(expected) / sizeof(expected[0]));
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    EXPECT_EQ(tokens[i].type, expected[i].type);
    EXPECT_EQ(tokens[i].lexeme, expected[i].lexeme);
  }
}



TEST(LexerTests, KeepsKeywordPrefixesAndCaseSensitiveNamesAsIdentifiers) {
  Lexer lexer;
  const auto tokens = lexer.tokenize("remembered print2 Remember _x9 123");
  ASSERT_EQ(tokens.size(), 6u);
  for (std::size_t i = 0; i < 4; ++i) EXPECT_EQ(tokens[i].type, TokenType::Identifier);
  EXPECT_EQ(tokens[3].lexeme, "_x9");
  EXPECT_EQ(tokens[4].type, TokenType::Number);
  EXPECT_EQ(tokens[4].lexeme, "123");
}



TEST(LexerTests, RejectsUnsupportedCharactersAndIncompleteOperators) {
  Lexer lexer;
  for (const std::string source : {"!", "\r", "@"}) {
    EXPECT_THROW(lexer.tokenize(source), std::invalid_argument) << source;
  }
}

TEST(LexerTests, TokenizesFreshInputAfterAnIncompleteNumber) {
  EXPECT_THROW(Lexer::tokenize("1."), std::invalid_argument);
  const auto tokens = Lexer::tokenize("2\r\n");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Number);
  EXPECT_EQ(tokens[0].lexeme, "2");
  EXPECT_EQ(tokens[1].type, TokenType::Newline);
  EXPECT_EQ(tokens[2].type, TokenType::EndOfFile);
}

TEST(LexerTests, TokenizesDecimalsAndUpdateOperators) {
  const auto tokens = Lexer::tokenize("0.25++ -- += -= -> + -");
  const Token expected[] = {
    {TokenType::Number, "0.25"}, {TokenType::Increment, "++"},
    {TokenType::Decrement, "--"}, {TokenType::PlusEquals, "+="},
    {TokenType::MinusEquals, "-="}, {TokenType::Arrow, "->"},
    {TokenType::Plus, "+"}, {TokenType::Minus, "-"}, {TokenType::EndOfFile, ""}
  };
  ASSERT_EQ(tokens.size(), sizeof(expected) / sizeof(expected[0]));
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    EXPECT_EQ(tokens[i].type, expected[i].type);
    EXPECT_EQ(tokens[i].lexeme, expected[i].lexeme);
  }
}

TEST(LexerTests, RejectsDecimalPointsWithoutDigitsOnBothSides) {
  for (const char* source : {".5", "1.", "1..5", "1.2.3", "1. 5"}) {
    EXPECT_THROW(Lexer::tokenize(source), std::invalid_argument) << source;
  }
}



TEST(LexerTests, HandlesEmptyAdjacentStringsAndFollowingTokens) {
  const auto tokens = Lexer::tokenize("\"\"\"hello\"+1\r\nprint 2");
  ASSERT_EQ(tokens.size(), 8u);
  EXPECT_EQ(tokens[0].type, TokenType::String);
  EXPECT_EQ(tokens[0].lexeme, "\"\"");
  EXPECT_EQ(tokens[1].type, TokenType::String);
  EXPECT_EQ(tokens[1].lexeme, "\"hello\"");
  EXPECT_EQ(tokens[2].type, TokenType::Plus);
  EXPECT_EQ(tokens[3].type, TokenType::Number);
  EXPECT_EQ(tokens[4].type, TokenType::Newline);
  EXPECT_EQ(tokens[5].type, TokenType::Print);
  EXPECT_EQ(tokens[6].lexeme, "2");
  EXPECT_EQ(tokens[7].type, TokenType::EndOfFile);
}



TEST(LexerTests, RejectsUnterminatedAndMultilineStrings) {
  for (const std::string source : {"\"", "print \"text", "\"a\nb\"", "\"a\r\nb\"", "\"a\rb\""}) {
    EXPECT_THROW(Lexer::tokenize(source), std::invalid_argument) << source;
  }
}



TEST(LexerTests, KeepsMinusSeparateFromNumbersAndRecognizesDecrement) {
  const auto tokens = Lexer::tokenize("-5 -0.5 1-2 --x - -x");
  const TokenType expected[] = {
    TokenType::Minus, TokenType::Number, TokenType::Minus, TokenType::Number,
    TokenType::Number, TokenType::Minus, TokenType::Number,
    TokenType::Decrement, TokenType::Identifier,
    TokenType::Minus, TokenType::Minus, TokenType::Identifier, TokenType::EndOfFile
  };
  ASSERT_EQ(tokens.size(), 13u);
  for (std::size_t i = 0; i < 13; ++i) EXPECT_EQ(tokens[i].type, expected[i]);
  EXPECT_EQ(tokens[1].lexeme, "5");
  EXPECT_EQ(tokens[3].lexeme, "0.5");
}

TEST(LexerTests, TokenizesIoCallsWithExactTypesAndLexemes) {
  const auto tokens = Lexer::tokenize(
      "readLine() readNumber() readText(\"input.txt\") writeText(\"output.txt\",\"text\")");
  const Token expected[] = {
    {TokenType::Identifier, "readLine"},
    {TokenType::LeftParen, "("}, {TokenType::RightParen, ")"},
    {TokenType::Identifier, "readNumber"},
    {TokenType::LeftParen, "("}, {TokenType::RightParen, ")"},
    {TokenType::Identifier, "readText"}, {TokenType::LeftParen, "("},
    {TokenType::String, "\"input.txt\""}, {TokenType::RightParen, ")"},
    {TokenType::Identifier, "writeText"}, {TokenType::LeftParen, "("},
    {TokenType::String, "\"output.txt\""}, {TokenType::Comma, ","},
    {TokenType::String, "\"text\""}, {TokenType::RightParen, ")"},
    {TokenType::EndOfFile, ""}
  };
  ASSERT_EQ(tokens.size(), sizeof(expected) / sizeof(expected[0]));
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    SCOPED_TRACE(i);
    EXPECT_EQ(tokens[i].type, expected[i].type);
    EXPECT_EQ(tokens[i].lexeme, expected[i].lexeme);
  }
}

TEST(LexerTests, IgnoresSpacesAndTabsBetweenIoCallTokens) {
  const char* compact[] = {
    "readLine()", "readNumber()", "readText(\"input.txt\")",
    "writeText(\"output.txt\",\"text\")"
  };
  const char* spaced[] = {
    " \treadLine \t( \t) \t", " \treadNumber \t( \t) \t",
    " \treadText \t( \t\"input.txt\" \t) \t",
    " \twriteText \t( \t\"output.txt\" \t, \t\"text\" \t) \t"
  };
  for (std::size_t call = 0; call < sizeof(compact) / sizeof(compact[0]); ++call) {
    SCOPED_TRACE(compact[call]);
    const auto expected = Lexer::tokenize(compact[call]);
    const auto tokens = Lexer::tokenize(spaced[call]);
    ASSERT_EQ(tokens.size(), expected.size());
    for (std::size_t i = 0; i < tokens.size(); ++i) {
      SCOPED_TRACE(i);
      EXPECT_EQ(tokens[i].type, expected[i].type);
      EXPECT_EQ(tokens[i].lexeme, expected[i].lexeme);
    }
  }
}

TEST(LexerTests, TokenizesStructAndFieldAccessWithoutChangingDecimals) {
  const auto tokens = Lexer::tokenize("struct structure p.x 1.25 .");
  const TokenType expected[] = {TokenType::Struct, TokenType::Identifier,
    TokenType::Identifier, TokenType::Dot, TokenType::Identifier,
    TokenType::Number, TokenType::Dot, TokenType::EndOfFile};
  ASSERT_EQ(tokens.size(), 8u);
  for (std::size_t i = 0; i < tokens.size(); ++i) EXPECT_EQ(tokens[i].type, expected[i]);
  EXPECT_EQ(tokens[1].lexeme, "structure");
  EXPECT_EQ(tokens[5].lexeme, "1.25");
}

TEST(LexerTests, RecognizesGlobalKeywordWithoutMatchingIdentifierPrefix) {
  const auto tokens = Lexer::tokenize("global counter globalCounter");
  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Global);
  EXPECT_EQ(tokens[0].lexeme, "global");
  EXPECT_EQ(tokens[1].type, TokenType::Identifier);
  EXPECT_EQ(tokens[2].type, TokenType::Identifier);
}

TEST(LexerTests, RecognizesNativeKeywordAndPreservesIdentifierBoundaries) {
  const auto tokens = Lexer::tokenize("using native \"math.so\"\nnativeSquare native1 _native Native");
  const Token expected[] = {
    {TokenType::Using, "using"},
    {TokenType::Native, "native"},
    {TokenType::String, "\"math.so\""},
    {TokenType::Newline, "\n"},
    {TokenType::Identifier, "nativeSquare"},
    {TokenType::Identifier, "native1"},
    {TokenType::Identifier, "_native"},
    {TokenType::Identifier, "Native"},
    {TokenType::EndOfFile, ""}
  };
  ASSERT_EQ(tokens.size(), sizeof(expected) / sizeof(expected[0]));
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    EXPECT_EQ(tokens[i].type, expected[i].type);
    EXPECT_EQ(tokens[i].lexeme, expected[i].lexeme);
  }
}

TEST(LexerTests, KeepsKeywordPrefixesAndTracksPositionsAfterComments) {
  const auto tokens = Lexer::tokenize("//*\r\n*// tryAgain exceptCount throwLater\r\n  throw \"x\"");
  ASSERT_EQ(tokens.size(), 8u);
  for (std::size_t i = 1; i <= 3; ++i) EXPECT_EQ(tokens[i].type, TokenType::Identifier);
  EXPECT_EQ(tokens[5].type, TokenType::Throw);
  EXPECT_EQ(tokens[5].position.line, 3u);
  EXPECT_EQ(tokens[5].position.column, 3u);
}
