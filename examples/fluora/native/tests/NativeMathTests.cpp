#include <gtest/gtest.h>
#include "fluora/native/abi/plugin.h"

#include <string>

extern "C" const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInit();

namespace {
double resultNumber;
FluoraNativeStatus FLUORA_NATIVE_CALL readNumber(FluoraSessionId, FluoraCallId, FluoraValueId value, double* result, FluoraNativeError*) {
  if (value != 1) return FLUORA_NATIVE_ARGUMENT;
  *result = 3;
  return FLUORA_NATIVE_OK;
}
FluoraNativeStatus FLUORA_NATIVE_CALL makeNumber(FluoraSessionId, FluoraCallId, double value, FluoraValueId* result, FluoraNativeError*) {
  resultNumber = value;
  *result = 2;
  return FLUORA_NATIVE_OK;
}
FluoraNativeHost host() {
  FluoraNativeHost table{};
  table.readNumber = readNumber;
  table.makeNumber = makeNumber;
  return table;
}
}

TEST(NativeMathTests, ExportsSquareAndReturnsNine) {
  const auto* plugin = fluoraPluginInit();
  ASSERT_NE(plugin, nullptr);
  EXPECT_EQ(plugin->version, 2u);
  EXPECT_EQ(plugin->size, sizeof(FluoraNativePlugin));
  ASSERT_EQ(plugin->functionCount, 1u);
  ASSERT_NE(plugin->functions, nullptr);
  const auto& function = plugin->functions[0];
  EXPECT_EQ(std::string(function.name.data, function.name.size), "nativeSquare");
  EXPECT_EQ(function.arity, 1u);
  ASSERT_NE(function.invoke, nullptr);
  const auto table = host();
  FluoraValueId argument = 1, result = 0;
  FluoraNativeError error{};
  ASSERT_EQ(function.invoke(nullptr, &table, 1, 1, &argument, 1, &result, &error), FLUORA_NATIVE_OK);
  EXPECT_EQ(result, 2u);
  EXPECT_DOUBLE_EQ(resultNumber, 9);
}

TEST(NativeMathTests, RejectsWrongArityAndType) {
  const auto callback = fluoraPluginInit()->functions[0].invoke;
  const auto table = host();
  FluoraValueId result = 0;
  FluoraNativeError error{};
  EXPECT_EQ(callback(nullptr, &table, 1, 1, nullptr, 0, &result, &error), FLUORA_NATIVE_ARGUMENT);
  EXPECT_NE(error.message.size, 0u);
  FluoraValueId arguments[2] = {0, 0};
  EXPECT_EQ(callback(nullptr, &table, 1, 1, arguments, 2, &result, &error), FLUORA_NATIVE_ARGUMENT);
  EXPECT_EQ(callback(nullptr, &table, 1, 1, arguments, 1, &result, &error), FLUORA_NATIVE_ARGUMENT);
  EXPECT_EQ(result, 0u);
}
