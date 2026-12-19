#include <gtest/gtest.h>

#include "lexer/lexer.h"
#include "parser/parser.h"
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



TEST(ParserTests, BindsNumericUpdatesBeforeMultiplication) {
  const auto program = parse("print ++x * y--");
  ASSERT_EQ(program.size(), 1u);
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* product = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(product, nullptr);
  EXPECT_EQ(product->operation, TokenType::Star);
  const auto* prefix = dynamic_cast<const ast::Update*>(product->leftOperand());
  const auto* postfix = dynamic_cast<const ast::Update*>(product->rightOperand());
  ASSERT_NE(prefix, nullptr);
  ASSERT_NE(postfix, nullptr);
  EXPECT_EQ(prefix->variable, "x");
  EXPECT_EQ(prefix->operation, TokenType::Increment);
  EXPECT_FALSE(prefix->postfix);
  EXPECT_EQ(postfix->variable, "y");
  EXPECT_EQ(postfix->operation, TokenType::Decrement);
  EXPECT_TRUE(postfix->postfix);
}

TEST(ParserTests, RequiresVariableNamesForUpdates) {
  for (const char* source : {"print ++1", "print 1--", "print (x)++", "print f()--",
                             "x++ + 1", "x++--", "x +=", "print x += 1", "1 -= 2"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}



TEST(ParserTests, DistinguishesEmptyCallFromIdentifier) {
  const auto program = parse("print f()\nprint f");
  ASSERT_EQ(program.size(), 2u);

  const auto* callPrint = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(callPrint, nullptr);
  const auto* call = dynamic_cast<const ast::Call*>(callPrint->forOutput.getRoot());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->name, "f");
  EXPECT_EQ(call->arguments.size(), 0u);

  const auto* namePrint = dynamic_cast<const ast::Print*>(program[1].get());
  ASSERT_NE(namePrint, nullptr);
  const auto* name = dynamic_cast<const ast::Identifier*>(namePrint->forOutput.getRoot());
  ASSERT_NE(name, nullptr);
  EXPECT_EQ(name->name, "f");
}

TEST(ParserTests, ContinuesParsingExpressionAfterEmptyCall) {
  const auto program = parse("print f() + 2");
  ASSERT_EQ(program.size(), 1u);
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* sum = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
  EXPECT_NE(dynamic_cast<const ast::Call*>(sum->leftOperand()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::IntegerLiteral*>(sum->rightOperand()), nullptr);
}



TEST(ParserTests, ParsesCallArgumentsAsExpressionsInOrder) {
  const auto program = parse("print 2 * f(3 + 4, g(5))");
  ASSERT_EQ(program.size(), 1u);
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* product = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(product, nullptr);
  EXPECT_EQ(product->operation, TokenType::Star);
  const auto* call = dynamic_cast<const ast::Call*>(product->rightOperand());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->name, "f");
  ASSERT_EQ(call->arguments.size(), 2u);

  const auto* sum = dynamic_cast<const ast::Binary*>(call->arguments[0].getRoot());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
  const auto* nested = dynamic_cast<const ast::Call*>(call->arguments[1].getRoot());
  ASSERT_NE(nested, nullptr);
  EXPECT_EQ(nested->name, "g");
  ASSERT_EQ(nested->arguments.size(), 1u);
  const auto* number = dynamic_cast<const ast::IntegerLiteral*>(nested->arguments[0].getRoot());
  ASSERT_NE(number, nullptr);
  EXPECT_EQ(number->lexeme, "5");
}

TEST(ParserTests, ParsesStandaloneCallsAndRejectsTrailingOperators) {
  for (const char* source : {"f()", "f(2 + 3)"}) {
    const auto program = parse(source);
    ASSERT_EQ(program.size(), 1u);
    const auto* statement = dynamic_cast<const ast::UpdateStatement*>(program[0].get());
    ASSERT_NE(statement, nullptr);
    const auto* call = dynamic_cast<const ast::Call*>(statement->expression.getRoot());
    ASSERT_NE(call, nullptr);
    EXPECT_EQ(call->name, "f");
  }
  EXPECT_THROW(parse("f() + 1"), std::invalid_argument);
}

TEST(ParserTests, RejectsMalformedCallArgumentLists) {
  for (const char* source : {"print f(,1)", "print f(1,)", "print f(1,,2)", "print f(1 2)"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, ParsesParameterlessFunctionDeclarationAndFollowingStatement) {
  const auto program = parse("function f(): g() end\nprint f()");
  ASSERT_EQ(program.size(), 2u);
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->name, "f");
  EXPECT_EQ(function->parameters.size(), 0u);
  EXPECT_EQ(function->result.getRoot(), nullptr);
  ASSERT_EQ(function->body.size(), 1u);
  const auto* statement = dynamic_cast<const ast::UpdateStatement*>(function->body[0].get());
  ASSERT_NE(statement, nullptr);
  const auto* call = dynamic_cast<const ast::Call*>(statement->expression.getRoot());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->name, "g");
  EXPECT_NE(dynamic_cast<const ast::Print*>(program[1].get()), nullptr);
}



TEST(ParserTests, StoresFinalReturnAsMultilineFunctionStatement) {
  const auto program = parse(
      "function f(x):\r\n"
      "  remember y = x + 1\r\n"
      "  when y > 1\r\n"
      "    remember y = y * 2\r\n"
      "  end\r\n"
      "  return y\r\n"
      "\r\n"
      "end");
  ASSERT_EQ(program.size(), 1u);
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  ASSERT_EQ(function->body.size(), 3u);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(function->body[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::When*>(function->body[1].get()), nullptr);
  EXPECT_EQ(function->result.getRoot(), nullptr);
  const auto* returned = dynamic_cast<const ast::Return*>(function->body[2].get());
  ASSERT_NE(returned, nullptr);
  const auto* result = dynamic_cast<const ast::Identifier*>(returned->expression.getRoot());
  ASSERT_NE(result, nullptr);
  EXPECT_EQ(result->name, "y");
}

TEST(ParserTests, ParsesReturnInsideWhenAndFollowingReturn) {
  const auto program = parse(
      "function abs(x):\n"
      "when x < 0\nreturn 0 - x\nend\nreturn x\nend");
  ASSERT_EQ(program.size(), 1u);
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  ASSERT_EQ(function->body.size(), 2u);
  EXPECT_EQ(function->result.getRoot(), nullptr);
  const auto* branch = dynamic_cast<const ast::When*>(function->body[0].get());
  ASSERT_NE(branch, nullptr);
  ASSERT_EQ(branch->thenBranch.size(), 1u);
  const auto* returned = dynamic_cast<const ast::Return*>(branch->thenBranch[0].get());
  ASSERT_NE(returned, nullptr);
  EXPECT_NE(dynamic_cast<const ast::Binary*>(returned->expression.getRoot()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Return*>(function->body[1].get()), nullptr);
}

TEST(ParserTests, ParsesNestedReturningBranchesWithoutFinalReturn) {
  const auto program = parse(
      "function choose(x):\n"
      "when x < 0\n"
      "  when x < 0 - 10\nreturn 1\notherwise\nreturn 2\nend\n"
      "otherwise\nreturn 3\nend\nend\nprint choose(1)");
  ASSERT_EQ(program.size(), 2u);
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->result.getRoot(), nullptr);
  ASSERT_EQ(function->body.size(), 1u);
  const auto* outer = dynamic_cast<const ast::When*>(function->body[0].get());
  ASSERT_NE(outer, nullptr);
  ASSERT_EQ(outer->thenBranch.size(), 1u);
  ASSERT_EQ(outer->otherwiseBranch.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Return*>(outer->otherwiseBranch[0].get()), nullptr);
  const auto* inner = dynamic_cast<const ast::When*>(outer->thenBranch[0].get());
  ASSERT_NE(inner, nullptr);
  ASSERT_EQ(inner->thenBranch.size(), 1u);
  ASSERT_EQ(inner->otherwiseBranch.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Return*>(inner->thenBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Return*>(inner->otherwiseBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(program[1].get()), nullptr);
}

TEST(ParserTests, RejectsMalformedOrOutOfFunctionReturn) {
  for (const char* source : {
      "return 1",
      "when 1 > 2\nreturn 1\nend",
      "return",
      "function f():\nreturn\nprint 1\nend",
      "function f():\nwhen 1 > 2\nreturn\nend\nreturn 1\nend",
      "function f():\nreturn 1\nprint (\nend",
      "function f():\nreturn 1 print 2 end",
      "function f():\nreturn 1\n"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, ParsesFunctionParametersInDeclarationOrder) {
  const auto program = parse("function add(a, b): a + b end\nfunction same(b, a): a end");
  ASSERT_EQ(program.size(), 2u);
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->name, "add");
  ASSERT_EQ(function->parameters.size(), 2u);
  EXPECT_EQ(function->parameters[0], "a");
  EXPECT_EQ(function->parameters[1], "b");
  const auto* sum = dynamic_cast<const ast::Binary*>(function->result.getRoot());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
}

TEST(ParserTests, ReportsRepeatedFunctionParameterName) {
  try {
    parse("function f(a, b, a): a end");
    FAIL() << "Ожидалась ошибка повторного имени параметра";
  } catch (const std::invalid_argument& error) {
    EXPECT_STREQ(error.what(), "Повторяющееся имя параметра: a");
  }
}

TEST(ParserTests, RejectsMalformedFunctionParameterLists) {
  for (const char* source : {"function f(,a): a end", "function f(a,): a end",
                             "function f(a,,b): a end", "function f(a b): a end",
                             "function f(a + 1): a end", "function f(1): 1 end",
                             "function f(print): 1 end"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, RejectsMalformedFunctionDeclarations) {
  for (const char* source : {"function (): 1 end", "function f(: 1 end", "function f() 1 end",
                             "function f() -> 1 end", "function f() ->\nreturn 1\nend", "function f(): 1", "function f(): 1 end print 2"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, RejectsNestedFunctionDeclaration) {
  EXPECT_THROW(parse("when 1 == 1\nfunction f(): 1 end\nend"), std::invalid_argument);
}

TEST(ParserTests, ParsesNestedWhenAndKeepsEachBranchAtItsOwnLevel) {
  const auto program = parse(
      "when (x + 1) < 3\n"
      "  when x == 1\n"
      "    print 1\n"
      "  otherwise\n"
      "    remember x = 2\n"
      "  end\n"
      "  print x\n"
      "otherwise\n"
      "  remember x = 3\n"
      "end\n"
      "print x");
  ASSERT_EQ(program.size(), 2u);
  const auto* outer = dynamic_cast<const ast::When*>(program[0].get());
  ASSERT_NE(outer, nullptr);
  const auto* condition = dynamic_cast<const ast::Binary*>(outer->condition.getRoot());
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(condition->operation, TokenType::Less);
  ASSERT_EQ(outer->thenBranch.size(), 2u);
  ASSERT_EQ(outer->otherwiseBranch.size(), 1u);

  const auto* inner = dynamic_cast<const ast::When*>(outer->thenBranch[0].get());
  ASSERT_NE(inner, nullptr);
  ASSERT_EQ(inner->thenBranch.size(), 1u);
  ASSERT_EQ(inner->otherwiseBranch.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Print*>(inner->thenBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(inner->otherwiseBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(outer->thenBranch[1].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(outer->otherwiseBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(program[1].get()), nullptr);
}

TEST(ParserTests, ParsesEmptyWhenBranchesAndEndBeforeEof) {
  const auto program = parse("when 1 < 2\r\n\r\nend\r\nwhen flag\notherwise\n\nend");
  ASSERT_EQ(program.size(), 2u);
  for (std::size_t i = 0; i < program.size(); ++i) {
    const auto* when = dynamic_cast<const ast::When*>(program[i].get());
    ASSERT_NE(when, nullptr);
    EXPECT_NE(when->condition.getRoot(), nullptr);
    EXPECT_EQ(when->thenBranch.size(), 0u);
    EXPECT_EQ(when->otherwiseBranch.size(), 0u);
  }
}

TEST(ParserTests, ParsesWhenInsideRepeatWhile) {
  const auto program = parse(
      "while n < 3 do\n"
      "  when n == 1\n"
      "    print 1\n"
      "  otherwise\n"
      "    print n\n"
      "  end\n"
      "  remember n = n + 1\n"
      "end\n"
      "print n");
  ASSERT_EQ(program.size(), 2u);
  const auto* loop = dynamic_cast<const ast::RepeatWhile*>(program[0].get());
  ASSERT_NE(loop, nullptr);
  const auto* condition = dynamic_cast<const ast::Binary*>(loop->condition.getRoot());
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(condition->operation, TokenType::Less);
  ASSERT_EQ(loop->body.size(), 2u);

  const auto* when = dynamic_cast<const ast::When*>(loop->body[0].get());
  ASSERT_NE(when, nullptr);
  ASSERT_EQ(when->thenBranch.size(), 1u);
  ASSERT_EQ(when->otherwiseBranch.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Print*>(when->thenBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(when->otherwiseBranch[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(loop->body[1].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(program[1].get()), nullptr);
}

TEST(ParserTests, ParsesRepeatWhileInsideWhen) {
  const auto program = parse(
      "when flag\n"
      "  while n < 3 do\n"
      "    remember n = n + 1\n"
      "  end\n"
      "  print n\n"
      "otherwise\n"
      "  while other do\n"
      "\n"
      "  end\n"
      "end");
  ASSERT_EQ(program.size(), 1u);
  const auto* when = dynamic_cast<const ast::When*>(program[0].get());
  ASSERT_NE(when, nullptr);
  ASSERT_EQ(when->thenBranch.size(), 2u);
  ASSERT_EQ(when->otherwiseBranch.size(), 1u);

  const auto* loop = dynamic_cast<const ast::RepeatWhile*>(when->thenBranch[0].get());
  ASSERT_NE(loop, nullptr);
  ASSERT_EQ(loop->body.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(loop->body[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(when->thenBranch[1].get()), nullptr);

  const auto* emptyLoop = dynamic_cast<const ast::RepeatWhile*>(when->otherwiseBranch[0].get());
  ASSERT_NE(emptyLoop, nullptr);
  EXPECT_EQ(emptyLoop->body.size(), 0u);
}

TEST(ParserTests, ParsesForRangeVariableStopAndBody) {
  const auto program = parse("for index in range((1 + 2))\nprint index\nend\nprint index");
  ASSERT_EQ(program.size(), 2u);
  const auto* loop = dynamic_cast<const ast::For*>(program[0].get());
  ASSERT_NE(loop, nullptr);
  EXPECT_EQ(loop->variable, "index");
  const auto* stop = dynamic_cast<const ast::Binary*>(loop->stop.getRoot());
  ASSERT_NE(stop, nullptr);
  EXPECT_EQ(stop->operation, TokenType::Plus);
  ASSERT_EQ(loop->body.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Print*>(loop->body[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(program[1].get()), nullptr);
}

TEST(ParserTests, RejectsMalformedForRangeHeadersAndBlocks) {
  for (const auto* source : {"for in range(3)\nend", "for i range(3)\nend", "for i in (3)\nend",
                             "for i in range()\nend", "for i in range(3\nend",
                             "for i in range(3) print i\nend", "for i in range(3)\nprint i"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, RejectsMalformedWhileWithBlockDiagnostics) {
  const std::pair<const char*, const char*> cases[] = {
    {"while do\nend", "Ожидалось условие после while"},
    {"while\nend", "Ожидалось условие после while"},
    {"while flag\nend", "Ожидался do после условия while"},
    {"while flag do\nprint 1", "Ожидался end для блока while"},
    {"while flag do\nend print 1", "Ожидался перевод строки или конец файла"},
    {"while flag do print 1 print 2\nend", "Ожидался перевод строки после инструкции в блоке"},
    {"when flag\nwhile other do\notherwise\nend", "Неожиданный otherwise в блоке while"}
  };
  for (const auto& [source, message] : cases) {
    try {
      parse(source);
      ADD_FAILURE() << source;
    } catch (const std::invalid_argument& error) {
      EXPECT_STREQ(error.what(), message) << source;
    }
  }
}

TEST(ParserTests, RejectsMalformedWhenWithBlockDiagnostics) {
  const std::pair<const char*, const char*> cases[] = {
    {"when\nend", "Ожидалось условие после when"},
    {"when flag print 1\nend", "Ожидался перевод строки после условия when"},
    {"when flag\notherwise print 1\nend", "Ожидался перевод строки после otherwise"},
    {"when flag\nprint 1 end", "Ожидался перевод строки после инструкции в блоке"},
    {"when flag\nprint 1", "Ожидался end для блока when"},
    {"when flag\notherwise\notherwise\nend", "Неожиданный otherwise в блоке when"},
    {"when flag\nwhen other\nend", "Ожидался end для блока when"},
    {"when flag\nend print 1", "Ожидался перевод строки или конец файла"},
    {"otherwise\n", "Неожиданный otherwise вне блока when"},
    {"end", "Неожиданный end вне блока"}
  };
  for (const auto& [source, message] : cases) {
    try {
      parse(source);
      ADD_FAILURE() << source;
    } catch (const std::invalid_argument& error) {
      EXPECT_STREQ(error.what(), message) << source;
    }
  }
}

TEST(ParserTests, MultiplicationBindsMoreTightlyThanAddition) {
  const auto program = parse("print 2 + 3 * 4");
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* sum = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
  const auto* left = dynamic_cast<const ast::IntegerLiteral*>(sum->leftOperand());
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(left->lexeme, "2");
  const auto* product = dynamic_cast<const ast::Binary*>(sum->rightOperand());
  ASSERT_NE(product, nullptr);
  EXPECT_EQ(product->operation, TokenType::Star);
}

TEST(ParserTests, ParenthesesOverridePrecedence) {
  const auto program = parse("print (2 + 3) * 4\n");
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* product = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(product, nullptr);
  EXPECT_EQ(product->operation, TokenType::Star);
  const auto* sum = dynamic_cast<const ast::Binary*>(product->leftOperand());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
}

TEST(ParserTests, OperatorsAtEachLevelAssociateToTheLeft) {
  for (const auto* source : {"print 10 - 3 - 2", "print 20 / 5 / 2",
                              "print 1 < 2 < 3", "print 1 == 2 != 3"}) {
    const auto program = parse(source);
    const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
    ASSERT_NE(print, nullptr);
    const auto* binary = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
    ASSERT_NE(binary, nullptr);
    EXPECT_NE(dynamic_cast<const ast::Binary*>(binary->leftOperand()), nullptr);
    EXPECT_NE(dynamic_cast<const ast::IntegerLiteral*>(binary->rightOperand()), nullptr);
  }
}

TEST(ParserTests, EqualityBindsLessTightlyThanComparisonAndArithmetic) {
  const auto program = parse("print 1 + 2 < 4 == 5 >= 6");
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* equality = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(equality, nullptr);
  EXPECT_EQ(equality->operation, TokenType::EqualEqual);
  const auto* less = dynamic_cast<const ast::Binary*>(equality->leftOperand());
  const auto* greater = dynamic_cast<const ast::Binary*>(equality->rightOperand());
  ASSERT_NE(less, nullptr);
  ASSERT_NE(greater, nullptr);
  EXPECT_EQ(less->operation, TokenType::Less);
  EXPECT_EQ(greater->operation, TokenType::GreaterEqual);
  const auto* sum = dynamic_cast<const ast::Binary*>(less->leftOperand());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
}



TEST(ParserTests, GrowsAndMovesProgramWithoutLosingStatements) {
  std::string source;
  for (int i = 0; i < 100; ++i) source += "print " + std::to_string(i) + "\n";
  auto program = parse(source);
  auto moved = std::move(program);
  EXPECT_EQ(program.size(), 0u);
  ASSERT_EQ(moved.size(), 100u);
  for (std::size_t i = 0; i < moved.size(); ++i) {
    const auto* print = dynamic_cast<const ast::Print*>(moved[i].get());
    ASSERT_NE(print, nullptr);
    const auto* number = dynamic_cast<const ast::IntegerLiteral*>(print->forOutput.getRoot());
    ASSERT_NE(number, nullptr);
    EXPECT_EQ(number->lexeme, std::to_string(i));
  }
}

TEST(ParserTests, RejectsMalformedStatementsAndExpressions) {
  for (const auto* source : {"remember", "remember = 1", "remember x 1", "remember x =",
      "print", "print ()", "print (1 + 2", "print 1 +", "print 1 2", "print 1 print 2",
      "1 + 2", "print -", "print 1)", "print 1 + * 2", "print 1\nremember x = ("}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, RejectsMissingOrPrematureEndOfFile) {
  Parser parser;
  Array<Token> empty;
  EXPECT_THROW(parser.parse(empty), std::invalid_argument);
  Array<Token> missing;
  missing.push_back({TokenType::Print, "print"});
  EXPECT_THROW(parser.parse(missing), std::invalid_argument);
  auto premature = Lexer::tokenize("");
  premature.push_back({TokenType::EndOfFile, ""});
  EXPECT_THROW(parser.parse(premature), std::invalid_argument);
}



namespace {
class RecordingVisitor : public ast::ExprVisitor, public ast::StatementVisitor {
public:
  Array<std::string> events;
  bool visitChildren = false;
  const ast::Expr* lastExpression = nullptr;
  const ast::Statement* lastStatement = nullptr;

  void visit(const ast::IndexAccess& node) override {
    lastExpression = &node;
    events.push_back("index:" + node.variable);
    if (visitChildren) node.index()->accept(*this);
  }

  void visit(const ast::ArrayDeclaration& node) override {
    lastStatement = &node;
    events.push_back("array:" + node.variable);
    if (visitChildren) {
      if (node.size.has_value()) node.size.value().getRoot()->accept(*this);
      for (std::size_t i = 0; i < node.initializers.size(); ++i) {
        node.initializers[i].getRoot()->accept(*this);
      }
    }
  }

  void visit(const ast::IndexAssignment& node) override {
    lastStatement = &node;
    events.push_back("index assignment:" + node.variable);
    if (visitChildren) {
      node.index.getRoot()->accept(*this);
      node.right.getRoot()->accept(*this);
    }
  }

  void visit(const ast::FieldAccess& node) override {
    lastExpression = &node;
    events.push_back("field:" + node.field);
    if (visitChildren) node.object()->accept(*this);
  }

  void visit(const ast::StructDeclaration& node) override {
    lastStatement = &node;
    events.push_back("struct:" + node.name);
    if (visitChildren) {
      for (std::size_t i = 0; i < node.defaults.size(); ++i) {
        if (const auto* value = node.defaults[i].getRoot()) value->accept(*this);
      }
    }
  }

  void visit(const ast::FieldAssignment& node) override {
    lastStatement = &node;
    events.push_back("field assignment");
    if (visitChildren) {
      node.target.getRoot()->accept(*this);
      node.right.getRoot()->accept(*this);
    }
  }

  void visit(const ast::Global& node) override {
    lastStatement = &node;
    events.push_back("global:" + node.variable);
  }

  void visit(const ast::IntegerLiteral& node) override {
    lastExpression = &node;
    events.push_back("integer:" + node.lexeme);
  }
  void visit(const ast::NumberLiteral& node) override {
    lastExpression = &node;
    events.push_back("number:" + node.lexeme);
  }

  void visit(const ast::Identifier& node) override {
    lastExpression = &node;
    events.push_back("identifier:" + node.name);
  }

  void visit(const ast::StringLiteral& node) override {
    lastExpression = &node;
    events.push_back("string:" + node.lexeme);
  }

  void visit(const ast::Call& node) override {
    lastExpression = &node;
    events.push_back("call:" + node.name);
    if (visitChildren) {
      for (std::size_t i = 0; i < node.arguments.size(); ++i) {
        node.arguments[i].getRoot()->accept(*this);
      }
    }
  }

  void visit(const ast::Binary& node) override {
    lastExpression = &node;
    events.push_back("binary");
    if (visitChildren) {
      node.leftOperand()->accept(*this);
      node.rightOperand()->accept(*this);
    }
  }

  void visit(const ast::Update& node) override {
    lastExpression = &node;
    events.push_back("update:" + node.variable);
  }

  void visit(const ast::Remember& node) override {
    lastStatement = &node;
    events.push_back("remember:" + node.variable);
    if (visitChildren) node.right.getRoot()->accept(*this);
  }

  void visit(const ast::UpdateStatement& node) override {
    lastStatement = &node;
    events.push_back("update statement");
    if (visitChildren) node.expression.getRoot()->accept(*this);
  }

  void visit(const ast::BreakStatement&) override { events.push_back("break"); }
  void visit(const ast::ContinueStatement&) override { events.push_back("continue"); }

  void visit(const ast::Print& node) override {
    lastStatement = &node;
    events.push_back("print");
    if (visitChildren) node.forOutput.getRoot()->accept(*this);
  }

  void visit(const ast::Return& node) override {
    lastStatement = &node;
    events.push_back("return");
    if (visitChildren) node.expression.getRoot()->accept(*this);
  }

  void visit(const ast::TryExcept& node) override {
    lastStatement = &node;
    events.push_back("try");
    if (visitChildren) {
      for (const auto& statement : node.body) statement->accept(*this);
      for (const auto& statement : node.handler) statement->accept(*this);
    }
  }

  void visit(const ast::Throw& node) override {
    lastStatement = &node;
    events.push_back("throw");
    if (visitChildren) node.expression.getRoot()->accept(*this);
  }

  void visit(const ast::When& node) override {
    lastStatement = &node;
    events.push_back("when");
    if (visitChildren) {
      node.condition.getRoot()->accept(*this);
      for (std::size_t i = 0; i < node.thenBranch.size(); ++i) node.thenBranch[i]->accept(*this);
      for (std::size_t i = 0; i < node.otherwiseBranch.size(); ++i) node.otherwiseBranch[i]->accept(*this);
    }
  }

  void visit(const ast::RepeatWhile& node) override {
    lastStatement = &node;
    events.push_back("repeat while");
    if (visitChildren) {
      node.condition.getRoot()->accept(*this);
      for (std::size_t i = 0; i < node.body.size(); ++i) node.body[i]->accept(*this);
    }
  }

  void visit(const ast::For& node) override {
    lastStatement = &node;
    events.push_back("for:" + node.variable);
    if (visitChildren) {
      node.stop.getRoot()->accept(*this);
      for (std::size_t i = 0; i < node.body.size(); ++i) node.body[i]->accept(*this);
    }
  }

  void visit(const ast::Function& node) override {
    lastStatement = &node;
    events.push_back("function:" + node.name);
    if (visitChildren) {
      for (std::size_t i = 0; i < node.body.size(); ++i) node.body[i]->accept(*this);
      if (const auto* result = node.result.getRoot()) result->accept(*this);
    }
  }
};
}

TEST(ParserTests, VisitorTraversesFunctionResultAndCallArgumentsInOrder) {
  Array<ast::ExpressionTree> arguments;
  arguments.push_back(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier("x"))));
  arguments.push_back(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("2"))));
  Array<std::string> parameters;
  parameters.push_back("x");
  const ast::Function function("twice", std::move(parameters), ast::ExpressionTree::makeLeaf(
      UniquePtr<ast::Expr>(new ast::Call("multiply", std::move(arguments)))));

  RecordingVisitor visitor;
  visitor.visitChildren = true;
  const ast::Statement& statement = function;
  statement.accept(visitor);

  EXPECT_EQ(visitor.lastStatement, &function);
  ASSERT_EQ(visitor.events.size(), 4u);
  EXPECT_EQ(visitor.events[0], "function:twice");
  EXPECT_EQ(visitor.events[1], "call:multiply");
  EXPECT_EQ(visitor.events[2], "identifier:x");
  EXPECT_EQ(visitor.events[3], "number:2");
}

TEST(ParserTests, AcceptDispatchesEachExpressionThroughConstBaseReference) {
  const ast::NumberLiteral number("12");
  const ast::Identifier identifier("x");
  const ast::StringLiteral string("\"hello\"");
  const auto binary = ast::ExpressionTree::makeBinary(TokenType::Plus,
      ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1"))),
      ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("2"))));
  const ast::Expr* nodes[] = {&number, &identifier, &string, binary.getRoot()};
  const std::string expected[] = {"number:12", "identifier:x", "string:\"hello\"", "binary"};
  RecordingVisitor visitor;
  ast::ExprVisitor& expressionVisitor = visitor;

  for (std::size_t i = 0; i < 4; ++i) {
    nodes[i]->accept(expressionVisitor);
    EXPECT_EQ(visitor.lastExpression, nodes[i]);
    ASSERT_EQ(visitor.events.size(), i + 1);
    EXPECT_EQ(visitor.events[i], expected[i]);
  }
}

TEST(ParserTests, AcceptDispatchesStatementsWithoutVisitingChildrenAutomatically) {
  const auto program = parse("remember x = 1\nprint x\nfor i in range(2)\nprint i\nend");
  ASSERT_EQ(program.size(), 3u);
  const ast::When when(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier("flag"))),
                       {}, {});
  const ast::RepeatWhile repeat(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier("flag"))),
                                {});
  const ast::Statement* statements[] = {program[0].get(), program[1].get(), &when, &repeat, program[2].get()};

  RecordingVisitor visitor;
  ast::StatementVisitor& statementVisitor = visitor;
  for (const auto* statement : statements) {
    statement->accept(statementVisitor);
    EXPECT_EQ(visitor.lastStatement, statement);
  }
  ASSERT_EQ(visitor.events.size(), 5u);
  EXPECT_EQ(visitor.events[0], "remember:x");
  EXPECT_EQ(visitor.events[1], "print");
  EXPECT_EQ(visitor.events[2], "when");
  EXPECT_EQ(visitor.events[3], "repeat while");
  EXPECT_EQ(visitor.events[4], "for:i");
  EXPECT_EQ(visitor.lastExpression, nullptr);
}

TEST(ParserTests, VisitorCanTraverseParsedTreeInChosenOrder) {
  const auto program = parse("remember x = 2 + 3 * 4\nprint x\nprint \"hello\"");
  RecordingVisitor visitor;
  visitor.visitChildren = true;
  for (std::size_t i = 0; i < program.size(); ++i) program[i]->accept(visitor);

  const std::string expected[] = {
    "remember:x", "binary", "integer:2", "binary", "integer:3", "integer:4",
    "print", "identifier:x", "print", "string:\"hello\""
  };
  ASSERT_EQ(visitor.events.size(), 10u);
  for (std::size_t i = 0; i < visitor.events.size(); ++i) {
    EXPECT_EQ(visitor.events[i], expected[i]);
  }
}

TEST(ParserTests, SeparatesInitialImportsFromStatements) {
  const auto file = Parser::parseFile(Lexer::tokenize(
    "\nusing \"lib/my math.flu\"\r\n\nusing \"text.flu\"\n"
    "remember x = 5\nprint square(x)"));
  ASSERT_EQ(file.imports.size(), 2u);
  EXPECT_EQ(file.imports[0], "lib/my math.flu");
  EXPECT_EQ(file.imports[1], "text.flu");
  ASSERT_EQ(file.statements.size(), 2u);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(file.statements[0].get()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Print*>(file.statements[1].get()), nullptr);
}

TEST(ParserTests, ParsesImportsAtEndOfFileInBothSourceKinds) {
  for (const auto kind : {Parser::SourceKind::Main, Parser::SourceKind::Library}) {
    const auto file = Parser::parseFile(Lexer::tokenize("using \"a.flu\"\nusing \"b.flu\""), kind);
    ASSERT_EQ(file.imports.size(), 2u);
    EXPECT_EQ(file.imports[1], "b.flu");
    EXPECT_EQ(file.statements.size(), 0u);
  }
}

TEST(ParserTests, ParsesFilesWithoutImportsInBothSourceKinds) {
  for (const auto kind : {Parser::SourceKind::Main, Parser::SourceKind::Library}) {
    for (const char* source : {"", "\n\r\n", "function f(): 1 end\n"}) {
      const auto file = Parser::parseFile(Lexer::tokenize(source), kind);
      EXPECT_EQ(file.imports.size(), 0u);
      EXPECT_EQ(file.statements.size(), source[0] == 'f' ? 1u : 0u);
    }
  }
}

TEST(ParserTests, ParsesLibraryImportsAndFunctionBodies) {
  const auto file = Parser::parseFile(Lexer::tokenize(
    "using \"constants.flu\"\nfunction square(x):\n"
    "remember result = x * x\nprint result\nreturn result\nend"), Parser::SourceKind::Library);
  ASSERT_EQ(file.imports.size(), 1u);
  ASSERT_EQ(file.statements.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Function*>(file.statements[0].get()), nullptr);
}

TEST(ParserTests, RejectsInvalidImportArgumentsAndExtraTokens) {
  for (const char* source : {"using", "using\n", "using 1", "using path", "using \"\"",
                             "using \"a\" \"b\"", "using \"a\" print 1", "using \"a\" using \"b\""}) {
    EXPECT_THROW(Parser::parseFile(Lexer::tokenize(source)), std::invalid_argument) << source;
  }
}

TEST(ParserTests, RejectsImportsAfterStatementsAndInsideBlocks) {
  for (const char* source : {"print 1\nusing \"a\"", "function f(): 1 end\nusing \"a\"",
                             "when 1 == 1\nusing \"a\"\nend",
                             "while 1 == 2 do\nusing \"a\"\nend",
                             "for i in range(1)\nusing \"a\"\nend",
                             "function f():\nusing \"a\"\nreturn 1\nend"}) {
    EXPECT_THROW(Parser::parseFile(Lexer::tokenize(source)), std::invalid_argument) << source;
  }
}

TEST(ParserTests, RejectsTopLevelInstructionsInLibraries) {
  for (const char* source : {"print 1", "global x", "x++", "x += 1",
                             "when 1 == 1\nend", "while 1 == 2 do\nend",
                             "for i in range(1)\nend", "function f(): 1 end\nprint 1"}) {
    EXPECT_THROW(Parser::parseFile(Lexer::tokenize(source), Parser::SourceKind::Library),
                 std::invalid_argument) << source;
  }
}



TEST(ParserTests, RequiresSingleFinalEofWhenParsingFiles) {
  Array<Token> missingEof;
  EXPECT_THROW(Parser::parseFile(missingEof), std::invalid_argument);
  auto tokens = Lexer::tokenize("using \"a.flu\"");
  tokens.push_back({TokenType::EndOfFile, ""});
  EXPECT_THROW(Parser::parseFile(tokens), std::invalid_argument);
}

TEST(ParserTests, StoresSignedNumbersAsLeavesInBinaryExpressions) {
  const auto program = parse("print -2 * -3.5");
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  EXPECT_EQ(print->forOutput.size(), 3u);
  const auto* product = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(product, nullptr);
  EXPECT_EQ(product->operation, TokenType::Star);
  const auto* left = dynamic_cast<const ast::IntegerLiteral*>(product->leftOperand());
  const auto* right = dynamic_cast<const ast::NumberLiteral*>(product->rightOperand());
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(left->lexeme, "-2");
  EXPECT_EQ(right->lexeme, "-3.5");
}



TEST(ParserTests, SignedIntegerDispatchesDirectlyToIntegerVisitor) {
  const auto program = parse("print - 5");
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  EXPECT_EQ(print->forOutput.size(), 1u);
  RecordingVisitor visitor;
  visitor.visitChildren = true;
  program[0]->accept(visitor);
  ASSERT_EQ(visitor.events.size(), 2u);
  EXPECT_EQ(visitor.events[0], "print");
  EXPECT_EQ(visitor.events[1], "integer:-5");
}

TEST(ParserTests, ParsesIoThroughOrdinaryCalls) {
  for (const char* source : {"readLine()", "readNumber()", "readText(path)",
                             "writeText(path, text)", "readLine(1)", "readText(1, 2)",
                             "writeText(1, 2)", "ordinary(1, readNumber())"}) {
    const auto program = parse(std::string("print ") + source);
    const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
    ASSERT_NE(print, nullptr);
    EXPECT_NE(dynamic_cast<const ast::Call*>(print->forOutput.getRoot()), nullptr);
  }
  const auto program = parse("writeText(path, text)");
  const auto* statement = dynamic_cast<const ast::UpdateStatement*>(program[0].get());
  ASSERT_NE(statement, nullptr);
  const auto* call = dynamic_cast<const ast::Call*>(statement->expression.getRoot());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->name, "writeText");
  EXPECT_EQ(call->arguments.size(), 2u);
}

TEST(ParserTests, RejectsMalformedIoCalls) {
  for (const char* source : {"print readLine(", "print readNumber(,)",
                             "print readText(1,)", "writeText(1 2)"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, ParsesStructFieldsInOrderAndEmptyStruct) {
  const auto program = parse("struct Point\n x\n\n y\nend\nstruct Empty\nend");
  ASSERT_EQ(program.size(), 2u);
  const auto* point = dynamic_cast<const ast::StructDeclaration*>(program[0].get());
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(point->name, "Point");
  ASSERT_EQ(point->fields.size(), 2u);
  EXPECT_EQ(point->fields[0], "x");
  EXPECT_EQ(point->fields[1], "y");
  const auto* empty = dynamic_cast<const ast::StructDeclaration*>(program[1].get());
  ASSERT_NE(empty, nullptr);
  EXPECT_EQ(empty->fields.size(), 0u);
  const auto library = Parser::parseFile(Lexer::tokenize("struct P\nx\nend"), Parser::SourceKind::Library);
  ASSERT_EQ(library.statements.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::StructDeclaration*>(library.statements[0].get()), nullptr);
}

TEST(ParserTests, RejectsMalformedAndNestedStructDeclarations) {
  for (const char* source : {"struct", "struct P", "struct P\nx", "struct P\nx\n",
      "struct P\nx =\nend", "struct P\nprint 1\nend",
      "struct P\nx y\nend", "struct P\nstruct Q\nend\nend",
      "when 1 == 1\nstruct P\nend\nend"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, ReportsRepeatedStructFieldName) {
  try {
    parse("struct Point\nx = 2\ny\nx = 3\nend");
    FAIL() << "Ожидалась ошибка повторного имени поля";
  } catch (const std::invalid_argument& error) {
    EXPECT_STREQ(error.what(), "Повторное поле структуры: x");
  }
}

TEST(ParserTests, BindsFieldChainsBeforeArithmeticAndSupportsExpressionObjects) {
  const auto program = parse("print p.inner.x + 1\nprint make().x\nprint (p).y");
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* sum = dynamic_cast<const ast::Binary*>(print->forOutput.getRoot());
  ASSERT_NE(sum, nullptr);
  const auto* x = dynamic_cast<const ast::FieldAccess*>(sum->leftOperand());
  ASSERT_NE(x, nullptr);
  EXPECT_EQ(x->field, "x");
  const auto* inner = dynamic_cast<const ast::FieldAccess*>(x->object());
  ASSERT_NE(inner, nullptr);
  EXPECT_EQ(inner->field, "inner");
  const auto* p = dynamic_cast<const ast::Identifier*>(inner->object());
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->name, "p");
  const auto* callPrint = dynamic_cast<const ast::Print*>(program[1].get());
  ASSERT_NE(callPrint, nullptr);
  const auto* field = dynamic_cast<const ast::FieldAccess*>(callPrint->forOutput.getRoot());
  ASSERT_NE(field, nullptr);
  EXPECT_NE(dynamic_cast<const ast::Call*>(field->object()), nullptr);
  EXPECT_EQ(print->forOutput.size(), 5u);
}

TEST(ParserTests, ParsesFieldAssignmentSeparatelyFromVariableAssignment) {
  const auto program = parse("remember p.inner.x = q.y + 1\nremember a = p.x");
  const auto* assignment = dynamic_cast<const ast::FieldAssignment*>(program[0].get());
  ASSERT_NE(assignment, nullptr);
  const auto* target = dynamic_cast<const ast::FieldAccess*>(assignment->target.getRoot());
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->field, "x");
  EXPECT_NE(dynamic_cast<const ast::FieldAccess*>(target->object()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Binary*>(assignment->right.getRoot()), nullptr);
  EXPECT_NE(dynamic_cast<const ast::Remember*>(program[1].get()), nullptr);
}

TEST(ParserTests, RejectsIncompleteFieldAccessAndUnsupportedFieldUpdates) {
  for (const char* source : {"print p.", "print p..x", "print p.end", "remember p.x =",
      "remember p.x 2", "remember p.x += 1", "remember p.x++", "p.x += 1",
      "print p.x++", "remember make().x = 1", "print .5"}) {
    EXPECT_THROW(parse(source), std::invalid_argument) << source;
  }
}

TEST(ParserTests, DispatchesStructNodesToOverrides) {
  class StructVisitor : public RecordingVisitor {
  public:
    bool declaration = false;
    bool assignment = false;
    bool access = false;
    void visit(const ast::StructDeclaration&) override { declaration = true; }
    void visit(const ast::FieldAssignment&) override { assignment = true; }
    void visit(const ast::FieldAccess&) override { access = true; }
  } visitor;
  const auto program = parse("struct P\nx\nend\nremember p.x = 1\nprint p.x");
  program[0]->accept(visitor);
  program[1]->accept(visitor);
  const auto* print = dynamic_cast<const ast::Print*>(program[2].get());
  ASSERT_NE(print, nullptr);
  print->forOutput.getRoot()->accept(visitor);
  EXPECT_TRUE(visitor.declaration);
  EXPECT_TRUE(visitor.assignment);
  EXPECT_TRUE(visitor.access);
  RecordingVisitor recording;
  recording.visitChildren = true;
  program[0]->accept(recording);
  program[1]->accept(recording);
  print->forOutput.getRoot()->accept(recording);
  ast::Global global("p");
  global.accept(recording);
  const std::string expected[] = {"struct:P", "field assignment", "field:x",
      "identifier:p", "integer:1", "field:x", "identifier:p", "global:p"};
  ASSERT_EQ(recording.events.size(), 8u);
  for (std::size_t i = 0; i < recording.events.size(); ++i) {
    EXPECT_EQ(recording.events[i], expected[i]);
  }
}

TEST(ParserTests, StartsEachParseWithFreshCursorAfterSuccessAndFailure) {
  Parser parser;
  const auto tokens = Lexer::tokenize("print 7");
  ASSERT_EQ(parser.parse(tokens).size(), 1u);
  try {
    parser.parse(Lexer::tokenize("when 1\nprint 2"));
    FAIL() << "Ожидалась ошибка незакрытого блока";
  } catch (const std::invalid_argument& error) {
    EXPECT_EQ(std::string(error.what()), "Ожидался end для блока when");
  }
  const auto program = parser.parse(tokens);
  ASSERT_EQ(program.size(), 1u);
  const auto* print = dynamic_cast<const ast::Print*>(program[0].get());
  ASSERT_NE(print, nullptr);
  const auto* number = dynamic_cast<const ast::IntegerLiteral*>(print->forOutput.getRoot());
  ASSERT_NE(number, nullptr);
  EXPECT_EQ(number->lexeme, "7");
  EXPECT_EQ(parser.parseFile(Lexer::tokenize("")).statements.size(), 0u);
}

TEST(ParserTests, RequiresTokenWithoutMovingCursorAndPreservesDiagnostic) {
  const auto tokens = Lexer::tokenize("print 7");
  ParseContext context(tokens);
  EXPECT_EQ(&context.requireToken(1, TokenType::Number, "Ожидалось число"), &tokens[1]);
  for (const auto position : {std::size_t{0}, tokens.size()}) {
    try {
      static_cast<void>(context.requireToken(position, TokenType::Number, "Ожидалось число"));
      FAIL() << "Ожидалась ошибка типа или границы токенов";
    } catch (const std::invalid_argument& error) {
      EXPECT_EQ(std::string(error.what()), "Ожидалось число");
    }
  }
  EXPECT_EQ(context.position(), 0u);
}

TEST(ParserTests, ParsesOptionalStructFieldDefaults) {
  const auto program = parse("struct Point\nx = 2 + 3\ny\nend\nstruct Other\ny\nx\nend");
  ASSERT_EQ(program.size(), 2u);
  const auto* declaration = dynamic_cast<const ast::StructDeclaration*>(program[0].get());
  ASSERT_NE(declaration, nullptr);
  ASSERT_EQ(declaration->fields.size(), 2u);
  EXPECT_EQ(declaration->fields[0], "x");
  EXPECT_EQ(declaration->fields[1], "y");
  ASSERT_EQ(declaration->defaults.size(), 2u);
  EXPECT_NE(dynamic_cast<const ast::Binary*>(declaration->defaults[0].getRoot()), nullptr);
  EXPECT_EQ(declaration->defaults[1].getRoot(), nullptr);
}

TEST(ParserTests, VisitorTraversesArrayDeclarationIndexAssignmentAndAccess) {
  const auto program = parse("remember a[2] = {1}\na[0] = 3\nprint a[1]");
  RecordingVisitor visitor;
  visitor.visitChildren = true;
  for (std::size_t i = 0; i < program.size(); ++i) program[i]->accept(visitor);
  ASSERT_EQ(visitor.events.size(), 9u);
  EXPECT_EQ(visitor.events[0], "array:a");
  EXPECT_EQ(visitor.events[1], "integer:2");
  EXPECT_EQ(visitor.events[2], "integer:1");
  EXPECT_EQ(visitor.events[3], "index assignment:a");
  EXPECT_EQ(visitor.events[4], "integer:0");
  EXPECT_EQ(visitor.events[5], "integer:3");
  EXPECT_EQ(visitor.events[7], "index:a");
  EXPECT_EQ(visitor.events[8], "integer:1");
}
