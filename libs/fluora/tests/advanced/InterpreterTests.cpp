#include <gtest/gtest.h>

#include "fluora/runtime/environment.h"
#include "fluora/runtime/interpreter.h"
#include "fluora/runtime/runtimeError.h"
#include "fluora/runtime/modules/observer.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"

#include <iomanip>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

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

TEST(InterpreterTests, CalculatesIntegerRemainderWithTruncatingSignRules) {
  EXPECT_EQ(runProgram("print 17 % 5\nprint -17 % 5\nprint 17 % -5\nprint -17 % -5"),
            "2.0\n-2.0\n2.0\n-2.0\n");
}

TEST(InterpreterTests, EvaluatesPreparedSignedFractionInsideLoop) {
  EXPECT_EQ(runProgram("remember x = 1\nfor i in range(8)\n x += -0.125\nend\nprint x"),
            "0.0\n");
}

TEST(InterpreterTests, ReportsInvalidNumericLiteralOnlyWhenExecuted) {
  const std::string tooLarge(400, '9');
  const auto program = "when 1 == 0\nprint " + tooLarge + "\nend\nprint 1";
  EXPECT_EQ(runProgram(program), "1.0\n");
  const auto statements = parseProgram("print " + tooLarge);
  std::ostringstream output;
  try {
    Interpreter{}.execute(statements, output);
    FAIL() << "Ожидалась ошибка числового литерала";
  } catch (const std::invalid_argument& error) {
    EXPECT_EQ(std::string(error.what()), "Ошибка выполнения: некорректное число: " + tooLarge);
  }
}

TEST(InterpreterTests, RejectsRemainderByZero) {
  try {
    runProgram("print 7 % 0");
    FAIL() << "Ожидалась ошибка деления на ноль";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("деление на ноль"), std::string::npos);
  }
}



TEST(InterpreterTests, ExecutesSpecificationExample) {
  EXPECT_EQ(runProgram("remember x = 10\nremember y = (x + 2) * 3\nprint y\n"
                       "print y >= 30\nremember x = y / 2\nprint x"),
            "36.0\ntrue\n18.0\n");
}

TEST(InterpreterTests, ReturnsFromWhenWithoutExecutingFollowingStatements) {
  EXPECT_EQ(runProgram(
      "function abs(x):\n"
      "  when x < 0\n"
      "    return 0 - x\n"
      "    print \"unreachable\"\n"
      "  end\n"
      "  return x\n"
      "  print \"unreachable\"\n"
      "end\n"
      "print abs(0 - 5)\nprint abs(0)\nprint abs(3)\nprint \"done\""),
      "5.0\n0.0\n3.0\ndone\n");
}

TEST(InterpreterTests, ReturnsFromNestedBranchesWithoutFinalReturn) {
  EXPECT_EQ(runProgram(
      "function choose(x):\n"
      "  when x < 0\n"
      "    when x < 0 - 10\nreturn 1\notherwise\nreturn 2\nend\n"
      "    print \"unreachable\"\n"
      "  otherwise\nreturn 3\nend\n"
      "  print \"unreachable\"\nend\n"
      "print choose(0 - 20)\nprint choose(0 - 5)\nprint choose(1)"),
      "1.0\n2.0\n3.0\n");
}

TEST(InterpreterTests, ReturnsFromForBeforeNextIteration) {
  EXPECT_EQ(runProgram(
      "function first():\n"
      "  for i in range(3)\n"
      "    print i\n"
      "    when i == 0\nreturn i\nend\n"
      "  end\n"
      "  return 99\nend\n"
      "print first()"), "0.0\n0.0\n");
}

TEST(InterpreterTests, ReturnsFromRepeatBeforeRecheckingCondition) {
  EXPECT_EQ(runProgram(
      "function probe(x):\nprint x\nreturn x < 3\nend\n"
      "function first():\n"
      "  remember i = 0\n"
      "  while probe(i++) do\n"
      "    when i == 1\nreturn 7\nend\n"
      "  end\n"
      "  return 99\nend\n"
      "print first()"), "0.0\n7.0\n");
}

TEST(InterpreterTests, EvaluatesConditionalReturnExpressionOnce) {
  EXPECT_EQ(runProgram(
      "function first():\n"
      "  remember n = 0\n"
      "  when n == 0\nreturn ++n\nend\n"
      "  return 99\nend\n"
      "print first()"), "1.0\n");
}

TEST(InterpreterTests, PreservesAllValueTypesThroughConditionalReturn) {
  EXPECT_EQ(runProgram(
      "function identity(value):\nwhen 1 < 2\nreturn value\nend\nend\n"
      "print identity(2)\nprint identity(\"ready\")\nprint identity(2 < 3)"),
      "2.0\nready\ntrue\n");
}

TEST(InterpreterTests, IsolatesNestedAndRecursiveEarlyReturns) {
  EXPECT_EQ(runProgram(
      "function sum(n):\n"
      "  when n <= 0\nreturn 0\nend\n"
      "  return sum(n - 1) + n\nend\n"
      "function outer(n):\n"
      "  remember total = sum(n)\n"
      "  print \"continued\"\n"
      "  return total + 1\nend\n"
      "print outer(4)"), "continued\n11.0\n");
}

TEST(InterpreterTests, FinishesFunctionsWithAndWithoutEmptyReturn) {
  EXPECT_EQ(runProgram(
      "var value = 7\n"
      "function report(value): print(value) end\n"
      "function show(value):\n"
      "  var local = value\n"
      "  print(local)\n"
      "  return\n"
      "end\n"
      "print \"start\"\nreport(1)\nshow(2)\nprint value\nvar local = 3\nprint local"),
      "start\n1.0\n2.0\n7.0\n3.0\n");
}

TEST(InterpreterTests, DistinguishesStandaloneCallsFromReturnedCalls) {
  EXPECT_EQ(runProgram(
      "function square(x): x * x end\n"
      "function show(x): print(square(x)) end\n"
      "function report(x): show(x) end\n"
      "function result(x): return square(x) end\n"
      "report(3)\nprint result(4)"), "9.0\n16.0\n");
  EXPECT_THROW(runProgram("function f(): 1 end\nfunction g(): f() end\nprint g()"), std::invalid_argument);
}

TEST(InterpreterTests, RejectsMissingValueOnlyAfterExecutingTheCallOnce) {
  for (const char* body : {"print(1) end", "\nprint(1)\nreturn\nend"}) {
    const auto program = parseProgram(std::string("function report(): ") + body + "\nvar x = report()");
    std::ostringstream output;
    try {
      Interpreter{}.execute(program, output);
      FAIL() << body;
    } catch (const std::invalid_argument& error) {
      EXPECT_NE(std::string(error.what()).find("не вернула значение: report"), std::string::npos);
    }
    EXPECT_EQ(output.str(), "1.0\n");
  }
  EXPECT_THROW(runProgram("function f(): return end\nfunction g(x): x end\ng(f())"), std::invalid_argument);
}

TEST(InterpreterTests, KeepsLegacyFunctionResultUnlessBodyReturnsExplicitly) {
  const auto number = [](const std::string& text) {
    return ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral(text)));
  };
  Array<UniquePtr<ast::Statement>> body;
  body.push_back(UniquePtr<ast::Statement>(new ast::Print(number("2"))));
  auto program = parseProgram("function legacy(): 3 end\nprint legacy()");
  program[0] = UniquePtr<ast::Statement>(
      new ast::Function("legacy", {}, number("3"), std::move(body)));
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(program, output);
  auto* function = dynamic_cast<ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  function->body.push_back(UniquePtr<ast::Statement>(new ast::Return(number("4"))));
  interpreter.execute(program, output);
  EXPECT_EQ(output.str(), "2.0\n3.0\n2.0\n4.0\n");
}

TEST(InterpreterTests, ReportsReturnFailuresAndRestoresNextExecution) {
  const struct {
    const char* source;
    const char* message;
  } cases[] = {
    {"function missing(x):\nwhen x < 0\nreturn x\nend\nend\nprint missing(1)",
     "функция не вернула значение: missing"},
    {"function broken():\nprint 7\nreturn 1 / 0\nreturn 2\nend\nprint broken()",
     "деление на ноль"}
  };
  for (const auto& [source, message] : cases) {
    Interpreter interpreter;
    std::ostringstream output;
    try {
      interpreter.execute(parseProgram(source), output);
      ADD_FAILURE() << source;
    } catch (const std::invalid_argument& error) {
      EXPECT_NE(std::string(error.what()).find(message), std::string::npos);
      EXPECT_EQ(std::string(error.what()).find("Ошибка выполнения: "), 0u);
    }
    const auto before = output.str();
    EXPECT_EQ(before, std::string(message) == "деление на ноль" ? "7.0\n" : "");
    interpreter.execute(parseProgram("function good():\nreturn 3\nend\nprint good()"), output);
    EXPECT_EQ(output.str(), before + "3.0\n");
  }
}

