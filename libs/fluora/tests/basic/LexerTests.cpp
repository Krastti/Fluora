#include <gtest/gtest.h>

#include "fluora/lexer/lexer.h"

#include <cstddef>
#include <stdexcept>
#include <string>

TEST(LexerTests, TokenizesAssignmentAndPrint) {
  Lexer lexer;
  const auto tokens = lexer.tokenize("remember age = 19\nprint age");
  ASSERT_EQ(tokens.size(), 8u);
  EXPECT_EQ(tokens[0].type, TokenType::Remember);
  EXPECT_EQ(tokens[1].type, TokenType::Identifier);
  EXPECT_EQ(tokens[1].lexeme, "age");
  EXPECT_EQ(tokens[2].type, TokenType::Equals);
  EXPECT_EQ(tokens[3].type, TokenType::Number);
  EXPECT_EQ(tokens[3].lexeme, "19");
  EXPECT_EQ(tokens[4].type, TokenType::Newline);
  EXPECT_EQ(tokens[5].type, TokenType::Print);
  EXPECT_EQ(tokens[6].type, TokenType::Identifier);
  EXPECT_EQ(tokens[7].type, TokenType::EndOfFile);
}

TEST(LexerTests, TokenizesRepeatWhileWhenOtherwiseEnd) {
  Lexer lexer;

  const auto tokens = lexer.tokenize("repeat while when otherwise end end");
  ASSERT_EQ(tokens.size(), 7u);
  EXPECT_EQ(tokens[0].type, TokenType::Repeat);
  EXPECT_EQ(tokens[1].type, TokenType::While);
  EXPECT_EQ(tokens[2].type, TokenType::When);
  EXPECT_EQ(tokens[3].type, TokenType::Otherwise);
  EXPECT_EQ(tokens[4].type, TokenType::End);
  EXPECT_EQ(tokens[5].type, TokenType::End);
  EXPECT_EQ(tokens[6].type, TokenType::EndOfFile);

}

TEST(LexerTests, RecognizesDoAsAnExactKeyword) {
  const auto tokens = Lexer::tokenize("do done");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Do);
  EXPECT_EQ(tokens[1].type, TokenType::Identifier);
}

TEST(LexerTests, RecognizesReturnAsAnExactKeyword) {
  const auto tokens = Lexer::tokenize("return returnValue \"return\"");
  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Return);
  EXPECT_EQ(tokens[0].lexeme, "return");
  EXPECT_EQ(tokens[1].type, TokenType::Identifier);
  EXPECT_EQ(tokens[2].type, TokenType::String);
  EXPECT_EQ(tokens[3].type, TokenType::EndOfFile);
}

TEST(LexerTests, HandlesWhitespaceAndBothNewlineFormats) {
  Lexer lexer;
  const auto tokens = lexer.tokenize(" \t\r\n\n");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Newline);
  EXPECT_EQ(tokens[0].lexeme, "\r\n");
  EXPECT_EQ(tokens[1].type, TokenType::Newline);
  EXPECT_EQ(tokens[1].lexeme, "\n");
  EXPECT_EQ(tokens[2].type, TokenType::EndOfFile);
}

TEST(LexerTests, EmptyInputAndRepeatedCallsHaveIndependentResults) {
  Lexer lexer;
  const auto first = lexer.tokenize("print 1");
  const auto empty = lexer.tokenize("");
  ASSERT_EQ(first.size(), 3u);
  ASSERT_EQ(empty.size(), 1u);
  EXPECT_EQ(empty[0].type, TokenType::EndOfFile);
  EXPECT_TRUE(empty[0].lexeme.empty());
}

TEST(LexerTests, TokenizesStringWithSpacesAndOperatorsAsOneToken) {
  const auto tokens = Lexer::tokenize("print \"remember x = 1 + (2) != 3 -> - 0.25 ++ +=\"");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].type, TokenType::String);
  EXPECT_EQ(tokens[1].lexeme, "\"remember x = 1 + (2) != 3 -> - 0.25 ++ +=\"");
  EXPECT_EQ(tokens[2].type, TokenType::EndOfFile);
}

TEST(LexerTests, PreservesTabsAndBackslashesInsideStrings) {
  const auto tokens = Lexer::tokenize("\"a\tb\\c\"");
  ASSERT_EQ(tokens.size(), 2u);
  EXPECT_EQ(tokens[0].type, TokenType::String);
  EXPECT_EQ(tokens[0].lexeme, "\"a\tb\\c\"");
}

TEST(LexerTests, RecognizesUsingAndPreservesQuotedPath) {
  const auto tokens = Lexer::tokenize("using \"lib/my math.flu\"\r\nusingValue Using");
  ASSERT_EQ(tokens.size(), 6u);
  EXPECT_EQ(tokens[0].type, TokenType::Using);
  EXPECT_EQ(tokens[0].lexeme, "using");
  EXPECT_EQ(tokens[1].type, TokenType::String);
  EXPECT_EQ(tokens[1].lexeme, "\"lib/my math.flu\"");
  EXPECT_EQ(tokens[2].type, TokenType::Newline);
  EXPECT_EQ(tokens[3].type, TokenType::Identifier);
  EXPECT_EQ(tokens[4].type, TokenType::Identifier);
  EXPECT_EQ(tokens[5].type, TokenType::EndOfFile);
}

TEST(LexerTests, SkipsStandaloneLineComment) {
  const auto tokens = Lexer::tokenize("// Эта строка ничего не делает\nprint 1");
  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Newline);
  EXPECT_EQ(tokens[0].lexeme, "\n");
  EXPECT_EQ(tokens[1].type, TokenType::Print);
  EXPECT_EQ(tokens[2].type, TokenType::Number);
  EXPECT_EQ(tokens[2].lexeme, "1");
  EXPECT_EQ(tokens[3].type, TokenType::EndOfFile);
}

