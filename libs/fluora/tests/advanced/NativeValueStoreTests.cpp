#include <gtest/gtest.h>
#include "NativeSupport.h"
#include "runtime/modules/structFactory.h"
using namespace nativeTest;
TEST(NativeValueStoreTests, PreservesScalarsNulAndIndependentRetainedCopies) {
  Harness h; auto& store = h.session.values;
  const auto id = store.add(std::string("a\0b",3), *h.frame);
  FluoraBytes text{}; FluoraNativeError error{};
  ASSERT_EQ(h.host->readString(h.session.id,h.frame->id,id,&text,&error),0);
  const auto retained = store.retain(id,*h.frame);
  store.release(retained,*h.frame);
  EXPECT_EQ(std::string(text.data,text.size), std::string("a\0b",3));
  EXPECT_THROW(store.get(retained,*h.frame),NativeError);
  EXPECT_EQ(std::get<double>(store.get(store.add(4.0,*h.frame),*h.frame)),4.0);
  EXPECT_TRUE(std::get<bool>(store.get(store.add(true,*h.frame),*h.frame)));
}
TEST(NativeValueStoreTests, CopiesArraysAndChecksIndexTypeAndBudget) {
  Harness h; ArrayValue array; array.elements.push_back(5.0);
  auto id = h.session.values.add(Value{array},*h.frame); array.elements[0] = 9.0;
  FluoraValueId item{}; FluoraNativeError error{};
  EXPECT_EQ(h.host->arrayGet(h.session.id,h.frame->id,id,1,&item,&error),FLUORA_NATIVE_ARGUMENT);
  EXPECT_EQ(h.host->arrayGet(h.session.id,h.frame->id,id,0,&item,&error),0);
  EXPECT_EQ(std::get<double>(h.session.values.get(item,*h.frame)),5.0);
  EXPECT_THROW(h.session.values.add(UninitializedField{},*h.frame),NativeError);
  h.session.values.limits.contentBytes = 1;
  EXPECT_THROW(h.session.values.add(2.0,*h.frame),NativeError);
}
TEST(NativeValueStoreTests, NamedStructUsesDefaultsAndRejectsUnknownDuplicateFields) {
  Harness h;
  auto statements = Parser::parse(Lexer::tokenize("struct Pair\nx = 3\ny = 4\nend"));
  const auto* declaration = dynamic_cast<const ast::StructDeclaration*>(statements[0].get()); ASSERT_NE(declaration,nullptr);
  h.context.structures.insert("Pair",declaration);
  Array<std::string> names; Array<Value> values;
  auto value = StructFactory::named(h.context,"Pair",names,values);
  auto id = h.session.values.add(value,*h.frame);
  std::get<StructValue>(value).get().fields.replace("x",9.0);
  EXPECT_EQ(std::get<int>(std::get<StructValue>(h.session.values.get(id,*h.frame)).get().fields.at("x")),3);
  names.push_back("missing"); values.push_back(1.0);
  EXPECT_THROW(StructFactory::named(h.context,"Pair",names,values),std::invalid_argument);
  names[0] = "x"; names.push_back("x"); values.push_back(2.0);
  EXPECT_THROW(StructFactory::named(h.context,"Pair",names,values),std::invalid_argument);
}
TEST(NativeValueStoreTests, RejectsStringAndDepthLimitsAndForeignFrame) {
  Harness h; h.session.values.limits.stringBytes = 2;
  EXPECT_THROW(h.session.values.add(std::string("long"),*h.frame),NativeError);
  auto id = h.session.values.add(2.0,*h.frame);
  auto& inner = h.session.push(h.module,NativePhase::Invoke);
  EXPECT_THROW(h.session.values.get(id,inner),NativeError); h.session.pop();
  h.session.values.limits.valueDepth = 0;
  ArrayValue a; a.elements.push_back(1.0); EXPECT_THROW(h.session.values.add(Value{a},*h.frame),NativeError);
}
TEST(NativeValueStoreTests, ReclaimsBudgetAndRejectsUnnegotiatedKind) {
  Harness h; h.session.values.limits.values = 1;
  auto id = h.session.values.add(4.0,*h.frame,true);
  h.session.values.release(id,*h.frame);
  EXPECT_NO_THROW(h.session.values.add(5.0,*h.frame));
  auto p = plugin(1); NativePluginDescriptor other(&p,"scalar");
  auto& frame = h.session.push(other,NativePhase::Invoke);
  ArrayValue array;
  EXPECT_THROW(h.session.values.add(Value{array},frame),NativeError);
  h.session.pop();
}

TEST(NativeValueStoreTests, ReclaimsFrameAndModuleBudgetsWhilePreservingRetainedValues) {
  Harness h;
  auto& store = h.session.values;
  store.limits.values = 2;
  store.limits.contentBytes = 2 * sizeof(double);
  const auto temporary = store.add(1.0, *h.frame);
  const auto retained = store.retain(temporary, *h.frame);

  store.endFrame(h.frame->id);
  EXPECT_THROW(store.get(temporary, *h.frame), NativeError);
  EXPECT_EQ(std::get<double>(store.get(retained, *h.frame)), 1.0);
  EXPECT_NO_THROW(store.add(2.0, *h.frame));

  store.endModule(h.module);
  EXPECT_THROW(store.get(retained, *h.frame), NativeError);
  EXPECT_NO_THROW(store.add(3.0, *h.frame));
  EXPECT_NO_THROW(store.add(4.0, *h.frame));
}

TEST(NativeValueStoreTests, MeasuresStructContentAndChecksExactBudgetBoundary) {
  Harness h;
  auto& store = h.session.values;
  UniquePtr<StructInstance> instance(new StructInstance);
  instance->typeName = "Pair";
  instance->fields.insert("x", 3.0);
  Value value = StructValue(std::move(instance));
  const uint64_t expected = 4 + 1 + sizeof(FluoraValueId) + sizeof(double);

  store.limits.contentBytes = expected;
  EXPECT_EQ(store.measure(value), expected);
  EXPECT_NO_THROW(store.add(value, *h.frame));
  --store.limits.contentBytes;
  EXPECT_THROW((void)store.measure(value), NativeError);
}

TEST(NativeValueStoreTests, RejectsNestedArraysBeforePassingToPlugin) {
  Harness h;
  ArrayValue grid;
  grid.elements.push_back(ArrayValue{});
  try {
    h.session.values.add(Value{grid}, *h.frame);
    FAIL();
  } catch (const NativeError& error) {
    EXPECT_EQ(error.originalStatus, FLUORA_NATIVE_ARGUMENT);
    EXPECT_NE(std::string(error.what()).find("плоские массивы"), std::string::npos);
  }
}

TEST(NativeValueStoreTests, ExposesIntegerAsNativeNumberWithoutChangingStoredType) {
  Harness h;
  const auto id = h.session.values.add(-42, *h.frame);
  FluoraNativeError error{};
  uint32_t kind = FLUORA_NATIVE_BOOL;
  double number = 0;
  ASSERT_EQ(h.host->valueKind(h.session.id, h.frame->id, id, &kind, &error), 0);
  EXPECT_EQ(kind, FLUORA_NATIVE_NUMBER);
  ASSERT_EQ(h.host->readNumber(h.session.id, h.frame->id, id, &number, &error), 0);
  EXPECT_EQ(number, -42.0);
  EXPECT_EQ(std::get<int>(h.session.values.get(id, *h.frame)), -42);
}