TEST(InterpreterTests, RejectsInvalidReturnNodesInManuallyBuiltAst) {
  Interpreter interpreter;
  std::ostringstream output;
  Array<UniquePtr<ast::Statement>> outside;
  outside.push_back(UniquePtr<ast::Statement>(new ast::Return(
      ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1"))))));
  EXPECT_THROW(interpreter.execute(outside, output), std::invalid_argument);

  auto program = parseProgram("function invalid():\nreturn 1\nend\nprint invalid()");
  auto* function = dynamic_cast<ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  function->body[0] = UniquePtr<ast::Statement>(new ast::Return({}));
  EXPECT_THROW(interpreter.execute(program, output), std::invalid_argument);
  interpreter.execute(parseProgram("print 5"), output);
  EXPECT_EQ(output.str(), "5.0\n");
}

TEST(EnvironmentTests, IsolatesParametersAndLocalNamesAcrossFunctionCalls) {
  fluora::Environment environment;
  environment.assign("x", 9.0);
  environment.assign("global", 8.0);

  Array<std::string> parameters;
  parameters.push_back("x");
  Array<fluora::Environment::Value> arguments;
  arguments.push_back(2.0);

  const auto result = environment.withFunctionScope(parameters, arguments, [&] {
    EXPECT_EQ(std::get<double>(environment.lookup("x")), 2.0);
    EXPECT_EQ(std::get<double>(environment.lookup("global")), 8.0);
    environment.assign("x", 3.0);
    environment.assign("local", true);

    const auto nested = environment.withFunctionScope({}, {}, [&] {
      EXPECT_EQ(std::get<double>(environment.lookup("x")), 9.0);
      EXPECT_THROW(static_cast<void>(environment.lookup("local")), std::invalid_argument);
      environment.assign("x", 4.0);
      return environment.lookup("x");
    });
    EXPECT_EQ(std::get<double>(nested), 4.0);
    EXPECT_TRUE(std::get<bool>(environment.lookup("local")));
    return environment.lookup("x");
  });

  EXPECT_EQ(std::get<double>(result), 3.0);
  EXPECT_EQ(std::get<double>(environment.lookup("x")), 9.0);
  EXPECT_THROW(static_cast<void>(environment.lookup("local")), std::invalid_argument);
}

TEST(EnvironmentTests, FunctionSeesOnlyLoopVariablesCreatedInItsOwnFrame) {
  fluora::Environment environment;
  environment.withLoopVariable("callerCounter", [&](auto& callerCounter) {
    callerCounter = 4.0;
    const auto result = environment.withFunctionScope({}, {}, [&] {
      EXPECT_THROW(static_cast<void>(environment.lookup("callerCounter")), std::invalid_argument);
      environment.assign("callerCounter", 5.0);
      environment.withLoopVariable("callerCounter", [&](auto& functionCounter) {
        environment.assign("callerCounter", 6.0);
        EXPECT_EQ(std::get<double>(functionCounter), 6.0);
        EXPECT_EQ(std::get<double>(environment.lookup("callerCounter")), 6.0);
      });
      return environment.lookup("callerCounter");
    });
    EXPECT_EQ(std::get<double>(result), 5.0);
    EXPECT_EQ(std::get<double>(callerCounter), 4.0);
  });
}

TEST(EnvironmentTests, RestoresFunctionAndLoopScopesAfterException) {
  fluora::Environment environment;
  environment.withLoopVariable("i", [&](auto& counter) {
    counter = 7.0;
    EXPECT_THROW(environment.withFunctionScope({}, {}, [&]() -> fluora::Environment::Value {
      environment.assign("temporary", true);
      environment.withLoopVariable("j", [](auto&) {
        throw std::runtime_error("test");
      });
      return false;
    }), std::runtime_error);
    EXPECT_EQ(std::get<double>(environment.lookup("i")), 7.0);
    EXPECT_THROW(static_cast<void>(environment.lookup("j")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(environment.lookup("temporary")), std::invalid_argument);
  });
}

TEST(EnvironmentTests, RejectsMismatchedArgumentsBeforeEnteringFunctionScope) {
  fluora::Environment environment;
  Array<std::string> parameters;
  parameters.push_back("x");

  EXPECT_THROW(environment.withFunctionScope(parameters, {}, [] {
    ADD_FAILURE() << "Выполнено тело функции с неверным числом аргументов";
    return false;
  }), std::invalid_argument);
}

TEST(EnvironmentTests, LimitsFunctionDepthAndUnwindsAllFrames) {
  fluora::Environment environment;
  std::size_t entered = 0;
  const auto recurse = [&](const auto& self) -> fluora::Environment::Value {
    return environment.withFunctionScope({}, {}, [&] {
      ++entered;
      environment.assign("temporary", true);
      return self(self);
    });
  };

  EXPECT_THROW(recurse(recurse), std::invalid_argument);
  EXPECT_EQ(entered, 128u);
  EXPECT_THROW(static_cast<void>(environment.lookup("temporary")), std::invalid_argument);
  EXPECT_TRUE(std::get<bool>(environment.withFunctionScope({}, {}, [] { return true; })));
}

TEST(InterpreterTests, EvaluatesFunctionCallsInExpressionsAndPreservesValueTypes) {
  EXPECT_EQ(runProgram(
      "function subtract(a, b): a - b end\n"
      "function identity(value): value end\n"
      "function message(): \"ready\" end\n"
      "print subtract(identity(7), 3) * 2\n"
      "print identity(message())\n"
      "print identity(2 < 3)"), "8.0\nready\ntrue\n");
}

TEST(InterpreterTests, DiscardsOnlyStandaloneCallResultsAndKeepsSideEffects) {
  EXPECT_EQ(runProgram(
      "function report(value):\n"
      "  print value\n"
      "  return value * 2\n"
      "end\n"
      "function run(x):\n"
      "  report(x + 1)\n"
      "  return 0\n"
      "end\n"
      "run(4)\n"
      "print report(3)"), "5.0\n3.0\n6.0\n");
}

TEST(InterpreterTests, ResolvesFunctionBodiesOnCallWithIsolatedParameters) {
  EXPECT_EQ(runProgram(
      "function outer(x): read() + x end\n"
      "function read(): x end\n"
      "remember x = 9\n"
      "print outer(2)\n"
      "print x"), "11.0\n9.0\n");
}

TEST(InterpreterTests, EvaluatesRecursiveFactorialWithLocalVariables) {
  EXPECT_EQ(runProgram(
      "function factorial(n):\n"
      "  remember result = 1\n"
      "  when n > 1\n"
      "    remember result = n * factorial(n - 1)\n"
      "  end\n"
      "  return result\n"
      "end\n"
      "print factorial(0)\n"
      "print factorial(1)\n"
      "print factorial(5)"), "1.0\n1.0\n120.0\n");
}

TEST(InterpreterTests, KeepsMultilineFunctionAssignmentsLocal) {
  EXPECT_EQ(runProgram(
      "remember result = 99\n"
      "function increment(x):\n"
      "  remember result = x + 1\n"
      "  return result\n"
      "end\n"
      "for i in range(2)\n"
      "  print increment(i)\n"
      "end\n"
      "print result"), "1.0\n2.0\n99.0\n");
}



TEST(InterpreterTests, SkipsFunctionReturnAfterBodyErrorAndCanRunAgain) {
  Interpreter interpreter;
  std::ostringstream output;
  const auto program = parseProgram(
      "function f(x):\n"
      "  print x\n"
      "  remember local = 5\n"
      "  print 1 / 0\n"
      "  return local\n"
      "end\n"
      "print f(7)");
  EXPECT_THROW(interpreter.execute(program, output), std::invalid_argument);
  interpreter.execute(parseProgram("remember local = 2\nprint local"), output);
  EXPECT_EQ(output.str(), "7.0\n2.0\n");
}

TEST(InterpreterTests, EvaluatesCallArgumentsInCallerLoopScope) {
  EXPECT_EQ(runProgram(
      "function identity(x): x end\n"
      "for i in range(2)\n"
      "  print identity(i)\n"
      "end"), "0.0\n1.0\n");
  EXPECT_THROW(runProgram(
      "function read(): i end\n"
      "for i in range(1)\n"
      "  print read()\n"
      "end"), std::invalid_argument);
}

TEST(InterpreterTests, ReportsFunctionErrorsAndEvaluatesArgumentsLeftToRight) {
  const struct {
    const char* source;
    const char* expected;
  } cases[] = {
    {"missing()", "неизвестная функция: missing"},
    {"function id(x): x end\nid()", "неверное число аргументов: id"},
    {"print later(1 / 0)\nfunction later(x): x end", "неизвестная функция: later"},
    {"function id(x): x end\nprint id(1 / 0, 2)", "неверное число аргументов: id"},
    {"function id(x): x end\nprint id()", "неверное число аргументов: id"},
    {"function f(): 1 end\nfunction f(): 2 end", "повторное объявление функции: f"},
    {"function f(x, y): x end\nprint f(leftMissing, rightMissing)", "неизвестная переменная: leftMissing"},
    {"function f(): return f() end\nprint f()", "превышена глубина вызовов функций"}
  };
  for (const auto& [source, expected] : cases) {
    try {
      runProgram(source);
      ADD_FAILURE() << source;
    } catch (const std::invalid_argument& error) {
      EXPECT_EQ(error.what(), std::string("Ошибка выполнения: ") + expected);
    }
  }
}

TEST(InterpreterTests, ClearsFunctionDeclarationsAfterSuccessAndFailure) {
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parseProgram("function f(): 1 end"), output);
  EXPECT_THROW(interpreter.execute(parseProgram("print f()"), output), std::invalid_argument);

  EXPECT_THROW(interpreter.execute(parseProgram(
      "function f(x): x / 0 end\nprint f(2)"), output), std::invalid_argument);
  EXPECT_THROW(interpreter.execute(parseProgram("print f()"), output), std::invalid_argument);
  interpreter.execute(parseProgram("function f(x): x end\nprint f(7)"), output);
  EXPECT_EQ(output.str(), "7.0\n");
}

TEST(InterpreterTests, EvaluatesNestedExpressionsWithPrecedenceAndAssociativity) {
  EXPECT_EQ(runProgram("print 2 + 3 * 4\nprint (2 + 3) * 4\nprint 10 - 3 - 2\n"
                       "print 20 / 5 / 2\nprint (1 + 2) * (3 + 4)"),
            "14.0\n20.0\n5.0\n2.0\n21.0\n");
}



TEST(InterpreterTests, AppliesPrefixAndPostfixUpdatesAndReturnsTheCorrectValue) {
  EXPECT_EQ(runProgram(
      "remember x = 2.5\n"
      "print ++x\n"
      "print x++ * 2\n"
      "print --x\n"
      "print x--\n"
      "print x\n"
      "--x\n"
      "x++\n"
      "print x"), "3.5\n7.0\n3.5\n3.5\n2.5\n2.5\n");
}

TEST(InterpreterTests, CompoundAssignmentReadsOldValueAndEvaluatesItsRightSideOnce) {
  EXPECT_EQ(runProgram(
      "remember x = 2.5\n"
      "remember y = 1\n"
      "x += y++ + 0.25\n"
      "print y\n"
      "x -= x++\n"
      "print x"), "2.0\n0.0\n");
}

TEST(InterpreterTests, AccumulatesIndexedProductsAndPreservesTracing) {
  constexpr auto source =
      "remember x = 1\n"
      "remember a[2] = {2, 3}\n"
      "remember b[2] = {5, 7}\n"
      "remember i = 0\n"
      "remember j = 1\n"
      "x += a[i] * b[j]\n"
      "x -= a[j] * b[i]\n"
      "print x";
  EXPECT_EQ(runProgram(source), "0.0\n");

  struct Trace : Interpreter::Observer {
    std::ostringstream values;
    void enterStatement(const ast::Statement&) override {}
    void enterExpression(const ast::Expr&) override {}
    void leaveCall(const Value* value) override {
      if (value) if (const auto* number = std::get_if<double>(value)) values << *number << ' ';
    }
  } trace;
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parseProgram(source), output, &trace);
  EXPECT_EQ(output.str(), "0.0\n");
  EXPECT_EQ(trace.values.str(), "1 2 2 3 2 5 7 0 1 0 2 1 7 14 1 3 0 5 15 0 ");
}

TEST(InterpreterTests, AccumulatesProductsOfLocalValuesAndArrayElements) {
  EXPECT_EQ(runProgram(
      "remember x = 1\n"
      "remember a[1] = {2}\n"
      "remember i = 0\n"
      "remember factor = 4\n"
      "x += a[i] * factor\n"
      "x += factor * a[i]\n"
      "x += factor * factor\n"
      "x += factor\n"
      "print x"), "37.0\n");
}

TEST(InterpreterTests, AccumulatesIndexedProductsWithSideEffectsInOrder) {
  EXPECT_EQ(runProgram(
      "remember x = 0\n"
      "remember a[2] = {2, 3}\n"
      "remember i = 0\n"
      "x += a[i++] * a[i++]\n"
      "print x\n"
      "print i"), "6.0\n2.0\n");
}

TEST(InterpreterTests, AccumulatorPreservesIndexedProductErrorsAndTheirOrder) {
  constexpr auto setup =
      "remember x = 0\n"
      "remember a[1] = {\"text\"}\n"
      "remember b[1] = {5}\n"
      "remember i = 0\n"
      "remember pastEnd = 1\n"
      "remember invalid = 0.5\n";
  const auto errorFor = [&](const char* right) -> std::string {
    try {
      runProgram(std::string(setup) + right);
    } catch (const std::invalid_argument& error) {
      return error.what();
    }
    ADD_FAILURE() << "Ожидалась ошибка для " << right;
    return {};
  };
  EXPECT_EQ(errorFor("x += a[i] * b[i]"), "Ошибка выполнения: оператор ожидает два числа");
  EXPECT_EQ(errorFor("x += a[i] * b[pastEnd]"), "Ошибка выполнения: индекс вне массива");
  EXPECT_EQ(errorFor("x += a[invalid] * b[pastEnd]"),
            "Ошибка выполнения: неверный размер или индекс массива");
}

TEST(InterpreterTests, UsesExistingFunctionScopeRulesForNumericUpdates) {
  EXPECT_EQ(runProgram(
      "remember x = 4.5\n"
      "function update():\n"
      "  x += 0.5\n"
      "  return --x\n"
      "end\n"
      "print update()\n"
      "print x"), "4.0\n4.5\n");
}

TEST(InterpreterTests, RejectsMissingOrNonNumericVariablesAndOperandsForUpdates) {
  for (const char* source : {"++x", "x += 1", "remember x = \"text\"\nx--",
                             "remember x = 1 < 2\nx -= 1", "remember x = 1\nx += \"text\""}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
}

TEST(InterpreterTests, SupportsAllNumericOperators) {
  EXPECT_EQ(runProgram("print 7 + 2\nprint 7 - 2\nprint 7 * 2\nprint 7 / 2\n"
                       "print 2 < 3\nprint 3 <= 3\nprint 4 > 3\nprint 3 >= 3\n"
                       "print 2 == 2\nprint 2 != 3\nprint 3 < 2\nprint 2 == 3"),
            "9.0\n5.0\n14.0\n3.5\ntrue\ntrue\ntrue\ntrue\ntrue\ntrue\nfalse\nfalse\n");
}

TEST(InterpreterTests, StoresReplacesAndChangesVariableTypes) {
  EXPECT_EQ(runProgram("remember x = 1\nremember x = x + 1\nprint x\n"
                       "remember x = x > 0\nprint x\nremember x = \"text\"\nprint x"),
            "2.0\ntrue\ntext\n");
}

TEST(InterpreterTests, WhenEvaluatesOnlyTheSelectedBranch) {
  EXPECT_EQ(runProgram(
      "remember flag = 1 < 2\n"
      "when flag\n"
      "  remember flag = 1 > 2\n"
      "  print 1\n"
      "otherwise\n"
      "  print missing\n"
      "end\n"
      "when flag\n"
      "  print missing\n"
      "otherwise\n"
      "  print 2\n"
      "end\n"
      "when flag\n"
      "  print missing\n"
      "end"), "1.0\n2.0\n");
}



TEST(InterpreterTests, ForWithNonPositiveRangeSkipsBodyAndPreservesLoopVariable) {
  EXPECT_EQ(runProgram("remember i = 7\n"
                       "for i in range(0)\nprint missing\nend\n"
                       "for i in range(0 - 2)\nprint missing\nend\n"
                       "print i"), "7.0\n");
  EXPECT_THROW(runProgram("for i in range(0)\nend\nprint i"), std::invalid_argument);
}

TEST(InterpreterTests, ForRejectsInvalidRangeStopsBeforeExecutingTheBody) {
  for (const auto* stop : {"\"text\"", "1 < 2", "3 / 2", "9007199254740994"}) {
    const std::string source = std::string("for i in range(") + stop + ")\nprint 1\nend";
    Interpreter interpreter;
    std::ostringstream output;
    EXPECT_THROW(interpreter.execute(parseProgram(source), output), std::invalid_argument) << source;
    EXPECT_TRUE(output.str().empty()) << source;
  }
}

TEST(InterpreterTests, ForEvaluatesRangeOnceAndSharesLoopVariableWithNestedWhen) {
  EXPECT_EQ(runProgram(
      "remember limit = 3\n"
      "for i in range(limit)\n"
      "  when i == 1\n"
      "    print \"середина\"\n"
      "  otherwise\n"
      "    print i\n"
      "  end\n"
      "  remember limit = 0\n"
      "end"), "0.0\nсередина\n2.0\n");
}

TEST(InterpreterTests, NestedForWithSameNameRestoresOuterCounter) {
  EXPECT_EQ(runProgram(
      "for i in range(2)\n"
      "  for i in range(i + 2)\n"
      "    print i\n"
      "  end\n"
      "  print i\n"
      "end"), "0.0\n1.0\n0.0\n0.0\n1.0\n2.0\n1.0\n");
}

TEST(InterpreterTests, ForRestoresPreviousValueAfterShadowing) {
  EXPECT_EQ(runProgram(
      "remember i = \"до цикла\"\n"
      "for i in range(2)\n"
      "  print i\n"
      "  remember i = i + 10\n"
      "  print i\n"
      "end\n"
      "print i"), "0.0\n10.0\n1.0\n11.0\nдо цикла\n");
}

TEST(InterpreterTests, RememberInNestedForUpdatesTheVisibleCounterAndCreatesGlobalNames) {
  EXPECT_EQ(runProgram(
      "for i in range(1)\n"
      "  for j in range(1)\n"
      "    remember i = i + 5\n"
      "    remember total = i + j\n"
      "  end\n"
      "  print i\n"
      "end\n"
      "print total"), "5.0\n5.0\n");
}

TEST(InterpreterTests, ForCounterWithoutPreviousValueIsUnknownAfterEnd) {
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parseProgram(
      "for i in range(1)\nprint i\nend\nprint i"), output), std::invalid_argument);
  EXPECT_EQ(output.str(), "0.0\n");
}

TEST(InterpreterTests, ClearsNestedForScopesAfterAnError) {
  Interpreter interpreter;
  std::ostringstream failed;
  EXPECT_THROW(interpreter.execute(parseProgram(
      "for i in range(2)\n"
      "  for j in range(2)\n"
      "    print i + j\n"
      "    print missing\n"
      "  end\n"
      "end"), failed), std::invalid_argument);
  EXPECT_EQ(failed.str(), "0.0\n");

  std::ostringstream output;
  interpreter.execute(parseProgram(
      "remember i = 10\nremember j = 20\n"
      "for i in range(1)\nprint i + j\nend\nprint i\nprint j"), output);
  EXPECT_EQ(output.str(), "20.0\n10.0\n20.0\n");
}

TEST(InterpreterTests, BalancesObserverEventsAndCleansScopesAfterEarlyReturn) {
  struct RecordingObserver : Interpreter::Observer {
    int depth = 0;
    int entered = 0;
    int left = 0;
    int prints = 0;
    bool balanced = true;

    void enterStatement(const ast::Statement& node) override {
      ++depth;
      ++entered;
      if (dynamic_cast<const ast::Print*>(&node)) ++prints;
    }
    void enterExpression(const ast::Expr&) override {
      ++depth;
      ++entered;
    }
    void leaveCall(const Interpreter::Value*) override {
      if (depth <= 0) balanced = false;
      --depth;
      ++left;
    }
  } observer;

  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parseProgram(
      "remember i = 42\n"
      "function first():\n"
      "  remember local = 9\n"
      "  for i in range(2)\n"
      "    when i == 0\nreturn i + local\nend\n"
      "    print \"unreachable\"\n"
      "  end\n"
      "  print \"unreachable\"\nend\n"
      "print first()\nprint i"), output, &observer);
  EXPECT_EQ(output.str(), "9.0\n42.0\n");
  EXPECT_TRUE(observer.balanced);
  EXPECT_EQ(observer.depth, 0);
  EXPECT_EQ(observer.entered, observer.left);
  EXPECT_EQ(observer.prints, 2);

  const int entered = observer.entered;
  EXPECT_THROW(interpreter.execute(parseProgram("print local"), output), std::invalid_argument);
  interpreter.execute(parseProgram("print 5"), output);
  EXPECT_EQ(output.str(), "9.0\n42.0\n5.0\n");
  EXPECT_EQ(observer.entered, entered);
}