TEST(LexerTests, SkipsLineCommentAfterInstruction) {
  const auto tokens = Lexer::tokenize("print 8 / 2 // Выведет 4.0\nprint 1");
  ASSERT_EQ(tokens.size(), 8u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].type, TokenType::Number);
  EXPECT_EQ(tokens[1].lexeme, "8");
  EXPECT_EQ(tokens[2].type, TokenType::Slash);
  EXPECT_EQ(tokens[3].type, TokenType::Number);
  EXPECT_EQ(tokens[3].lexeme, "2");
  EXPECT_EQ(tokens[4].type, TokenType::Newline);
  EXPECT_EQ(tokens[5].type, TokenType::Print);
  EXPECT_EQ(tokens[6].type, TokenType::Number);
  EXPECT_EQ(tokens[6].lexeme, "1");
  EXPECT_EQ(tokens[7].type, TokenType::EndOfFile);
}

TEST(LexerTests, KeepsSlashesInsideStringAndHandlesDivision) {
  const auto tokens = Lexer::tokenize("print \"https://example.com\" // Слеши внутри кавычек останутся");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].type, TokenType::String);
  EXPECT_EQ(tokens[1].lexeme, "\"https://example.com\"");
  EXPECT_EQ(tokens[2].type, TokenType::EndOfFile);
}

TEST(LexerTests, KeepsSingleSlashAsDivisionOperator) {
  const auto tokens = Lexer::tokenize("8 / 2");
  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Number);
  EXPECT_EQ(tokens[0].lexeme, "8");
  EXPECT_EQ(tokens[1].type, TokenType::Slash);
  EXPECT_EQ(tokens[2].type, TokenType::Number);
  EXPECT_EQ(tokens[2].lexeme, "2");
  EXPECT_EQ(tokens[3].type, TokenType::EndOfFile);
}

TEST(LexerTests, SkipsLineCommentWithoutTrailingNewline) {
  const auto tokens = Lexer::tokenize("print 4// текст");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].type, TokenType::Number);
  EXPECT_EQ(tokens[1].lexeme, "4");
  EXPECT_EQ(tokens[2].type, TokenType::EndOfFile);
}

TEST(LexerTests, LineCommentStopsBeforeCarriageReturn) {
  const auto tokens = Lexer::tokenize("// комментарий\r\nprint 1");
  ASSERT_EQ(tokens.size(), 4u);
  EXPECT_EQ(tokens[0].type, TokenType::Newline);
  EXPECT_EQ(tokens[0].lexeme, "\r\n");
  EXPECT_EQ(tokens[1].type, TokenType::Print);
  EXPECT_EQ(tokens[2].type, TokenType::Number);
  EXPECT_EQ(tokens[2].lexeme, "1");
  EXPECT_EQ(tokens[3].type, TokenType::EndOfFile);
}

TEST(LexerTests, SkipsInlineBlockCommentsAndKeepsDivision) {
  const auto tokens = Lexer::tokenize("print 8//* текст *///2//**//");
  ASSERT_EQ(tokens.size(), 5u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].type, TokenType::Number);
  EXPECT_EQ(tokens[1].lexeme, "8");
  EXPECT_EQ(tokens[2].type, TokenType::Slash);
  EXPECT_EQ(tokens[3].type, TokenType::Number);
  EXPECT_EQ(tokens[3].lexeme, "2");
  EXPECT_EQ(tokens[4].type, TokenType::EndOfFile);
}

TEST(LexerTests, PreservesBlockCommentNewlinesAndStopsAtFirstClosingDelimiter) {
  const auto tokens = Lexer::tokenize("print 1//*\n// не строковый комментарий\r\n//* без вложенности *//print 2");
  ASSERT_EQ(tokens.size(), 7u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].lexeme, "1");
  EXPECT_EQ(tokens[2].type, TokenType::Newline);
  EXPECT_EQ(tokens[2].lexeme, "\n");
  EXPECT_EQ(tokens[3].type, TokenType::Newline);
  EXPECT_EQ(tokens[3].lexeme, "\r\n");
  EXPECT_EQ(tokens[4].type, TokenType::Print);
  EXPECT_EQ(tokens[5].lexeme, "2");
  EXPECT_EQ(tokens[6].type, TokenType::EndOfFile);
}

TEST(LexerTests, KeepsBlockCommentDelimitersInsideStringsAndLineComments) {
  const auto tokens = Lexer::tokenize("print \"//* не комментарий *//\" // текст //* без закрытия");
  ASSERT_EQ(tokens.size(), 3u);
  EXPECT_EQ(tokens[0].type, TokenType::Print);
  EXPECT_EQ(tokens[1].type, TokenType::String);
  EXPECT_EQ(tokens[1].lexeme, "\"//* не комментарий *//\"");
  EXPECT_EQ(tokens[2].type, TokenType::EndOfFile);
}

TEST(LexerTests, ReportsMissingBlockCommentClosingDelimiter) {
  try {
    Lexer::tokenize("//*\r\nнезакрытый комментарий */");
    FAIL() << "Ожидалась ошибка незакрытого комментария";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("*//"), std::string::npos);
  }
}

TEST(LexerTests, RecognizesVarAsAnExactKeyword) {
  const auto tokens = Lexer::tokenize("var variable var1");
  ASSERT_GE(tokens.size(), 3);
  EXPECT_EQ(tokens[0].type, TokenType::Var);
  EXPECT_EQ(tokens[1].type, TokenType::Identifier);
  EXPECT_EQ(tokens[2].type, TokenType::Identifier);
}
