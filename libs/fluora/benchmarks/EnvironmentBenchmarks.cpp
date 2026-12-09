#include "BenchmarkSupport.h"
#include "fluora/runtime/environment.h"

namespace minilang::bench {
namespace {
TEST(EnvironmentBenchmarks, GlobalReadAndMutableRead) {
  Environment environment;
  for (int i = 0; i < 1024; ++i) environment.assign("variable" + std::to_string(i), double(i));
  const auto& view = environment;
  const Value* result = nullptr;
  measure([&] { result = &view.lookup("variable512"); }, [&] { ASSERT_DOUBLE_EQ(std::get<double>(*result), 512.0); }, "lookupGlobal");
  Value* mutableResult = nullptr;
  measure([&] { mutableResult = &environment.lookupMutable("variable512"); }, [&] { ASSERT_EQ(mutableResult, result); }, "lookupMutableGlobal");
  measureError([&] { (void)view.lookup("missing"); }, "неизвестная переменная", "rejectMissingGlobal");
  measureError([&] { (void)environment.lookupMutable("missing"); }, "неизвестная переменная", "rejectMissingMutableGlobal");
}

TEST(EnvironmentBenchmarks, AssignExistingAndCreateWithReset) {
  Environment environment;
  environment.assign("x", 1.0);
  measure([&] { environment.assign("x", 2.0); }, [&] { ASSERT_DOUBLE_EQ(std::get<double>(environment.lookup("x")), 2.0); }, "assignExisting");
  measure([&] { environment.reset(); environment.assign("x", 3.0); }, [&] {
    ASSERT_DOUBLE_EQ(std::get<double>(environment.lookup("x")), 3.0);
  }, "resetAndAssign");
}

TEST(EnvironmentBenchmarks, ConstantsAndMutability) {
  Environment environment;
  environment.declareConstant("fixed", 2.0);
  environment.assign("mutable", 1.0);
  measure([&] { environment.requireMutable("mutable"); }, [&] {
    ASSERT_DOUBLE_EQ(std::get<double>(environment.lookup("mutable")), 1.0);
  }, "checkMutable");
  measureError([&] { environment.requireMutable("fixed"); }, "константу", "rejectConstantMutation");
  measureError([&] { environment.declareConstant("fixed", 3.0); }, "уже объявлено", "rejectDuplicateConstant");
  measureError([&] { environment.assign("fixed", 3.0); }, "константу", "rejectConstantAssignment");
  measure([&] { environment.reset(); environment.declareConstant("fixed", 4.0); }, [&] {
    ASSERT_DOUBLE_EQ(std::get<double>(environment.lookup("fixed")), 4.0);
  }, "resetAndDeclareConstant");
}

TEST(EnvironmentBenchmarks, NestedLoopScopesAndShadowing) {
  Environment environment;
  environment.declareConstant("i", 10.0);
  double result = 0;
  measure([&] {
    environment.withLoopVariable("i", [&](Value& counter) {
      counter = 2.0;
      environment.withLoopVariable("i", [&](Value&) { environment.assign("i", 3.0); });
      result = std::get<double>(environment.lookup("i"));
    });
  }, [&] { ASSERT_DOUBLE_EQ(result, 2.0); ASSERT_DOUBLE_EQ(std::get<double>(environment.lookup("i")), 10.0); }, "enterNestedLoopScopes");
}

TEST(EnvironmentBenchmarks, FunctionParametersLocalConstantsAndGlobals) {
  Environment environment;
  environment.assign("globalValue", 5.0);
  Array<std::string> parameters;
  parameters.push_back("x");
  Array<Value> arguments;
  arguments.push_back(2.0);
  Value result;
  measure([&] {
    result = environment.withFunctionScope(parameters, arguments, [&]() -> Value {
      environment.declareConstant("localConstant", 3.0);
      environment.assign("local", 4.0);
      environment.bindGlobal("globalValue");
      environment.assign("globalValue", 6.0);
      return std::get<double>(environment.lookup("x")) + std::get<double>(environment.lookup("local")) +
        std::get<double>(environment.lookup("localConstant"));
    });
  }, [&] {
    ASSERT_DOUBLE_EQ(std::get<double>(result), 9.0);
    ASSERT_DOUBLE_EQ(std::get<double>(environment.lookup("globalValue")), 6.0);
    ASSERT_THROW((void)environment.lookup("local"), std::invalid_argument);
  }, "enterFunctionScope");
}

TEST(EnvironmentBenchmarks, ScopeUnwindAfterException) {
  Environment environment;
  measureError<std::runtime_error>([&] {
    environment.withFunctionScope({}, {}, [&]() -> Value {
      environment.withLoopVariable("i", [&](Value&) { throw std::runtime_error("unwind"); });
      return 0.0;
    });
  }, "unwind", "unwindFunctionAndLoop");
  EXPECT_NO_THROW(environment.reset());
  EXPECT_THROW((void)environment.lookup("i"), std::invalid_argument);
}

TEST(EnvironmentBenchmarks, ScopeAndBindingErrors) {
  Environment environment;
  environment.assign("g", 1.0);
  Array<std::string> parameters;
  parameters.push_back("x");
  measureError([&] { environment.withFunctionScope(parameters, {}, []() -> Value { return 0.0; }); }, "число аргументов", "rejectArgumentCount");
  measureError([&] { environment.bindGlobal("g"); }, "вне функции", "rejectGlobalOutsideFunction");
  environment.withFunctionScope({}, {}, [&]() -> Value {
    environment.bindGlobal("g");
    measureError([&] { environment.declareConstant("g", 2.0); }, "через global", "rejectConstantOverGlobal");
    measureError([&] { environment.withLoopVariable("g", [](Value&) {}); }, "global", "rejectLoopOverGlobal");
    environment.declareConstant("c", 1.0);
    measureError([&] { environment.assign("c", 2.0); }, "константу", "rejectLocalConstantAssignment");
    return 0.0;
  });
}
}
}

namespace minilang::bench {
TEST(EnvironmentBenchmarks, LocalRedeclarationConflict) {
  Environment environment;
  environment.withFunctionScope({}, {}, [&]() -> Value {
    environment.declareConstant("x", 1.0);
    measureError([&] { environment.declareConstant("x", 2.0); }, "уже объявлено", "rejectDuplicateLocalConstant");
    environment.withLoopVariable("i", [&](Value&) {
      measureError([&] { environment.declareConstant("i", 2.0); }, "уже объявлено", "rejectConstantOverLoop");
    });
    return 0.0;
  });
}
}