TEST(InterpreterTests, ReportsObserverEventsInOrderAcrossForScope) {
  static_assert(std::is_same_v<Interpreter::Observer, fluora::RuntimeObserver>);
  struct RecordingObserver : fluora::RuntimeObserver {
    std::ostringstream events;

    void enterStatement(const ast::Statement&) override { events << "statement\n"; }
    void enterExpression(const ast::Expr&) override { events << "expression\n"; }
    void leaveCall(const Value* value) override {
      if (value) events << "value " << std::get<double>(*value) << '\n';
      else events << "end statement\n";
    }
  };

  Interpreter interpreter;
  RecordingObserver observer;
  std::ostringstream output;
  interpreter.execute(parseProgram(
      "remember i = 1\n"
      "for i in range(i)\n"
      "  print i + 2\n"
      "end\n"
      "print i"), output, &observer);

  EXPECT_EQ(output.str(), "2.0\n1.0\n");
  EXPECT_EQ(observer.events.str(),
            "statement\nexpression\nvalue 1\nend statement\n"
            "statement\nexpression\nvalue 1\n"
            "statement\nexpression\nexpression\nvalue 0\nexpression\nvalue 2\nvalue 2\nend statement\n"
            "end statement\n"
            "statement\nexpression\nvalue 1\nend statement\n");
}

