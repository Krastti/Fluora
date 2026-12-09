#include "BenchmarkSupport.h"
#include "fluora/runtime/value.h"

#include <cmath>
#include <limits>

namespace minilang::bench {
namespace {
TEST(ValueBenchmarks, ScalarConversions) {
  for (const Value& value : {Value{2.0}, Value{true}, Value{std::string(256, 'x')}}) {
    ScalarValue scalar;
    Value result;
    measure([&] { scalar = toScalar(value); result = fromScalar(scalar); }, [&] {
      ASSERT_EQ(result.index(), value.index());
      if (const auto* number = std::get_if<double>(&value)) ASSERT_EQ(std::get<double>(result), *number);
      if (const auto* boolean = std::get_if<bool>(&value)) ASSERT_EQ(std::get<bool>(result), *boolean);
      if (const auto* text = std::get_if<std::string>(&value)) ASSERT_EQ(std::get<std::string>(result), *text);
    }, std::holds_alternative<double>(value) ? "convertNumber" : std::holds_alternative<bool>(value) ? "convertBoolean" : "convertString256");
  }
}

TEST(ValueBenchmarks, ArrayCopyAndScalarRejections) {
  ArrayValue original;
  for (int i = 0; i < 1024; ++i) original.elements.push_back(double(i));
  ArrayValue result;
  measure([&] { result = original; }, [&] {
    ASSERT_EQ(result.elements.size(), 1024u);
    ASSERT_DOUBLE_EQ(std::get<double>(result.elements[1023]), 1023.0);
    ASSERT_NE(&result.elements[0], &original.elements[0]);
  }, "copyArray1024");
  const Value array = original;
  measureError([&] { toScalar(array); }, "скалярный", "rejectArrayToScalar");
  measureError([&] { rejectArray(array); }, "целым массивом", "rejectArrayOperand");
  measure([&] { rejectArray(2.0); }, [] {}, "acceptScalarOperand");
}

TEST(ValueBenchmarks, ValidAndInvalidArrayPositions) {
  std::size_t result = 0;
  const Value index = 1024.0;
  measure([&] { result = arrayPosition(index); }, [&] { ASSERT_EQ(result, 1024u); }, "validateArrayPosition");
  for (const Value& value : {Value{-1.0}, Value{1.5}, Value{true}, Value{std::string("1")},
                            Value{std::numeric_limits<double>::infinity()},
                            Value{std::numeric_limits<double>::quiet_NaN()},
                            Value{std::ldexp(1.0, std::numeric_limits<std::size_t>::digits)}}) {
    measureError([&] { arrayPosition(value); }, "размер или индекс", std::string("rejectArrayPosition:") + (std::holds_alternative<double>(value) ? std::to_string(std::get<double>(value)) : std::holds_alternative<bool>(value) ? "boolean" : "string"));
  }
}

StructValue structure() {
  UniquePtr<StructInstance> instance(new StructInstance);
  instance->typeName = "P";
  instance->fields.insert("x", 2.0);
  return StructValue(std::move(instance));
}

TEST(ValueBenchmarks, StructConstructionCopyAssignmentAndConstAccess) {
  auto source = structure();
  source.get().fields.insert("nested", structure());
  auto result = structure();
  measure([&] { result = source; }, [&] {
    const auto& view = result;
    ASSERT_EQ(view.get().typeName, "P");
    ASSERT_EQ(view.get().fields.size(), 2u);
    ASSERT_NE(&view.get(), &source.get());
    ASSERT_NE(&std::get<StructValue>(view.get().fields.at("nested")).get(),
              &std::get<StructValue>(source.get().fields.at("nested")).get());
  }, "copyAssignNestedStruct");
  std::size_t count = 0;
  measure([&] { const StructValue copy(source); count = copy.get().fields.size(); }, [&] { ASSERT_EQ(count, 2u); }, "copyConstructNestedStruct");
  measure([&] { result = result; }, [&] { ASSERT_EQ(result.get().fields.size(), 2u); }, "selfAssignStruct");
}

TEST(ValueBenchmarks, StructMovesAndMovedFromErrors) {
  auto source = structure();
  auto target = structure();
  measure([&] {
    StructValue moved(std::move(source));
    source = std::move(target);
    target = std::move(moved);
  }, [&] { ASSERT_EQ(source.get().typeName, "P"); ASSERT_EQ(target.get().typeName, "P"); }, "moveStructs");
  auto moved = std::move(source);
  measureError<std::logic_error>([&] { (void)source.get(); }, "перемещён", "rejectMovedMutableAccess");
  measureError<std::logic_error>([&] { (void)std::as_const(source).get(); }, "перемещён", "rejectMovedConstAccess");
  measureError([&] { StructValue invalid(UniquePtr<StructInstance>{}); }, "экземпляр", "rejectNullStruct");
}
}
}
