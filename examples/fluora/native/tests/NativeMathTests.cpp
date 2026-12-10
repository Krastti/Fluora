#include <gtest/gtest.h>
#include "fluora/native/plugin.h"

#include <string>

extern "C" const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInitV1();

TEST(NativeMathTests, ExportsSquareAndReturnsNine) {
  const auto* plugin = fluoraPluginInitV1();
  ASSERT_NE(plugin, nullptr);
  EXPECT_EQ(plugin->version, 1u);
  EXPECT_EQ(plugin->size, sizeof(FluoraNativePlugin));
  ASSERT_EQ(plugin->count, 1u);
  ASSERT_NE(plugin->functions, nullptr);
  const auto& function = plugin->functions[0];
  EXPECT_STREQ(function.name, "nativeSquare");
  EXPECT_EQ(function.arity, 1u);
  ASSERT_NE(function.invoke, nullptr);
  FluoraNativeValue argument{};
  argument.type = FLUORA_NATIVE_NUMBER;
  argument.number = 3;
  FluoraNativeValue result{};
  FluoraNativeString error{};
  ASSERT_EQ(function.invoke(&argument, 1, &result, &error), 0);
  EXPECT_EQ(result.type, FLUORA_NATIVE_NUMBER);
  EXPECT_DOUBLE_EQ(result.number, 9);
}

TEST(NativeMathTests, RejectsWrongArityAndType) {
  const auto callback = fluoraPluginInitV1()->functions[0].invoke;
  FluoraNativeValue result{};
  FluoraNativeString error{};
  EXPECT_NE(callback(nullptr, 0, &result, &error), 0);
  EXPECT_NE(error.size, 0u);
  FluoraNativeValue arguments[2]{};
  EXPECT_NE(callback(arguments, 2, &result, &error), 0);
  arguments[0].type = FLUORA_NATIVE_STRING;
  EXPECT_NE(callback(arguments, 1, &result, &error), 0);
  ASSERT_NE(error.data, nullptr);
  EXPECT_EQ(std::string(error.data, error.size), "nativeSquare expects a number");
}