TEST(InterpreterTests, LeavesFailedExpressionsBeforeTheirEnclosingCalls) {
  struct RecordingObserver : fluora::RuntimeObserver {
    std::string events;

    void enterStatement(const ast::Statement&) override { events += 'S'; }
    void enterExpression(const ast::Expr&) override { events += 'E'; }
    void leaveCall(const Value* value) override { events += value ? 'V' : '-'; }
  } observer;

  Interpreter interpreter;
  std::ostringstream failed;
  EXPECT_THROW(interpreter.execute(parseProgram("print 1 + missing"), failed, &observer),
               std::invalid_argument);
  EXPECT_EQ(observer.events, "SEEVE---");
  EXPECT_TRUE(failed.str().empty());
}

TEST(InterpreterTests, CanRunAgainAfterObserverThrows) {
  struct ThrowingObserver : fluora::RuntimeObserver {
    void enterStatement(const ast::Statement&) override {}
    void enterExpression(const ast::Expr&) override {}
    void leaveCall(const Value* value) override {
      if (value) throw std::runtime_error("observer");
      ++emptyReturns;
    }

    int emptyReturns = 0;
  };

  Interpreter interpreter;
  const auto program = parseProgram("print 3");
  {
    ThrowingObserver observer;
    std::ostringstream failed;
    EXPECT_THROW(interpreter.execute(program, failed, &observer), std::runtime_error);
    EXPECT_EQ(observer.emptyReturns, 1);
    EXPECT_TRUE(failed.str().empty());
  }
  std::ostringstream output;
  interpreter.execute(program, output);
  EXPECT_EQ(output.str(), "3.0\n");
}

