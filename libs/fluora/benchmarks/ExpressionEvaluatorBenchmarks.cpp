#include "RuntimeSupport.h"

#include <cmath>
#include <limits>

namespace minilang::bench {
namespace {
inline constexpr ScriptCase expressions[] = {
  {"Number", "12.5", "12.5"}, {"Negative", "-2", "-2.0"},
  {"String", "\"text\"", "text"}, {"Identifier", "x", "2.0"},
  {"Plus", "x + 3", "5.0"}, {"Minus", "x - 3", "-1.0"},
  {"Multiply", "x * 3", "6.0"}, {"Divide", "x / 4", "0.5"},
  {"Remainder", "-17 % 5", "-2.0"},
  {"Less", "x < 3", "true"}, {"LessEqual", "x <= 2", "true"},
  {"Greater", "x > 3", "false"}, {"GreaterEqual", "x >= 2", "true"},
  {"Equal", "x == 2", "true"}, {"NotEqual", "x != 2", "false"},
  {"Precedence", "(x + 3) * 4 - 20 / 2", "10.0"},
  {"StringLeft", "\"x=\" + x", "x=2.0"}, {"StringRight", "x + \"!\"", "2.0!"},
  {"BooleanString", "\"b=\" + (x < 3)", "b=true"},
  {"ArrayIndex", "a[1]", "two"}, {"StructField", "p.x", "7.0"},
  {"NestedField", "q.p.x", "7.0"}, {"Function", "f(x)", "3.0"},
  {"StructConstruction", "P(3).x", "3.0"}, {"StructDefault", "Q().p.x", "7.0"}
};
class ExpressionEvaluatorBenchmarks : public testing::TestWithParam<ScriptCase> {};
TEST_P(ExpressionEvaluatorBenchmarks, PreparedExpressionAndEnvironment) {
  const auto item = GetParam();
  const auto tree = expression(item.source);
  const auto setup = Parser::parse(Lexer::tokenize(
    "remember x = 2\nremember a[] = {1, \"two\"}\nstruct P\nx\nend\n"
    "struct Q\np = P(7)\nend\nremember p = P(7)\nremember q = Q()\nfunction f(x) -> x + 1 end\n"));
  Runtime runtime;
  runtime.statements.executeStatements(setup);
  Value result;
  measure([&] { result = runtime.expressions.evaluate(*tree.getRoot()); }, [&] {
    ASSERT_EQ(ExpressionEvaluator::formatValue(result), item.expected);
  }, "evaluateExpression");
}
INSTANTIATE_TEST_SUITE_P(Expressions, ExpressionEvaluatorBenchmarks, testing::ValuesIn(expressions), caseName);

TEST(ExpressionHelpersBenchmarks, PrefixAndPostfixWithVariableReset) {
  Runtime runtime;
  for (const auto& item : {ScriptCase{"PreIncrement", "++x", "3.0"}, ScriptCase{"PostIncrement", "x++", "2.0"},
                           ScriptCase{"PreDecrement", "--x", "1.0"}, ScriptCase{"PostDecrement", "x--", "2.0"}}) {
    const auto tree = expression(item.source);
    Value result;
    measure([&] {
      runtime.context.environment.assign("x", 2.0);
      result = runtime.expressions.evaluate(*tree.getRoot());
    }, [&] { ASSERT_EQ(ExpressionEvaluator::formatValue(result), item.expected); }, std::string("resetAndEvaluate") + item.name);
  }
}

TEST(ExpressionHelpersBenchmarks, ConditionsAndNumericLookup) {
  Runtime runtime;
  runtime.context.environment.assign("x", 2.0);
  const auto tree = expression("x < 3");
  bool result = false;
  double number = 0;
  measure([&] { result = runtime.expressions.evaluateCondition(tree, "when"); }, [&] { ASSERT_TRUE(result); }, "evaluateCondition");
  measure([&] { number = runtime.expressions.lookupNumber("x"); }, [&] { ASSERT_DOUBLE_EQ(number, 2.0); }, "lookupNumber");
  const ast::ExpressionTree empty;
  measureError([&] { runtime.expressions.evaluateCondition(empty, "when"); }, "отсутствует условие", "rejectEmptyCondition");
}

TEST(ExpressionHelpersBenchmarks, ResolveTargetAndArrayOutput) {
  const auto ast = Parser::parse(Lexer::tokenize("struct P\nx\nend\nremember p = P()\nremember a[] = {1, \"x\"}\n"));
  Runtime runtime;
  runtime.statements.executeStatements(ast);
  const auto target = expression("p.x");
  Value* result = nullptr;
  measure([&] { result = &runtime.expressions.resolveTarget(*target.getRoot(), true); }, [&] {
    ASSERT_NE(result, nullptr);
    ASSERT_TRUE(std::holds_alternative<UninitializedField>(*result));
  }, "resolveUninitializedField");
  const auto array = expression("a");
  std::string text;
  measure([&] { text = runtime.expressions.formatOutput(*array.getRoot()); }, [&] { ASSERT_EQ(text, "{1.0, \"x\"}"); }, "formatArrayOutput");
  const auto invalid = expression("1");
  measureError([&] { (void)runtime.expressions.resolveTarget(*invalid.getRoot()); }, "путь к полю", "rejectInvalidTarget");
}

TEST(ExpressionHelpersBenchmarks, DiscardedExpression) {
  Runtime runtime;
  const auto tree = expression("1 + 2");
  measure([&] { runtime.expressions.evaluateDiscarded(*tree.getRoot()); }, [&] {
    ASSERT_DOUBLE_EQ(std::get<double>(runtime.expressions.evaluate(*tree.getRoot())), 3.0);
  }, "evaluateDiscarded");
}

TEST(ExpressionFormattingBenchmarks, AllValueKindsAndEscapes) {
  struct FormatCase { Value value; std::string expected; };
  Array<FormatCase> cases;
  cases.push_back({2.0, "2.0"});
  cases.push_back({2.5, "2.5"});
  cases.push_back({1e30, "1.0e+30"});
  cases.push_back({std::numeric_limits<double>::infinity(), "inf"});
  cases.push_back({std::numeric_limits<double>::quiet_NaN(), "nan"});
  cases.push_back({true, "true"}); cases.push_back({false, "false"});
  cases.push_back({std::string("text"), "text"});
  ArrayValue array;
  array.elements.push_back(std::string("\\\"\n\r\t\x01\x7f"));
  array.elements.push_back(1.0); array.elements.push_back(true);
  cases.push_back({std::move(array), "{\"\\\\\\\"\\n\\r\\t\\u0001\\u007F\", 1.0, true}"});
  std::string result;
  for (const auto& item : cases) {
    measure([&] { result = ExpressionEvaluator::formatValue(item.value); }, [&] { ASSERT_EQ(result, item.expected); }, std::string("format:") + item.expected);
  }
  measureError([&] { ExpressionEvaluator::formatValue(UninitializedField{}); }, "вывод структуры", "rejectUninitializedOutput");
}

TEST(ExpressionNumericBenchmarks, RemainderBoundaryAndInvalidOperators) {
  Value result;
  measure([&] { result = ExpressionEvaluator::applyNumericOperation(TokenType::Percent, -9223372036854775808.0, -1.0); },
    [&] { ASSERT_DOUBLE_EQ(std::get<double>(result), 0.0); }, "remainderMinInteger");
  measureError([&] { ExpressionEvaluator::applyNumericOperation(TokenType::Dot, 1, 2); }, "неподдерживаемый оператор", "rejectUnknownOperator");
  measureError([&] { ExpressionEvaluator::applyNumericOperation(TokenType::Percent, std::numeric_limits<double>::infinity(), 2); }, "целые числа", "rejectInfiniteRemainder");
}
}
}
