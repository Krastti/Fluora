#include <gtest/gtest.h>
#include "NativeSupport.h"
#include "support/AllocationFailure.h"
#include <type_traits>
using namespace nativeTest;
static_assert(std::is_standard_layout_v<FluoraNativeHost>);
static_assert(std::is_standard_layout_v<FluoraNativePlugin>);
static_assert(offsetof(FluoraNativePlugin, version) == 0);
static_assert(offsetof(FluoraNativeFunction, name) > offsetof(FluoraNativeFunction, arity));

TEST(NativeDescriptorTests, AcceptsEmptyExportsAndIgnoresOptionalUnknownBits) {
  auto p = plugin(); p.optionalCapabilities |= uint64_t{1} << 63;
  NativePluginDescriptor d(&p, "module"); EXPECT_EQ(d.capabilities, 63u);
  NativeFunctionRegistry registry; add(registry, d); EXPECT_EQ(registry.modules().size(), 1u);
}
TEST(NativeDescriptorTests, RejectsRequiredUnknownBitsSizeAndMissingCallback) {
  auto p = plugin(); p.requiredCapabilities |= uint64_t{1} << 63;
  EXPECT_THROW(NativePluginDescriptor(&p, "module"), NativeError);
  p = plugin(); p.size = 8; EXPECT_THROW(NativePluginDescriptor(&p, "module"), NativeError);
  p = plugin(); p.start = nullptr; EXPECT_THROW(NativePluginDescriptor(&p, "module"), NativeError);
}
TEST(NativeDescriptorTests, RejectsLateDefectAndConflictingNamesWithoutPublication) {
  FluoraNativeFunction f[] = {{sizeof(FluoraNativeFunction),1,bytes("first"),echo}, {sizeof(FluoraNativeFunction),1,bytes("second"),nullptr}};
  auto p = plugin(); p.functionCount = 2; p.functions = f;
  NativeFunctionRegistry registry;
  EXPECT_THROW(NativePluginDescriptor(&p, "module"), NativeError);
  EXPECT_EQ(registry.find("first"), nullptr);
  f[1].invoke = echo; NativePluginDescriptor d(&p, "module"); add(registry, d);
  EXPECT_THROW(add(registry, d), std::invalid_argument);
  EXPECT_NE(registry.find("second"), nullptr);
}
TEST(NativeDescriptorTests, AllocationFailureBeforeCommitPreservesRegistry) {
  FluoraNativeFunction f{sizeof(f),1,bytes("echo"),echo};
  auto p = plugin(); p.functionCount = 1; p.functions = &f; NativePluginDescriptor d(&p, "module");
  NativeFunctionRegistry registry;
  Array<UniquePtr<NativeFunction>> batch; batch.push_back(UniquePtr<NativeFunction>(new PluginFunction(d,f)));
  { test::RejectAllocations reject; EXPECT_THROW(registry.addPackage(std::move(batch), &d), std::bad_alloc); }
  EXPECT_EQ(registry.find("echo"), nullptr);
  add(registry, d); EXPECT_EQ(run("print echo(3)", registry), "3.0\n");
}
TEST(NativeDescriptorTests, NormalizesUnknownStatusAndCopiesError) {
  NativeError error(77, "reason"); EXPECT_EQ(error.category, FLUORA_NATIVE_EXTERNAL); EXPECT_EQ(error.originalStatus, 77);
  EXPECT_FALSE(std::string(NativeError(4, "").what()).empty());
}
namespace {
FluoraNativePlugin entryDescription = plugin();
const FluoraNativePlugin* FLUORA_NATIVE_CALL entry() { return &entryDescription; }
}
TEST(NativeDescriptorTests, ChoosesAvailableAndRejectsBrokenWithoutFallback) {
  EXPECT_THROW(NativePluginDescriptor::load(nullptr,"module"), NativeError);
  EXPECT_TRUE(NativePluginDescriptor::load(entry,"module"));
  entryDescription.version = 99;
  EXPECT_THROW(NativePluginDescriptor::load(entry,"module"),NativeError);
  entryDescription.version = 2;
}
TEST(NativeDescriptorTests, IncludesSecondaryCleanupErrorInDiagnostic) {
  NativeError error(4,"primary"); error.secondaryErrors.push_back("cleanup");
  const std::string message = error.what();
  EXPECT_LT(message.find("primary"),message.find("cleanup"));
}

TEST(NativeDescriptorTests, AcceptsIdentifierCharactersAndMaximumNameLength) {
  EXPECT_TRUE(NativePluginDescriptor::validName("_echo2"));
  EXPECT_TRUE(NativePluginDescriptor::validName(std::string(255, 'a')));
}

TEST(NativeDescriptorTests, RejectsInvalidIdentifiersAndKeywords) {
  for (const std::string name : {"", "2echo", "echo-name", "var", "native", "do", "break", "continue"}) {
    EXPECT_FALSE(NativePluginDescriptor::validName(name)) << name;
  }
  EXPECT_FALSE(NativePluginDescriptor::validName(std::string(256, 'a')));
}