TEST(InterpreterTests, NestedBlocksShareVariablesAndRepeatWhileChecksEachIteration) {
  EXPECT_EQ(runProgram(
      "remember n = 0\n"
      "when n == 0\n"
      "  while n < 3 do\n"
      "    when n == 1\n"
      "      remember label = \"середина\"\n"
      "    otherwise\n"
      "      print n\n"
      "    end\n"
      "    remember n = n + 1\n"
      "  end\n"
      "end\n"
      "print n\n"
      "print label"), "0.0\n2.0\n3.0\nсередина\n");
}

TEST(InterpreterTests, SkippedBlocksDoNotCreateVariables) {
  EXPECT_THROW(runProgram("when 1 > 2\nremember hidden = 1\nend\nprint hidden"),
               std::invalid_argument);
}

TEST(InterpreterTests, RequiresBooleanConditionsInWhenAndRepeatWhile) {
  for (const auto* instruction : {"when", "while"}) {
    for (const auto* condition : {"1", "\"text\""}) {
      const std::string source = std::string(instruction) + " " + condition +
                                 (std::string(instruction) == "while" ? " do" : "") + "\nprint 1\nend";
      Interpreter interpreter;
      std::ostringstream output;
      try {
        interpreter.execute(parseProgram(source), output);
        ADD_FAILURE() << source;
      } catch (const std::invalid_argument& error) {
        EXPECT_EQ(error.what(), std::string("Ошибка выполнения: условие ") + instruction +
                                " должно быть логическим");
      }
      EXPECT_TRUE(output.str().empty());
    }
  }
}

TEST(InterpreterTests, RepeatWhileStopsOnAnErrorInANestedBranch) {
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parseProgram(
      "remember n = 0\n"
      "while n < 2 do\n"
      "  print n\n"
      "  remember n = n + 1\n"
      "  when n == 1\n"
      "    print missing\n"
      "  end\n"
      "end\n"
      "print 9"), output), std::invalid_argument);
  EXPECT_EQ(output.str(), "0.0\n");
}







TEST(InterpreterTests, RejectsNonNumericOperandsWithoutImplicitConversions) {
  for (const auto* source : {"print \"a\" == \"a\"",
      "print (1 < 2) + 1", "print 1 == (1 < 2)", "print 1 < 2 < 3"}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
}



TEST(InterpreterTests, PreservesEarlierOutputAndStopsOnFirstError) {
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parseProgram("print 1\nprint missing\nprint 2"), output),
               std::invalid_argument);
  EXPECT_EQ(output.str(), "1.0\n");
}

TEST(InterpreterTests, EvaluatesLeftOperandBeforeRightOperand) {
  try {
    runProgram("print leftMissing + rightMissing");
    EXPECT_TRUE(false);
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("leftMissing"), std::string::npos);
  }
}

TEST(InterpreterTests, RepeatedExecutionsStartWithEmptyVariables) {
  Interpreter interpreter;
  std::ostringstream first;
  interpreter.execute(parseProgram("remember x = 1\nprint x"), first);
  EXPECT_EQ(first.str(), "1.0\n");
  std::ostringstream second;
  EXPECT_THROW(interpreter.execute(parseProgram("print x"), second), std::invalid_argument);
  EXPECT_EQ(second.str(), "");
  interpreter.execute(parseProgram("print 2"), second);
  EXPECT_EQ(second.str(), "2.0\n");
  EXPECT_EQ(first.str(), "1.0\n");
}

TEST(InterpreterTests, CanReuseInterpreterAfterExecutionError) {
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parseProgram("remember x = 1\nprint 1 / 0"), output),
               std::invalid_argument);
  EXPECT_THROW(interpreter.execute(parseProgram("print x"), output), std::invalid_argument);
  interpreter.execute(parseProgram("remember y = 3\nprint y"), output);
  EXPECT_EQ(output.str(), "3.0\n");
}

TEST(InterpreterTests, StoresManyVariablesInTree) {
  std::string source;
  std::string expected;
  for (int i = 0; i < 100; ++i) {
    source += "remember var" + std::to_string(i) + " = " + std::to_string(i) + "\n";
  }
  for (int i = 0; i < 100; ++i) {
    source += "print var" + std::to_string(i) + "\n";
    expected += std::to_string(i) + ".0\n";
  }
  EXPECT_EQ(runProgram(source), expected);
}

TEST(InterpreterTests, OutputIgnoresLocaleAndFormattingFlags) {
  struct CommaPunctuation : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
  };
  Interpreter interpreter;
  std::ostringstream output;
  output.imbue(std::locale(std::locale::classic(), new CommaPunctuation));
  output << std::fixed << std::setprecision(1) << std::setw(10);
  const auto flags = output.flags();
  interpreter.execute(parseProgram("print 1 / 8\nprint 2\nprint 1 < 2"), output);
  EXPECT_EQ(output.str(), "0.125\n2.0\ntrue\n");
  EXPECT_EQ(output.flags(), flags);
  EXPECT_EQ(output.precision(), 1);
  EXPECT_EQ(output.width(), 10);
}

TEST(InterpreterTests, DetectsOutputFailureAndReleasesOutputReference) {
  Interpreter interpreter;
  const auto program = parseProgram("print 1");
  {
    std::ostringstream broken;
    broken.setstate(std::ios::badbit);
    EXPECT_THROW(interpreter.execute(program, broken), std::runtime_error);
  }
  std::ostringstream working;
  interpreter.execute(program, working);
  EXPECT_EQ(working.str(), "1.0\n");
}

TEST(InterpreterTests, RejectsInvalidManuallyBuiltAst) {
  Interpreter interpreter;
  std::ostringstream output;
  Array<UniquePtr<ast::Statement>> missing;
  missing.push_back(UniquePtr<ast::Statement>{});
  EXPECT_THROW(interpreter.execute(missing, output), std::invalid_argument);
  Array<UniquePtr<ast::Statement>> unsupported;
  auto unsupportedTree = ast::ExpressionTree::makeBinary(TokenType::Equals,
      ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1"))),
      ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("2"))));
  unsupported.push_back(UniquePtr<ast::Statement>(new ast::Print(std::move(unsupportedTree))));
  EXPECT_THROW(interpreter.execute(unsupported, output), std::invalid_argument);
  const auto expectInvalidLiteral = [&](UniquePtr<ast::Expr> literal) {
    Array<UniquePtr<ast::Statement>> program;
    program.push_back(UniquePtr<ast::Statement>(
        new ast::Print(ast::ExpressionTree::makeLeaf(std::move(literal)))));
    EXPECT_THROW(interpreter.execute(program, output), std::invalid_argument);
  };
  expectInvalidLiteral(UniquePtr<ast::Expr>(new ast::NumberLiteral("12bad")));
  expectInvalidLiteral(UniquePtr<ast::Expr>(new ast::StringLiteral("text")));
}

TEST(InterpreterTests, DoesNotReusePreviousValueWhenExpressionProducesNoResult) {
  struct EmptyExpression : ast::Expr {
    void accept(ast::ExprVisitor&) const override {}
  };
  Array<UniquePtr<ast::Statement>> program;
  auto first = ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("1")));
  auto second = ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new EmptyExpression));
  program.push_back(UniquePtr<ast::Statement>(new ast::Print(std::move(first))));
  program.push_back(UniquePtr<ast::Statement>(new ast::Print(std::move(second))));
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(program, output), std::logic_error);
  EXPECT_EQ(output.str(), "1.0\n");
}

TEST(InterpreterTests, FormatsSmallFractionsLargeNumbersAndNegativeZero) {
  EXPECT_EQ(runProgram("print 1 / 10\nprint 100000000000000000000\nprint 0 / (0 - 1)"),
            "0.1\n1.0e+20\n-0.0\n");
  EXPECT_THROW(runProgram("print " + std::string(400, '9')), std::invalid_argument);
}

TEST(InterpreterTests, EvaluatesSignedNumbersAndBinaryArithmetic) {
  EXPECT_EQ(runProgram("remember x = -2.5\nprint -5\nprint x\nprint 0 - x\n"
                       "print -2 * -3\nprint 2 - -3\nprint 2+-3\n"
                       "print -0\nprint -0.0\nprint -0.5 < 0"),
            "-5.0\n-2.5\n2.5\n6.0\n5.0\n-1.0\n-0.0\n-0.0\ntrue\n");
}

