#include <gtest/gtest.h>

#include "native/errors/nativeError.h"
#include "native/functions/nativeFunctionRegistry.h"
#include "runtime/interpreter.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "runtime/modules/executionContext.h"
#include "runtime/modules/expressionEvaluator.h"

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace {
class AddFunction : public fluora::NativeFunction {
public:
  explicit AddFunction(std::string functionName = "nativeAdd") : functionName(std::move(functionName)) {}
  std::string name() const override { return functionName; }
  std::size_t arity() const override { return 2; }
  fluora::Value invoke(const Array<fluora::Value>& arguments) const override {
    if (arguments.size() != arity()) throw std::invalid_argument("Ожидались два числа");
    const auto number = [](const fluora::Value& value) -> double {
      if (const auto* integer = std::get_if<int>(&value)) return *integer;
      if (const auto* real = std::get_if<double>(&value)) return *real;
      throw std::invalid_argument("Ожидались два числа");
    };
    return number(arguments[0]) * 10 + number(arguments[1]);
  }
private:
  std::string functionName;
};

auto parse(const std::string& source) {
  Parser parser;
  return parser.parse(Lexer::tokenize(source));
}

std::string run(const std::string& source, const fluora::NativeFunctionRegistry& registry) {
  std::ostringstream output;
  Interpreter::execute(parse(source), output, registry);
  return output.str();
}

void add(fluora::NativeFunctionRegistry& registry, const std::string& name = "nativeAdd") {
  registry.add(UniquePtr<fluora::NativeFunction>(new AddFunction(name)));
}
}

TEST(NativeFunctionRegistryTests, FindsOwnedFunctionAndReportsMissingName) {
  fluora::NativeFunctionRegistry registry;
  add(registry);
  const auto* function = registry.find("nativeAdd");
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->arity(), 2u);
  EXPECT_EQ(registry.find("missing"), nullptr);
}

TEST(NativeFunctionRegistryTests, RejectsNullEmptyDuplicateAndBuiltinNames) {
  fluora::NativeFunctionRegistry registry;
  EXPECT_THROW(registry.add(UniquePtr<fluora::NativeFunction>{}), std::invalid_argument);
  EXPECT_THROW(add(registry, ""), std::invalid_argument);
  add(registry);
  EXPECT_THROW(add(registry), std::invalid_argument);
  for (const auto* name : {"readLine", "readNumber", "readText", "writeText"}) {
    EXPECT_THROW(add(registry, name), std::invalid_argument);
  }
  ASSERT_NE(registry.find("nativeAdd"), nullptr);
}

TEST(NativeFunctionTests, EvaluatesArgumentsOnceFromLeftToRightAndCallsFromLanguageFunction) {
  fluora::NativeFunctionRegistry registry;
  add(registry);
  EXPECT_EQ(run("remember x = 1\nprint nativeAdd(x++, x++)\nprint x\n"
                "function wrap(a):\nreturn nativeAdd(a, 4)\nend\nprint wrap(3)", registry),
            "12.0\n3\n34.0\n");
}

TEST(NativeFunctionTests, ChecksArityBeforeEvaluatingArguments) {
  fluora::NativeFunctionRegistry registry;
  add(registry);
  try {
    run("print nativeAdd(unknown)", registry);
    FAIL() << "Ожидалась ошибка арности";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("неверное число аргументов"), std::string::npos);
  }
}

TEST(NativeFunctionTests, RejectsConflictingFunctionAndStructureDeclarations) {
  fluora::NativeFunctionRegistry registry;
  add(registry);
  const auto function = parse("function nativeAdd(a, b):\nreturn a\nend");
  const auto structure = parse("struct nativeAdd\nfield\nend");
  std::ostringstream output;
  EXPECT_THROW(Interpreter::execute(function, output, registry), std::invalid_argument);
  EXPECT_THROW(Interpreter::execute(structure, output, registry), std::invalid_argument);
}

TEST(NativeFunctionTests, PropagatesNativeErrorsAndAllowsAnotherRun) {
  fluora::NativeFunctionRegistry registry;
  add(registry);
  EXPECT_THROW(run("print nativeAdd(1, \"text\")", registry), std::invalid_argument);
  EXPECT_EQ(run("print nativeAdd(2, 3)", registry), "23.0\n");
  EXPECT_THROW(run("print x", registry), std::invalid_argument);
}

TEST(NativeFunctionTests, NativeErrorOwnsCallPathAfterEvaluatingArgumentFromAnotherFile) {
  struct FailingFunction : fluora::NativeFunction {
    std::string name() const override { return "nativeFail"; }
    std::size_t arity() const override { return 1; }
    fluora::Value invoke(const Array<fluora::Value>&) const override {
      throw fluora::NativeError(FLUORA_NATIVE_ARGUMENT, "ошибка аргумента");
    }
  };

  const std::string callerPath = "lib/caller-with-a-long-file-name.flu";
  const fluora::NativeError original(FLUORA_NATIVE_ARGUMENT, "ошибка аргумента");
  try {
    Array<ast::ExpressionTree> arguments;
    arguments.push_back(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("7"))));
    const ast::Call call("nativeFail", std::move(arguments));
    Dict<const void*, std::string> sources;
    sources.insert(&call, callerPath);
    sources.insert(call.arguments[0].getRoot(), "lib/leaf.flu");
    fluora::NativeFunctionRegistry registry;
    registry.add(UniquePtr<fluora::NativeFunction>(new FailingFunction));
    std::istringstream input;
    std::ostringstream output;
    fluora::ExecutionContext context(input, output);
    context.sources = &sources;
    context.nativeFunctions = &registry;
    fluora::ExpressionEvaluator expressions(context);
    expressions.evaluate(call);
    FAIL() << "Ожидалась ошибка native-функции";
  } catch (const fluora::NativeError& error) {
    const fluora::NativeError expected(FLUORA_NATIVE_ARGUMENT, callerPath + ": " + original.what());
    EXPECT_EQ(error.originalStatus, FLUORA_NATIVE_ARGUMENT);
    EXPECT_STREQ(error.what(), expected.what());
  }
}

TEST(NativeFunctionTests, KeepsRegistriesAndLegacyRunsIndependent) {
  fluora::NativeFunctionRegistry registry;
  add(registry);
  EXPECT_EQ(run("remember x = 9\nprint nativeAdd(x, 1)", registry), "91.0\n");
  fluora::NativeFunctionRegistry empty;
  EXPECT_THROW(run("print nativeAdd(1, 2)", empty), std::invalid_argument);
  std::ostringstream output;
  EXPECT_THROW(Interpreter::execute(parse("print nativeAdd(1, 2)"), output), std::invalid_argument);
  std::istringstream input("hello\n");
  Interpreter::execute(parse("function twice(x):\nreturn x * 2\nend\nprint twice(3)\nprint readLine()"),
                       input, output, registry);
  EXPECT_EQ(output.str(), "6\nhello\n");
}
