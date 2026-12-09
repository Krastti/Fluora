#include "BenchmarkSupport.h"

namespace minilang::bench {
namespace {
struct TokenCase { const char* name; const char* source; TokenType type; };
class LexerBenchmarks : public testing::TestWithParam<TokenCase> {};
TEST_P(LexerBenchmarks, SingleToken) {
  const auto item = GetParam();
  Array<Token> result;
  measure([&] { result = Lexer::tokenize(item.source); }, [&] {
    ASSERT_EQ(result.size(), 2u);
    ASSERT_EQ(result[0].type, item.type);
    ASSERT_EQ(result[0].lexeme, item.source);
    ASSERT_EQ(result[1].type, TokenType::EndOfFile);
  }, "tokenizeSingleToken");
}
INSTANTIATE_TEST_SUITE_P(AllTokens, LexerBenchmarks, testing::Values(
  TokenCase{"Remember", "remember", TokenType::Remember},
  TokenCase{"Const", "const", TokenType::Const},
  TokenCase{"Global", "global", TokenType::Global},
  TokenCase{"Print", "print", TokenType::Print},
  TokenCase{"Identifier", "some_name42", TokenType::Identifier},
  TokenCase{"Number", "123.5", TokenType::Number},
  TokenCase{"String", "\"text\"", TokenType::String},
  TokenCase{"Plus", "+", TokenType::Plus},
  TokenCase{"Minus", "-", TokenType::Minus},
  TokenCase{"Star", "*", TokenType::Star},
  TokenCase{"Slash", "/", TokenType::Slash},
  TokenCase{"Percent", "%", TokenType::Percent},
  TokenCase{"Equals", "=", TokenType::Equals},
  TokenCase{"EqualEqual", "==", TokenType::EqualEqual},
  TokenCase{"BangEqual", "!=", TokenType::BangEqual},
  TokenCase{"Less", "<", TokenType::Less},
  TokenCase{"LessEqual", "<=", TokenType::LessEqual},
  TokenCase{"Greater", ">", TokenType::Greater},
  TokenCase{"GreaterEqual", ">=", TokenType::GreaterEqual},
  TokenCase{"LeftBracket", "[", TokenType::LeftBracket},
  TokenCase{"RightBracket", "]", TokenType::RightBracket},
  TokenCase{"LeftBrace", "{", TokenType::LeftBrace},
  TokenCase{"RightBrace", "}", TokenType::RightBrace},
  TokenCase{"LeftParen", "(", TokenType::LeftParen},
  TokenCase{"RightParen", ")", TokenType::RightParen},
  TokenCase{"Newline", "\n", TokenType::Newline},
  TokenCase{"When", "when", TokenType::When},
  TokenCase{"Otherwise", "otherwise", TokenType::Otherwise},
  TokenCase{"Repeat", "repeat", TokenType::Repeat},
  TokenCase{"While", "while", TokenType::While},
  TokenCase{"End", "end", TokenType::End},
  TokenCase{"For", "for", TokenType::For},
  TokenCase{"In", "in", TokenType::In},
  TokenCase{"Range", "range", TokenType::Range},
  TokenCase{"Function", "function", TokenType::Function},
  TokenCase{"Arrow", "->", TokenType::Arrow},
  TokenCase{"Comma", ",", TokenType::Comma},
  TokenCase{"Return", "return", TokenType::Return},
  TokenCase{"Increment", "++", TokenType::Increment},
  TokenCase{"Decrement", "--", TokenType::Decrement},
  TokenCase{"PlusEquals", "+=", TokenType::PlusEquals},
  TokenCase{"MinusEquals", "-=", TokenType::MinusEquals},
  TokenCase{"Using", "using", TokenType::Using},
  TokenCase{"Break", "break", TokenType::Break},
  TokenCase{"Continue", "continue", TokenType::Continue},
  TokenCase{"Struct", "struct", TokenType::Struct},
  TokenCase{"Dot", ".", TokenType::Dot}), [](const auto& info) { return info.param.name; });

TEST(LexerBatchBenchmarks, EmptyWhitespaceAndLineEndings) {
  Array<Token> tokens;
  measure([&] { tokens = Lexer::tokenize(" \t\r\n\n"); }, [&] {
    ASSERT_EQ(tokens.size(), 3u);
    for (std::size_t i = 0; i < 2; ++i) ASSERT_EQ(tokens[i].type, TokenType::Newline);
    ASSERT_EQ(tokens[2].type, TokenType::EndOfFile);
  }, "tokenizeWhitespace");
}

TEST(LexerBatchBenchmarks, LargeMixedInput) {
  std::string source;
  for (int i = 0; i < 512; ++i) source += "remember value_42 = 12.5 + 2\n";
  Array<Token> tokens;
  measure([&] { tokens = Lexer::tokenize(source); }, [&] {
    ASSERT_EQ(tokens.size(), 512u * 7 + 1);
    ASSERT_EQ(tokens[1].lexeme, "value_42");
    ASSERT_EQ(tokens[tokens.size() - 1].type, TokenType::EndOfFile);
  }, "tokenize512Statements");
}

class LexerErrorBenchmarks : public testing::TestWithParam<ErrorCase> {};
TEST_P(LexerErrorBenchmarks, RejectsInvalidInput) {
  const auto item = GetParam();
  measureError([&] { Lexer::tokenize(item.source); }, item.message, "rejectInvalidSource");
}
INSTANTIATE_TEST_SUITE_P(Errors, LexerErrorBenchmarks, testing::Values(
  ErrorCase{"UnknownSymbol", "@", ""},
  ErrorCase{"LoneBang", "!", ""},
  ErrorCase{"UnclosedString", "\"text", ""},
  ErrorCase{"NewlineInString", "\"a\nb\"", ""},
  ErrorCase{"LeadingDot", ".5", ""},
  ErrorCase{"TrailingDot", "1.", ""},
  ErrorCase{"DoubleDot", "1.2.3", ""},
  ErrorCase{"BareCarriageReturn", "\r", ""}
), errorName);
}
}