TEST(InterpreterTests, PreservesUpdatesAlongsideSignedLiterals) {
  EXPECT_EQ(runProgram("remember x = -2\nprint x++\nprint x\nprint ++x\nprint --x\n"
                       "function identity(n): n end\nprint identity(-3)"),
            "-2.0\n-1.0\n0.0\n-1.0\n-3.0\n");
}



TEST(InterpreterTests, AcceptsNegativeFunctionArgumentsAndLoopBounds) {
  EXPECT_EQ(runProgram("function identity(x): x end\nprint identity(-3.5)\n"
                       "for i in range(-3)\nprint 123\nend\nprint identity(-2)"),
            "-3.5\n-2.0\n");
}

TEST(InterpreterTests, ConcatenatesStringsWithEveryValueType) {
  EXPECT_EQ(runProgram(
      "remember text = \"Ответ: \"\nremember number = 42\nremember flag = 1 < 2\n"
      "print text + number\nprint number + text\n"
      "print text + flag\nprint flag + text\n"
      "print \"a\" + \"b\"\nprint \"\" + \"\"\n"
      "print \"x\" + (2 < 1)\nprint (2 < 1) + \"x\""),
      "Ответ: 42.0\n42.0Ответ: \nОтвет: true\ntrueОтвет: \nab\n\nxfalse\nfalsex\n");
}

TEST(InterpreterTests, ConcatenationPreservesGroupingAndEvaluationOrder) {
  EXPECT_EQ(runProgram(
      "function identity(x): x end\n"
      "print \"x\" + 1 + 2\nprint 1 + 2 + \"x\"\n"
      "print \"x\" + (1 + 2)\nprint \"x\" + 2 * 3\n"
      "print identity(\"x\") + identity(0.25)\n"
      "remember n = 0\nprint \"\" + n++ + n++"),
      "x1.02.0\n3.0x\nx3.0\nx6.0\nx0.25\n0.01.0\n");
}

TEST(InterpreterTests, ConcatenationUsesPrintNumberFormatting) {
  for (const auto* expression : {"42", "0.125", "-0.0", "1000000000000000000000"}) {
    EXPECT_EQ(runProgram(std::string("print \"\" + (") + expression + ")"),
              runProgram(std::string("print ") + expression));
  }
}

TEST(InterpreterTests, AdditionKeepsNumericSumAndRejectsBooleansWithoutStrings) {
  EXPECT_EQ(runProgram("print 1 + 2\nprint 0.25 + 0.5"), "3.0\n0.75\n");
  for (const auto* source : {"print (1 < 2) + 1", "print 1 + (1 < 2)",
                             "print (1 < 2) + (2 < 3)"}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
}

TEST(InterpreterTests, ConcatenationDoesNotConvertOtherOperatorsOrCompoundAssignments) {
  for (const auto* source : {
      "print \"x\" - 1", "print \"x\" * 2", "print \"x\" / 2", "print \"x\" % 2",
      "print \"x\" < 2", "print \"x\" <= 2", "print \"x\" > 2", "print \"x\" >= 2",
      "print \"x\" == \"x\"", "print \"x\" != \"y\"",
      "remember x = \"x\"\nx += 1",
      "remember x = 1\nx += \"x\"",
      "remember x = 1\nx -= \"x\""}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
  EXPECT_EQ(runProgram("remember x = 2\nx += 3\nx -= 1\nprint x"), "4.0\n");
}

TEST(InterpreterTests, FailedConcatenationPreservesOnlyCompletedPrints) {
  for (const auto* expression : {"\"prefix\" + missing", "\"prefix\" + (1 / 0)",
                                 "(1 < 2) + 1 + \"suffix\""}) {
    Interpreter interpreter;
    std::ostringstream output;
    EXPECT_THROW(interpreter.execute(
        parseProgram(std::string("print \"before\"\nprint ") + expression), output),
        std::invalid_argument);
    EXPECT_EQ(output.str(), "before\n");
  }
}

namespace {
std::string runWithInput(const std::string& source, const std::string& text) {
  Interpreter interpreter;
  std::istringstream input(text);
  std::ostringstream output;
  interpreter.execute(parseProgram(source), input, output);
  return output.str();
}

class IoFiles : public testing::Test {
protected:
  std::filesystem::path directory;
  std::filesystem::path original;
  void SetUp() override {
    original = std::filesystem::current_path();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    directory = std::filesystem::temp_directory_path() / ("fluora-io-" + std::to_string(stamp));
    ASSERT_TRUE(std::filesystem::create_directory(directory));
  }
  void TearDown() override {
    std::filesystem::current_path(original);
    std::filesystem::remove_all(directory);
  }
  std::string quotedPath(const std::string& name) const {
    return "\"" + (directory / name).string() + "\"";
  }
};
}

TEST(InterpreterTests, ReadsLinesAndNumbersWithoutChangingPrint) {
  EXPECT_EQ(runWithInput("print readLine()\nprint readLine()\nprint readNumber()\nprint 7",
                         "hello\r\n\n  -1.25e2  \n"), "hello\n\n-125.0\n7.0\n");
  EXPECT_EQ(runWithInput("print readLine()", "last"), "last\n");
  EXPECT_EQ(runWithInput("print readLine()", "last\r"), "last\r\n");
  EXPECT_EQ(runWithInput("print readNumber()", "+2.5"), "2.5\n");
}

TEST(InterpreterTests, RejectsInvalidConsoleInputAndMissingStream) {
  for (const char* text : {"", "\n", " \t\n", "12x\n", "12 3\n", "nan\n", "1e999\n"}) {
    EXPECT_THROW(runWithInput("print readNumber()", text), std::runtime_error) << text;
  }
  EXPECT_THROW(runWithInput("print readLine()", ""), std::runtime_error);
  EXPECT_THROW(runProgram("print readLine()"), std::runtime_error);
  Interpreter interpreter;
  std::istringstream broken;
  broken.setstate(std::ios::badbit);
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parseProgram("print readLine()"), broken, output), std::runtime_error);
}

TEST(InterpreterTests, ClearsInputReferenceAfterFailureAndSuccess) {
  Interpreter interpreter;
  {
    std::istringstream input("bad\n");
    std::ostringstream output;
    EXPECT_THROW(interpreter.execute(parseProgram("print readNumber()"), input, output),
                 std::runtime_error);
    EXPECT_TRUE(output.str().empty());
  }
  {
    std::istringstream input("ok\nremaining\n");
    std::ostringstream output;
    interpreter.execute(parseProgram("print readLine()"), input, output);
    EXPECT_EQ(output.str(), "ok\n");
    std::string remaining;
    EXPECT_TRUE(std::getline(input, remaining));
    EXPECT_EQ(remaining, "remaining");
  }
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(parseProgram("print readLine()"), output), std::runtime_error);
  interpreter.execute(parseProgram("print 1"), output);
  EXPECT_EQ(output.str(), "1.0\n");
}

