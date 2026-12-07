#include "BenchmarkSupport.h"
#include "ProgramCases.h"
#include "parser/modules/StatementParser.h"

namespace minilang::bench {
namespace {
class ParserBenchmarks : public testing::TestWithParam<ScriptCase> {};
TEST_P(ParserBenchmarks, PreparedTokens) {
  const auto item = GetParam();
  const auto tokens = Lexer::tokenize(item.source);
  Array<UniquePtr<ast::Statement>> result;
  measure([&] { result = Parser::parse(tokens); }, [&] {
    std::istringstream input(item.input);
    std::ostringstream output;
    Interpreter::execute(result, input, output);
    ASSERT_EQ(output.str(), item.expected);
  }, "parsePreparedTokens");
}
INSTANTIATE_TEST_SUITE_P(Language, ParserBenchmarks, testing::ValuesIn(programs), caseName);

TEST(ParserFacadeBenchmarks, MainAndLibraryImports) {
  const auto tokens = Lexer::tokenize("using \"one.mini\"\nusing \"two.mini\"\nconst x = 1\nfunction f() -> x end\n");
  Parser::ParsedFile file;
  for (const auto kind : {Parser::SourceKind::Main, Parser::SourceKind::Library}) {
    measure([&] { file = Parser::parseFile(tokens, kind); }, [&] {
      ASSERT_EQ(file.imports.size(), 2u);
      ASSERT_EQ(file.imports[0], "one.mini");
      ASSERT_EQ(file.imports[1], "two.mini");
      ASSERT_EQ(file.statements.size(), 2u);
    }, kind == Parser::SourceKind::Main ? "parseMainFile" : "parseLibraryFile");
  }
}

class ParserErrorBenchmarks : public testing::TestWithParam<ErrorCase> {};
TEST_P(ParserErrorBenchmarks, RejectsInvalidGrammar) {
  const auto item = GetParam();
  const auto tokens = Lexer::tokenize(item.source);
  measureError([&] { Parser::parse(tokens); }, item.message, "rejectInvalidGrammar");
}
INSTANTIATE_TEST_SUITE_P(Errors, ParserErrorBenchmarks, testing::Values(
  ErrorCase{"MissingWhenCondition", "when\nend", "условие"},
  ErrorCase{"MissingWhileCondition", "repeat while\nend", "условие"},
  ErrorCase{"NestedImport", "when 1 < 2\nusing \"a.mini\"\nend", "using"},
  ErrorCase{"NestedStruct", "when 1 < 2\nstruct P\nx\nend\nend", "верхнем уровне"},
  ErrorCase{"OtherwiseOutside", "otherwise", "otherwise"},
  ErrorCase{"EndOutside", "end", "end"},
  ErrorCase{"UnexpectedStart", "1", "токен"},
  ErrorCase{"UnexpectedOtherwiseInFor", "for i in range(1)\notherwise\nend", "otherwise"},
  ErrorCase{"RememberName", "remember = 1", ""},
  ErrorCase{"RememberEquals", "remember x 1", ""},
  ErrorCase{"MissingOperand", "print 1 +", ""},
  ErrorCase{"MissingParenthesis", "print (1 + 2", ""},
  ErrorCase{"MissingCallEnd", "print f(1", ""},
  ErrorCase{"InvalidNegative", "print -x", ""},
  ErrorCase{"InvalidPrefix", "print ++1", ""},
  ErrorCase{"InvalidIndexBase", "print f()[0]", ""},
  ErrorCase{"MissingIndexEnd", "print a[1", ""},
  ErrorCase{"MissingField", "print p.", ""},
  ErrorCase{"MissingInitializerEnd", "remember a[] = {1", ""},
  ErrorCase{"MissingSizeEnd", "remember a[1", ""},
  ErrorCase{"UnsizedNoInitializer", "remember a[]", ""},
  ErrorCase{"ConstantArray", "const a[1]", ""},
  ErrorCase{"SimpleAssignment", "x = 1", ""},
  ErrorCase{"CallStatement", "f()", ""},
  ErrorCase{"MissingWhenEnd", "when 1 < 2\nprint 1", ""},
  ErrorCase{"MissingForIn", "for i range(1)\nend", ""},
  ErrorCase{"MissingForRange", "for i in f(1)\nend", ""},
  ErrorCase{"MissingWhile", "repeat 1 < 2\nend", ""},
  ErrorCase{"BreakOutside", "break", ""},
  ErrorCase{"ContinueOutside", "continue", ""},
  ErrorCase{"ReturnOutside", "return 1", ""},
  ErrorCase{"ReturnEmpty", "function f() ->\nreturn\nend", ""},
  ErrorCase{"GlobalOutside", "global x", ""},
  ErrorCase{"NestedFunction", "function f() ->\nfunction g() -> 1 end\nend", ""},
  ErrorCase{"DuplicateParameter", "function f(x,x) -> x end", ""},
  ErrorCase{"MissingArrow", "function f() 1 end", ""},
  ErrorCase{"DuplicateField", "struct P\nx\nx\nend", ""},
  ErrorCase{"StructArrayField", "struct P\nx[2]\nend", ""},
  ErrorCase{"TrailingTokens", "print 1 print 2", ""},
  ErrorCase{"ImportFacade", "using \"a.mini\"", "загрузчик"},
  ErrorCase{"ImportLate", "print 1\nusing \"a.mini\"", ""},
  ErrorCase{"ImportEmpty", "using \"\"", ""}
), errorName);

TEST(ParserBoundaryBenchmarks, LibraryRejectsExecutableTopLevel) {
  const auto tokens = Lexer::tokenize("print 1");
  measureError([&] { Parser::parseFile(tokens, Parser::SourceKind::Library); }, "библиотеки", "rejectLibraryStatement");
}

TEST(ParserBoundaryBenchmarks, MissingOrMisplacedEof) {
  Array<Token> tokens;
  measureError([&] { Parser::parse(tokens); }, "конца файла", "rejectMissingEof");
  tokens.push_back({TokenType::EndOfFile, ""});
  tokens.push_back({TokenType::Number, "1"});
  tokens.push_back({TokenType::EndOfFile, ""});
  measureError([&] { Parser::parse(tokens); }, "Лишние токены", "rejectMisplacedEof");
}

struct ExpressionCase {
  const char* name;
  const char* source;
  ExpressionParser::OperandParser parse;
  std::size_t nodes;
};
class ExpressionParserBenchmarks : public testing::TestWithParam<ExpressionCase> {};
TEST_P(ExpressionParserBenchmarks, DirectEntryPoint) {
  const auto item = GetParam();
  const auto tokens = Lexer::tokenize(item.source);
  ParseContext context(tokens);
  ExpressionParser parser(context);
  ast::ExpressionTree result;
  measure([&] { context.moveTo(0); result = (parser.*item.parse)(); }, [&] {
    ASSERT_EQ(result.size(), item.nodes);
    ASSERT_NE(result.getRoot(), nullptr);
    ASSERT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
  }, std::string("parse") + item.name);
}
INSTANTIATE_TEST_SUITE_P(Precedence, ExpressionParserBenchmarks, testing::Values(
  ExpressionCase{"Primary", "(1 + 2)", &ExpressionParser::parsePrimary, 3},
  ExpressionCase{"Postfix", "a[1].x.y", &ExpressionParser::parsePostfix, 4},
  ExpressionCase{"Unary", "++x", &ExpressionParser::parseUnary, 1},
  ExpressionCase{"Multiplication", "2 * 3 / 4 % 2", &ExpressionParser::parseMultiplication, 7},
  ExpressionCase{"Addition", "2 + 3 - 4", &ExpressionParser::parseAddition, 5},
  ExpressionCase{"Comparison", "1 + 2 <= 4", &ExpressionParser::parseComparison, 5},
  ExpressionCase{"Equality", "1 + 2 == 3", &ExpressionParser::parseEquality, 5}
), [](const auto& info) { return info.param.name; });

TEST(ExpressionChainBenchmarks, OperandAndCustomChain) {
  const auto tokens = Lexer::tokenize("1 + 2 + 3");
  ParseContext context(tokens);
  ExpressionParser parser(context);
  ast::ExpressionTree result;
  measure([&] {
    context.moveTo(0);
    result = parser.parseBinaryChain(&ExpressionParser::parsePrimary, {TokenType::Plus});
  }, [&] { ASSERT_EQ(result.size(), 5u); ASSERT_EQ(context.position(), 5u); }, "parseAdditionChain");
}

TEST(StatementParserBenchmarks, BodyAndTerminator) {
  const auto tokens = Lexer::tokenize("\nprint 1\nremember x = 2\nend");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser parser(context, expressions);
  Array<UniquePtr<ast::Statement>> result;
  measure([&] {
    context.moveTo(0);
    result = parser.parseBody({TokenType::End}, "benchmark", false, false);
  }, [&] { ASSERT_EQ(result.size(), 2u); ASSERT_EQ(context.at(context.position()).type, TokenType::End); }, "parseBodyUntilEnd");
}

TEST(ParseContextBenchmarks, NavigationAndTokenValidation) {
  const auto tokens = Lexer::tokenize("remember x = 1");
  ParseContext context(tokens);
  std::size_t total = 0;
  measure([&] {
    context.moveTo(1);
    total = context.tokens().size() + context.position();
    total += context.requireToken(1, TokenType::Identifier, "name").lexeme.size();
    total += context.at(3).lexeme.size();
  }, [&] { ASSERT_EQ(total, 8u); }, "navigateAndValidateTokens");
}

TEST(ParseContextBenchmarks, BoundsAndWrongToken) {
  const auto tokens = Lexer::tokenize("1");
  ParseContext context(tokens);
  measureError([&] { (void)context.at(tokens.size()); }, "", "rejectOutOfBoundsToken");
  measureError([&] { (void)context.requireToken(0, TokenType::Identifier, "expected name"); }, "expected name", "rejectWrongTokenKind");
}
}
}

namespace minilang::bench {
TEST(StatementParserBenchmarks, WriteTextStatement) {
  const auto tokens = Lexer::tokenize("writeText(\"unused\", \"text\")");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser parser(context, expressions);
  UniquePtr<ast::Statement> result;
  measure([&] { context.moveTo(0); result = parser.parseStatement(false, false); parser.requireStatementEnd(); }, [&] {
    ASSERT_NE(dynamic_cast<const ast::UpdateStatement*>(result.get()), nullptr);
    ASSERT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
  }, "parseWriteTextStatement");
}

TEST(ParseContextBenchmarks, PastEndPositionAndOperand) {
  const auto tokens = Lexer::tokenize("1");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  measureError([&] { context.moveTo(tokens.size() + 1); }, "Позиция", "rejectPastEndPosition");
  context.moveTo(tokens.size());
  measureError([&] { expressions.parseOperand(); }, "конец ввода", "rejectOperandAtEof");
  measureError([&] { (void)context.requireToken(tokens.size(), TokenType::Number, "missing"); }, "missing", "rejectMissingRequiredToken");
}
}
