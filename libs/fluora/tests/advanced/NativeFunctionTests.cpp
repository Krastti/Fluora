#include <gtest/gtest.h>

#include "fluora/native/errors/nativeError.h"
#include "fluora/native/functions/nativeFunctionRegistry.h"
#include "fluora/runtime/interpreter.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace {
class AddFunction : public minilang::NativeFunction {
public:
  explicit AddFunction(std::string functionName = "nativeAdd") : functionName(std::move(functionName)) {}
  std::string name() const override { return functionName; }
  std::size_t arity() const override { return 2; }
  minilang::Value invoke(const Array<minilang::Value>& arguments) const override {
    if (arguments.size() != arity() || !std::holds_alternative<double>(arguments[0]) ||
        !std::holds_alternative<double>(arguments[1])) {
      throw std::invalid_argument("Ожидались два числа");
    }
    return std::get<double>(arguments[0]) * 10 + std::get<double>(arguments[1]);
  }
private:
  std::string functionName;
};

auto parse(const std::string& source) {
  Parser parser;
  return parser.parse(Lexer::tokenize(source));
}

std::string run(const std::string& source, const minilang::NativeFunctionRegistry& registry) {
  std::ostringstream output;
  Interpreter::execute(parse(source), output, registry);
  return output.str();
}

void add(minilang::NativeFunctionRegistry& registry, const std::string& name = "nativeAdd") {
  registry.add(UniquePtr<minilang::NativeFunction>(new AddFunction(name)));
}
}

TEST(NativeFunctionRegistryTests, FindsOwnedFunctionAndReportsMissingName) {
  minilang::NativeFunctionRegistry registry;
  add(registry);
  const auto* function = registry.find("nativeAdd");
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(function->arity(), 2u);
  EXPECT_EQ(registry.find("missing"), nullptr);
}

TEST(NativeFunctionRegistryTests, RejectsNullEmptyDuplicateAndBuiltinNames) {
  minilang::NativeFunctionRegistry registry;
  EXPECT_THROW(registry.add(UniquePtr<minilang::NativeFunction>{}), std::invalid_argument);
  EXPECT_THROW(add(registry, ""), std::invalid_argument);
  add(registry);
  EXPECT_THROW(add(registry), std::invalid_argument);
  for (const auto* name : {"readLine", "readNumber", "readText", "writeText"}) {
    EXPECT_THROW(add(registry, name), std::invalid_argument);
  }
  ASSERT_NE(registry.find("nativeAdd"), nullptr);
}

TEST(NativeFunctionTests, EvaluatesArgumentsOnceFromLeftToRightAndCallsFromLanguageFunction) {
  minilang::NativeFunctionRegistry registry;
  add(registry);
  EXPECT_EQ(run("remember x = 1\nprint nativeAdd(x++, x++)\nprint x\n"
                "function wrap(a) ->\nreturn nativeAdd(a, 4)\nend\nprint wrap(3)", registry),
            "12.0\n3.0\n34.0\n");
}

TEST(NativeFunctionTests, ChecksArityBeforeEvaluatingArguments) {
  minilang::NativeFunctionRegistry registry;
  add(registry);
  try {
    run("print nativeAdd(unknown)", registry);
    FAIL() << "Ожидалась ошибка арности";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find("неверное число аргументов"), std::string::npos);
  }
}

TEST(NativeFunctionTests, RejectsConflictingFunctionAndStructureDeclarations) {
  minilang::NativeFunctionRegistry registry;
  add(registry);
  const auto function = parse("function nativeAdd(a, b) ->\nreturn a\nend");
  const auto structure = parse("struct nativeAdd\nfield\nend");
  std::ostringstream output;
  EXPECT_THROW(Interpreter::execute(function, output, registry), std::invalid_argument);
  EXPECT_THROW(Interpreter::execute(structure, output, registry), std::invalid_argument);
}

TEST(NativeFunctionTests, PropagatesNativeErrorsAndAllowsAnotherRun) {
  minilang::NativeFunctionRegistry registry;
  add(registry);
  EXPECT_THROW(run("print nativeAdd(1, \"text\")", registry), std::invalid_argument);
  EXPECT_EQ(run("print nativeAdd(2, 3)", registry), "23.0\n");
  EXPECT_THROW(run("print x", registry), std::invalid_argument);
}

TEST(NativeFunctionTests, NativeErrorOwnsCallPathAfterEvaluatingArgumentFromAnotherFile) {
  struct FailingFunction : minilang::NativeFunction {
    std::string name() const override { return "nativeFail"; }
    std::size_t arity() const override { return 1; }
    minilang::Value invoke(const Array<minilang::Value>&) const override {
      throw minilang::NativeError(FLUORA_NATIVE_ARGUMENT, "ошибка аргумента");
    }
  };

  const std::string callerPath = "lib/caller-with-a-long-file-name.flu";
  const minilang::NativeError original(FLUORA_NATIVE_ARGUMENT, "ошибка аргумента");
  try {
    Array<ast::ExpressionTree> arguments;
    arguments.push_back(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral("7"))));
    const ast::Call call("nativeFail", std::move(arguments));
    Dict<const void*, std::string> sources;
    sources.insert(&call, callerPath);
    sources.insert(call.arguments[0].getRoot(), "lib/leaf.flu");
    minilang::NativeFunctionRegistry registry;
    registry.add(UniquePtr<minilang::NativeFunction>(new FailingFunction));
    std::istringstream input;
    std::ostringstream output;
    minilang::ExecutionContext context(input, output, nullptr);
    context.sources = &sources;
    context.nativeFunctions = &registry;
    minilang::ExpressionEvaluator expressions(context);
    expressions.evaluate(call);
    FAIL() << "Ожидалась ошибка native-функции";
  } catch (const minilang::NativeError& error) {
    const minilang::NativeError expected(FLUORA_NATIVE_ARGUMENT, callerPath + ": " + original.what());
    EXPECT_EQ(error.originalStatus, FLUORA_NATIVE_ARGUMENT);
    EXPECT_STREQ(error.what(), expected.what());
  }
}

TEST(NativeFunctionTests, KeepsRegistriesAndLegacyRunsIndependent) {
  minilang::NativeFunctionRegistry registry;
  add(registry);
  EXPECT_EQ(run("remember x = 9\nprint nativeAdd(x, 1)", registry), "91.0\n");
  minilang::NativeFunctionRegistry empty;
  EXPECT_THROW(run("print nativeAdd(1, 2)", empty), std::invalid_argument);
  std::ostringstream output;
  EXPECT_THROW(Interpreter::execute(parse("print nativeAdd(1, 2)"), output), std::invalid_argument);
  std::istringstream input("hello\n");
  Interpreter::execute(parse("function twice(x) ->\nreturn x * 2\nend\nprint twice(3)\nprint readLine()"),
                       input, output, registry);
  EXPECT_EQ(output.str(), "6.0\nhello\n");
}