TEST(InterpreterTests, RejectsIoArityAndArgumentTypes) {
  for (const char* source : {"print readLine(1)", "print readNumber(1)", "print readText()",
                             "print readText(1)", "print readText(1, 2)", "writeText()",
                             "writeText(1, 2)", "writeText(\"x\", 2)", "writeText(1, \"x\")",
                             "writeText(\"x\")"}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
}

TEST_F(IoFiles, ReadsCompleteAndEmptyFiles) {
  const std::string content = "first\r\nsecond\nlast";
  { std::ofstream file(directory / "input text", std::ios::binary); file << content; }
  { std::ofstream file(directory / "empty"); }
  EXPECT_EQ(runProgram("print readText(" + quotedPath("input text") + ")"), content + "\n");
  EXPECT_EQ(runProgram("print readText(" + quotedPath("empty") + ")"), "\n");
}

TEST_F(IoFiles, CreatesOverwritesAndTruncatesFilesWithoutNewline) {
  const auto path = quotedPath("output text");
  EXPECT_EQ(runProgram("writeText(" + path + ", \"long text\")"), "");
  EXPECT_EQ(runProgram("print readText(" + path + ")"), "long text\n");
  runProgram("writeText(" + path + ", \"short\")");
  { std::ifstream file(directory / "output text", std::ios::binary);
    std::ostringstream text; text << file.rdbuf(); EXPECT_EQ(text.str(), "short"); }
  runProgram("writeText(" + path + ", \"\")");
  EXPECT_EQ(std::filesystem::file_size(directory / "output text"), 0u);
}

TEST_F(IoFiles, ReportsOperationAndPathOnFileFailure) {
  for (const std::string operation : {"readText", "writeText"}) {
    const auto missing = (directory / "missing" / "file").string();
    const auto source = operation == "readText" ? "print readText(\"" + missing + "\")"
                                               : "writeText(\"" + missing + "\", \"x\")";
    try {
      runProgram(source);
      FAIL() << "Ожидалась ошибка файла";
    } catch (const std::runtime_error& error) {
      EXPECT_NE(std::string(error.what()).find(operation), std::string::npos);
      EXPECT_NE(std::string(error.what()).find(missing), std::string::npos);
    }
  }
  EXPECT_THROW(runProgram("print readText(" + quotedPath("") + ")"), std::runtime_error);
}

TEST_F(IoFiles, ResolvesRelativePathsFromProcessDirectory) {
  { std::ofstream file(directory / "relative"); file << "relative content"; }
  std::filesystem::current_path(directory);
  EXPECT_EQ(runProgram("print readText(\"relative\")"), "relative content\n");
  runProgram("writeText(\"result\", \"saved\")");
  EXPECT_TRUE(std::filesystem::exists(directory / "result"));
}

TEST(InterpreterTests, CreatesStructsAndUpdatesTypedFields) {
  EXPECT_EQ(runProgram(
      "struct Point\nx\ny\nend\nstruct Empty\nend\n"
      "remember empty = Empty()\nremember p = Point(10, 20)\n"
      "print p.x\nremember p.y = p.x + 5\nprint p.y\n"
      "remember p.x = \"ready\"\nprint p.x\nremember p.y = 1 < 2\nprint p.y"),
      "10.0\n15.0\nready\ntrue\n");
}

TEST(InterpreterTests, DeepCopiesNestedStructAssignmentsAndSelfAssignment) {
  EXPECT_EQ(runProgram(
      "struct Box\nitem\nend\nremember a = Box(Box(1))\nremember b = a\n"
      "remember b.item.item = 9\nprint a.item.item\nprint b.item.item\n"
      "remember a = a\nremember a.item = a\nprint a.item.item.item"),
      "1.0\n9.0\n1.0\n");
}

TEST(InterpreterTests, PassesAndReturnsStructsByValue) {
  EXPECT_EQ(runProgram(
      "struct Point\nx\nend\n"
      "function changed(p):\nremember p.x = 7\nreturn p\nend\n"
      "remember p = Point(1)\nremember q = changed(p)\nprint p.x\nprint q.x\n"
      "print changed(p).x"), "1.0\n7.0\n7.0\n");
}

TEST(InterpreterTests, EvaluatesConstructorArgumentsOnceInOrder) {
  EXPECT_EQ(runProgram(
      "struct Point\nx\ny\nend\nremember i = 0\n"
      "remember p = Point(++i, ++i)\nprint p.x\nprint p.y\nprint i"),
      "1.0\n2.0\n2.0\n");
}

TEST(InterpreterTests, ResolvesFieldTargetAfterRhsChangesItsObject) {
  EXPECT_EQ(runProgram(
      "struct Box\nitem\nend\nremember p = Box(Box(1))\n"
      "function change():\nremember p.item = Box(5)\nreturn 9\nend\n"
      "remember p.item.item = change()\nprint p.item.item"), "9.0\n");
}

TEST(InterpreterTests, ReportsInvalidStructOperationsExplicitly) {
  const std::string declaration = "struct P\nx\nend\n";
  for (const char* source : {"remember p = P()\nprint p.x", "remember p = P(1, 2)",
      "print missing.x", "print P(1).missing", "print 1.5.x",
      "remember p = P(1)\nremember p.missing = 2",
      "remember p = P(1)\nremember p.x.y = 2", "print P(1)",
      "print P(1) + 2", "print \"p=\" + P(1)", "print P(1) == P(1)"}) {
    EXPECT_THROW(runProgram(declaration + source), std::invalid_argument) << source;
  }
}

TEST(InterpreterTests, RejectsConflictingStructDeclarations) {
  for (const char* source : {"struct P\nend\nstruct P\nend",
      "struct P\nend\nfunction P():\nreturn 1\nend",
      "function P():\nreturn 1\nend\nstruct P\nend",
      "struct readNumber\nend", "function readNumber():\nreturn 1\nend"}) {
    EXPECT_THROW(runProgram(source), std::invalid_argument) << source;
  }
  auto program = parseProgram("struct P\nx\nend");
  auto* declaration = dynamic_cast<ast::StructDeclaration*>(program[0].get());
  ASSERT_NE(declaration, nullptr);
  declaration->fields.push_back("x");
  Interpreter interpreter;
  std::ostringstream output;
  EXPECT_THROW(interpreter.execute(program, output), std::invalid_argument);
}

TEST(InterpreterTests, ClearsStructRegistryAndFunctionScopesAfterRunsAndErrors) {
  Interpreter interpreter;
  std::ostringstream output;
  const auto good = parseProgram(
      "struct P\nx\nend\n"
      "function make(x): return P(x) end\n"
      "print make(1 + 2).x");
  interpreter.execute(good, output);
  interpreter.execute(good, output);
  EXPECT_EQ(output.str(), "3.0\n3.0\n");
  EXPECT_THROW(interpreter.execute(parseProgram("remember p = P(1)"), output), std::invalid_argument);
  const auto bad = parseProgram("struct P\nx\nend\nfunction bad(p):\nreturn p.missing\nend\nprint bad(P(1))");
  EXPECT_THROW(interpreter.execute(bad, output), std::invalid_argument);
  EXPECT_THROW(interpreter.execute(parseProgram("print bad(1)"), output), std::invalid_argument);
  EXPECT_THROW(interpreter.execute(parseProgram("print make(1)"), output), std::invalid_argument);
  interpreter.execute(good, output);
  EXPECT_EQ(output.str(), "3.0\n3.0\n3.0\n");
}

TEST(InterpreterTests, StructValueCopiesAndMovesOwnedFields) {
  UniquePtr<fluora::StructInstance> instance(new fluora::StructInstance);
  instance->typeName = "P";
  instance->fields.insert("x", 1.0);
  fluora::StructValue original(std::move(instance));
  fluora::StructValue copy(original);
  copy.get().fields.at("x") = 2.0;
  const auto& constant = original;
  EXPECT_EQ(std::get<double>(constant.get().fields.at("x")), 1.0);
  original = copy;
  original = original;
  fluora::StructValue moved(std::move(copy));
  original = std::move(moved);
  EXPECT_EQ(std::get<double>(original.get().fields.at("x")), 2.0);
  EXPECT_THROW(moved.get(), std::logic_error);
  EXPECT_THROW((fluora::StructValue(UniquePtr<fluora::StructInstance>{})), std::invalid_argument);
}

TEST(InterpreterTests, MutableEnvironmentLookupUsesVisibleScopesAndRejectsMissingNames) {
  fluora::Environment environment;
  environment.assign("x", 1.0);
  environment.lookupMutable("x") = 2.0;
  environment.withLoopVariable("x", [&](auto&) {
    environment.lookupMutable("x") = 3.0;
    EXPECT_EQ(std::get<double>(environment.lookup("x")), 3.0);
  });
  EXPECT_EQ(std::get<double>(environment.lookup("x")), 2.0);
  EXPECT_THROW(environment.lookupMutable("missing"), std::invalid_argument);
}

TEST(InterpreterTests, UsesStructDefaultsAndPositionalOverrides) {
  EXPECT_EQ(runProgram(
      "struct Point\nx = 5\ny = 10\nend\n"
      "remember a = Point()\nremember b = Point(7)\nremember c = Point(8, 9)\n"
      "print a.x\nprint a.y\nprint b.x\nprint b.y\nprint c.y"),
      "5.0\n10.0\n7.0\n10.0\n9.0\n");
}

TEST(InterpreterTests, EvaluatesOnlyMissingDefaultsForEachConstructionInOrder) {
  EXPECT_EQ(runProgram(
      "struct Pair\nx = ++i\ny = ++i\nend\nremember i = 0\n"
      "remember a = Pair()\nremember b = Pair(20)\nremember c = Pair(30, 40)\n"
      "print a.x\nprint a.y\nprint b.y\nprint i"),
      "1.0\n2.0\n3.0\n3.0\n");
}

TEST(InterpreterTests, CreatesIndependentNestedDefaultsAndRejectsExcessArguments) {
  EXPECT_EQ(runProgram(
      "struct Point\nx = 5\nend\nstruct Box\nname\nitem = Point()\nend\n"
      "remember a = Box(\"a\")\nremember b = Box(\"b\")\n"
      "remember a.item.x = 9\nprint b.item.x\nprint a.item.x"), "5.0\n9.0\n");
  for (const char* call : {"P(1, 2, 3)"}) {
    EXPECT_THROW(runProgram(std::string("struct P\nx = 5\ny\nend\nremember p = ") + call),
                 std::invalid_argument);
  }
  EXPECT_THROW(runProgram("struct P\nx = missing\nend\nremember p = P()"), std::invalid_argument);
}

TEST(InterpreterTests, CreatesAndAssignsUninitializedStructFields) {
  EXPECT_EQ(runProgram(
      "struct Point\nx = 5\ny\nend\nremember p = Point()\n"
      "print p.x\nremember p.y = 10\nprint p.y\n"
      "remember q = Point(20)\nremember q.y = 30\nprint q.x\nprint q.y"),
      "5.0\n10.0\n20.0\n30.0\n");
}

TEST(InterpreterTests, RejectsUninitializedReadsAndIntermediateAssignmentPaths) {
  const std::string declaration = "struct Box\nitem\nend\nremember p = Box()\n";
  for (const char* operation : {"print p.item", "remember x = p.item", "remember p.item.x = 1"}) {
    try {
      runProgram(declaration + operation);
      FAIL() << "Ожидалась ошибка чтения поля";
    } catch (const std::invalid_argument& error) {
      EXPECT_EQ(std::string(error.what()), "Ошибка выполнения: поле не инициализировано: item");
    }
  }
  EXPECT_EQ(runProgram(declaration + "remember p.item = Box()\nremember p.item.item = 7\nprint p.item.item"),
            "7.0\n");
}

TEST(InterpreterTests, PreservesUninitializedFieldsInIndependentCopiesAndFunctionArguments) {
  const std::string program =
      "struct Box\nitem\nend\nfunction changed(b):\nremember b.item = 7\nreturn b\nend\n"
      "remember a = Box()\nremember b = a\nremember b.item = 9\n"
      "remember c = changed(a)\nprint b.item\nprint c.item\n";
  EXPECT_EQ(runProgram(program), "9.0\n7.0\n");
  EXPECT_THROW(runProgram(program + "print a.item"), std::invalid_argument);
}

TEST(InterpreterTests, ReadsFieldsFromConstantsNestedObjectsAndTemporaries) {
  EXPECT_EQ(runProgram(
      "struct P\nx\nend\nstruct Q\np\nend\nconst q = Q(P(7))\n"
      "function make(): return Q(P(9)) end\n"
      "print q.p.x\nprint P(3).x\nprint make().p.x\n"
      "remember copy = q.p\nremember copy.x = 11\nprint q.p.x\nprint copy.x"),
      "7.0\n3.0\n9.0\n7.0\n11.0\n");
}

TEST(InterpreterTests, CatchesOnlyFailedBranchesAndPreservesChanges) {
  EXPECT_EQ(runProgram(
    "try\nvar x = 1\nexcept\nprint 0\nend\n"
    "try\nx += 1\nprint 1 / 0\nprint 0\nexcept\nprint x\nend\n"
    "var a[1]\ntry\nprint a[1]\nexcept\nprint 3\nend\n"
    "try\nprint readText(\"\")\nexcept\nprint 4\nend\nprint 5"),
    "2.0\n3.0\n4.0\n5.0\n");
}

TEST(InterpreterTests, ThrowsOnceAcrossFunctionsAndPropagatesHandlerFailure) {
  EXPECT_EQ(runProgram(
    "function fail():\nglobal count\nthrow \"x\" + ++count\nprint 0\nend\n"
    "var count = 0\ntry\ntry\nfail()\nexcept\nprint 2\nthrow \"again\"\nend\n"
    "print 0\nexcept\nprint count\nend"), "2.0\n1.0\n");
}

TEST(InterpreterTests, TryPreservesLoopAndReturnSignals) {
  EXPECT_EQ(runProgram(
    "function f():\nfor i in range(3)\ntry\nwhen i == 0\ncontinue\nend\n"
    "print i\nbreak\nexcept\nprint 0\nend\nprint 0\nend\n"
    "try\nreturn 2\nexcept\nprint 0\nend\nend\nprint f()"), "1.0\n2.0\n");
}

TEST(InterpreterTests, KeepsRecursiveThrowFramesAndStartsFreshOnNextError) {
  try {
    runProgram("function f(n):\nwhen n > 0\nreturn f(n - 1)\nend\n  throw \"bad\" + \"!\"\nend\nprint f(2)");
    FAIL();
  } catch (const fluora::RuntimeError& error) {
    EXPECT_STREQ(error.what(), "bad!");
    ASSERT_EQ(error.trace.size(), 4u);
    EXPECT_EQ(error.trace[0].position.line, 5u);
    EXPECT_EQ(error.trace[0].position.column, 3u);
    for (std::size_t i = 1; i <= 2; ++i) {
      EXPECT_EQ(error.trace[i].function, "f");
      EXPECT_EQ(error.trace[i].position.line, 3u);
    }
    EXPECT_EQ(error.trace[3].function, "<программа>");
    EXPECT_EQ(error.trace[3].position.line, 7u);
  }
  for (const auto* source : {"throw 42", "throw 1 / 0"}) {
    try {
      runProgram(source);
      FAIL();
    } catch (const fluora::RuntimeError& error) {
      ASSERT_EQ(error.trace.size(), 1u);
      EXPECT_EQ(error.trace[0].function, "<программа>");
      EXPECT_NE(std::string(error.what()).find(std::string(source) == "throw 42"
        ? "throw ожидает строку" : "деление на ноль"), std::string::npos);
    }
  }
}

TEST(InterpreterTests, HandlerKeepsOriginalCallStack) {
  try {
    runProgram("function divide():\n  throw \"zero\"\nend\n"
               "try\n  divide()\nexcept\n  throw \"failed\"\nend");
    FAIL();
  } catch (const fluora::RuntimeError& error) {
    EXPECT_STREQ(error.what(), "failed");
    ASSERT_EQ(error.trace.size(), 1u);
    EXPECT_EQ(error.trace[0].position.line, 7u);
    ASSERT_EQ(error.causes.size(), 1u);
    const auto& cause = error.causes[0];
    EXPECT_EQ(cause.message, "zero");
    ASSERT_EQ(cause.trace.size(), 2u);
    EXPECT_EQ(cause.trace[0].function, "divide");
    EXPECT_EQ(cause.trace[0].position.line, 2u);
    EXPECT_EQ(cause.trace[0].position.column, 3u);
    EXPECT_EQ(cause.trace[1].function, "<программа>");
    EXPECT_EQ(cause.trace[1].position.line, 5u);
  }
}

TEST(InterpreterTests, NestedHandlersKeepNearestCauseFirst) {
  try {
    runProgram("try\nthrow \"first\"\nexcept\ntry\nthrow \"second\"\nexcept\nprint 1 / 0\nend\nend");
    FAIL();
  } catch (const fluora::RuntimeError& error) {
    EXPECT_NE(std::string(error.what()).find("деление на ноль"), std::string::npos);
    ASSERT_EQ(error.causes.size(), 2u);
    EXPECT_EQ(error.causes[0].message, "second");
    EXPECT_EQ(error.causes[1].message, "first");
  }
}

TEST(InterpreterTests, CompletedHandlerDoesNotAffectNextError) {
  try {
    runProgram("try\nthrow \"handled\"\nexcept\nprint 1\nend\nthrow \"next\"");
    FAIL();
  } catch (const fluora::RuntimeError& error) {
    EXPECT_STREQ(error.what(), "next");
    EXPECT_EQ(error.causes.size(), 0u);
  }
}

TEST(InterpreterTests, ExceptDoesNotCatchObserverFailure) {
  struct Observer : fluora::RuntimeObserver {
    void enterStatement(const ast::Statement&) override {}
    void enterExpression(const ast::Expr&) override { throw std::runtime_error("observer"); }
    void leaveCall(const Value*) override {}
  } observer;
  std::ostringstream output;
  EXPECT_THROW(Interpreter::execute(parseProgram("try\nprint 1\nexcept\nend"), output, &observer), std::runtime_error);
}
