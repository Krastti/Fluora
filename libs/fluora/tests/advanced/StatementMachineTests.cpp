#include "fluora/ast/statements.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/parser/modules/StatementParser.h"

#include <gtest/gtest.h>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

TEST(StatementMachine, BuildsNestedBlocksAndKeepsOtherwiseWithNearestWhen) {
  const auto program = Parser::parse(Lexer::tokenize(
    "function f(n):\n"
    "for i in range(n)\n"
    "when i > 0\n"
    "while i < n do\ncontinue\nend\n"
    "otherwise\nbreak\nend\nend\nreturn n\nend\n"
    "print 7"));
  ASSERT_EQ(program.size(), 2u);
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  ASSERT_EQ(function->body.size(), 2u);
  EXPECT_NE(dynamic_cast<const ast::Return*>(function->body[1].get()), nullptr);
  const auto* loop = dynamic_cast<const ast::For*>(function->body[0].get());
  ASSERT_NE(loop, nullptr);
  ASSERT_EQ(loop->body.size(), 1u);
  const auto* branch = dynamic_cast<const ast::When*>(loop->body[0].get());
  ASSERT_NE(branch, nullptr);
  ASSERT_EQ(branch->thenBranch.size(), 1u);
  ASSERT_EQ(branch->otherwiseBranch.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::BreakStatement*>(branch->otherwiseBranch[0].get()), nullptr);
  const auto* repeat = dynamic_cast<const ast::RepeatWhile*>(branch->thenBranch[0].get());
  ASSERT_NE(repeat, nullptr);
  ASSERT_EQ(repeat->body.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::ContinueStatement*>(repeat->body[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(program[1].get()), nullptr);
}

TEST(StatementMachine, ParsesDeepMixedBlocksWithoutRecursiveBlockCalls) {
  constexpr std::size_t depth = 4096;
  std::string source;
  for (std::size_t i = 0; i < depth; ++i) {
    switch (i % 3) {
      case 0: source += "when 1 < 2\n"; break;
      case 1: source += "while 1 < 2 do\n"; break;
      default: source += "for i in range(1)\n"; break;
    }
  }
  source += "print 7\n";
  for (std::size_t i = 0; i < depth; ++i) source += "end\n";

  auto program = Parser::parse(Lexer::tokenize(source));
  ASSERT_EQ(program.size(), 1u);
  auto current = std::move(program[0]);
  // Разбираем владение по уровням, чтобы не проверять здесь рекурсивный деструктор AST
  for (std::size_t i = 0; i < depth; ++i) {
    Array<UniquePtr<ast::Statement>>* body = nullptr;
    if (i % 3 == 0) {
      auto* node = dynamic_cast<ast::When*>(current.get());
      ASSERT_NE(node, nullptr);
      body = &node->thenBranch;
    } else if (i % 3 == 1) {
      auto* node = dynamic_cast<ast::RepeatWhile*>(current.get());
      ASSERT_NE(node, nullptr);
      body = &node->body;
    } else {
      auto* node = dynamic_cast<ast::For*>(current.get());
      ASSERT_NE(node, nullptr);
      body = &node->body;
    }
    ASSERT_EQ(body->size(), 1u);
    auto child = std::move((*body)[0]);
    current = std::move(child);
  }
  EXPECT_NE(dynamic_cast<ast::Print*>(current.get()), nullptr);
}

TEST(StatementMachine, RestoresFunctionAndLoopContextsAfterHeaderOrBodyFailure) {
  for (const std::string source : {
      "function f():\nfor i in range(1)\nwhen 1 < 2\notherwise\notherwise\n",
      "function f():\nwhile 1 < 2 do\nwhen\n",
      "function f():\nwhile 1 < 2 do\nprint 1\n"}) {
    SCOPED_TRACE(source);
    const auto tokens = Lexer::tokenize(source);
    ParseContext context(tokens);
    ExpressionParser expressions(context);
    StatementParser statements(context, expressions);
    EXPECT_THROW(statements.parseTopLevelStatement(), std::invalid_argument);
    EXPECT_FALSE(context.machine().canUseLoopControl());
    EXPECT_FALSE(context.machine().canUseFunctionControl());
    context.moveTo(0);
    EXPECT_THROW(statements.parseTopLevelStatement(), std::invalid_argument);
    EXPECT_FALSE(context.machine().canUseLoopControl());
    EXPECT_FALSE(context.machine().canUseFunctionControl());
  }
}

TEST(StatementMachine, KeepsSeparateParsersIndependentAfterError) {
  const auto badTokens = Lexer::tokenize("when 1 < 2\nprint 1");
  const auto goodTokens = Lexer::tokenize("print 7");
  ParseContext badContext(badTokens);
  ParseContext goodContext(goodTokens);
  ExpressionParser badExpressions(badContext);
  ExpressionParser goodExpressions(goodContext);
  StatementParser badParser(badContext, badExpressions);
  StatementParser goodParser(goodContext, goodExpressions);

  EXPECT_THROW((void)badParser.parseTopLevelStatement(), std::invalid_argument);
  const auto statement = goodParser.parseTopLevelStatement();
  EXPECT_NE(dynamic_cast<const ast::Print*>(statement.get()), nullptr);
}

TEST(StatementMachine, RequiresSeparatorsAndRejectsMismatchedBranches) {
  for (const std::string source : {
      "when 1 < 2\nprint 1 end",
      "when 1 < 2\notherwise print 1\nend",
      "when 1 < 2\notherwise\notherwise\nend",
      "when 1 < 2\nwhile 1 < 2 do\notherwise\nend\nend",
      "while 1 < 2 do\nend print 1",
      "when 1 < 2\nfunction f(): 1 end\nend"}) {
    EXPECT_THROW(Parser::parse(Lexer::tokenize(source)), std::invalid_argument) << source;
  }
  EXPECT_NO_THROW(Parser::parse(Lexer::tokenize("when 1 < 2\notherwise\nend")));
}

TEST(StatementMachine, AcceptsTokenTransitionsAcrossDeclarationAndHeaderVariants) {
  for (const std::string source : {
      "remember x = 1\nconst y = 2\nx += y\nx -= 1\n++x\nx--",
      "remember a[2]\nremember b[] = {}\nremember c[] = {1,2}\nremember d[2] = 3\na[0] = 4",
      "remember object.first.second = 1",
      "struct Point\n\nx\ny = 2\nz = 1 + 3\nend",
      "function f(a,b,c): a + b + c end\nfunction g():\nglobal x\nreturn 1\nend",
      "when 1 < 2\notherwise\nwhile 1 < 2 do\nfor i in range(2)\nbreak\nend\nend\nend"}) {
    EXPECT_NO_THROW(Parser::parse(Lexer::tokenize(source))) << source;
  }
}

TEST(StatementMachine, PreservesMessagesForInvalidSyntaxTransitions) {
  struct DiagnosticCase {
    const char* source;
    const char* message;
  };
  for (const auto& test : {
      DiagnosticCase{"remember = 1", "Ожидалось имя после remember или const"},
      DiagnosticCase{"remember x 1", "Ожидался знак = после имени переменной"},
      DiagnosticCase{"const x.y = 1", "Ожидался знак = после имени переменной"},
      DiagnosticCase{"remember a[1 = {0}", "Ожидалась ]"},
      DiagnosticCase{"remember a[] {0}", "Ожидался ="},
      DiagnosticCase{"remember a[] = {1,2", "Ожидалась }"},
      DiagnosticCase{"remember p. = 1", "Ожидалось имя поля после точки"},
      DiagnosticCase{"remember p.x 1", "Ожидался знак = после поля"},
      DiagnosticCase{"a[0] 1", "Ожидался ="},
      DiagnosticCase{"for i range(1)\nend", "Ожидалось in после имени переменной"},
      DiagnosticCase{"repeat while 1 < 2\nend", "Вместо repeat while используйте while <условие> do <тело> end"},
      DiagnosticCase{"when 1 < 2", "Ожидался перевод строки после условия when"},
      DiagnosticCase{"function f(a,): 1 end", "Ожидалось имя параметра функции"},
      DiagnosticCase{"function f(a b): 1 end", "Ожидалась закрывающая скобка после списка параметров"},
      DiagnosticCase{"function f() 1 end", "Ожидалось двоеточие после списка параметров"},
      DiagnosticCase{"function f(): 1", "Ожидался end после выражения функции"},
      DiagnosticCase{"struct P x\nend", "Ожидался перевод строки после имени структуры"},
      DiagnosticCase{"struct P\nx y\nend", "Ожидался перевод строки после имени поля"}}) {
    SCOPED_TRACE(test.source);
    try {
      (void)Parser::parse(Lexer::tokenize(test.source));
      FAIL() << "Ожидалась синтаксическая ошибка";
    } catch (const std::invalid_argument& error) {
      EXPECT_STREQ(error.what(), test.message);
    }
  }
}

TEST(StatementMachine, ResetsSyntaxPhaseBeforeNextInstructionAfterFailure) {
  const auto tokens = Lexer::tokenize("function f(x,): 1 end\nprint 9");
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser statements(context, expressions);
  EXPECT_THROW(statements.parseTopLevelStatement(), std::invalid_argument);
  EXPECT_FALSE(context.machine().canUseFunctionControl());
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    if (tokens[i].type != TokenType::Print) continue;
    context.moveTo(i);
    const auto statement = statements.parseStatement();
    EXPECT_NE(dynamic_cast<const ast::Print*>(statement.get()), nullptr);
    EXPECT_EQ(context.at(context.position()).type, TokenType::EndOfFile);
    return;
  }
  FAIL() << "Не найдена следующая инструкция";
}

TEST(StatementMachine, RequiresSeparateTryAndSingleMatchingExceptAndThrowOperand) {
  for (const auto* source : {"except", "try\nend", "try\nexcept\nexcept\nend",
       "try print 1\nexcept\nend", "try\nexcept print 1\nend",
       "function f(): try\nexcept\nend\nend", "try\nwhen 1 < 2\nexcept\nend\nend",
       "throw", "throw\nprint 1", "throw 1 2"}) {
    EXPECT_THROW(Parser::parse(Lexer::tokenize(source)), std::invalid_argument) << source;
  }
}
