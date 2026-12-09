#include "RuntimeSupport.h"

namespace minilang::bench {
namespace {
class ModuleScalingBenchmarks : public testing::TestWithParam<std::size_t> {};

TEST_P(ModuleScalingBenchmarks, LexerSourceSize) {
  const auto count = GetParam();
  std::string source;
  for (std::size_t i = 0; i < count; ++i) source += "remember value = 1 + 2\n";
  Array<Token> result;
  measure([&] { result = Lexer::tokenize(source); }, [&] { ASSERT_EQ(result.size(), count * 7 + 1); }, "tokenizeSource");
}

TEST_P(ModuleScalingBenchmarks, ParserStatementCount) {
  const auto count = GetParam();
  std::string source;
  for (std::size_t i = 0; i < count; ++i) source += "remember value = 1 + 2\n";
  const auto tokens = Lexer::tokenize(source);
  Array<UniquePtr<ast::Statement>> result;
  measure([&] { result = Parser::parse(tokens); }, [&] { ASSERT_EQ(result.size(), count); }, "parseStatements");
}

TEST_P(ModuleScalingBenchmarks, EnvironmentNameCount) {
  const auto count = GetParam();
  Environment environment;
  Array<std::string> keys;
  for (std::size_t i = 0; i < count; ++i) {
    keys.push_back("variable_" + std::to_string(i));
    environment.assign(keys[i], double(i));
  }
  double checksum = 0;
  measure([&] {
    checksum = 0;
    for (const auto& key : keys) checksum += std::get<double>(environment.lookup(key));
  }, [&] { ASSERT_DOUBLE_EQ(checksum, double(count * (count - 1) / 2)); }, "lookupAllNames");
}

TEST_P(ModuleScalingBenchmarks, ArrayValueCopySize) {
  const auto count = GetParam();
  ArrayValue original;
  for (std::size_t i = 0; i < count; ++i) original.elements.push_back(double(i));
  ArrayValue result;
  measure([&] { result = original; }, [&] {
    ASSERT_EQ(result.elements.size(), count);
    ASSERT_DOUBLE_EQ(std::get<double>(result.elements[count - 1]), double(count - 1));
  }, "copyArray");
}

TEST_P(ModuleScalingBenchmarks, StructFieldCopySize) {
  const auto count = GetParam();
  UniquePtr<StructInstance> instance(new StructInstance);
  instance->typeName = "Wide";
  for (std::size_t i = 0; i < count; ++i) instance->fields.insert("field_" + std::to_string(i), double(i));
  StructValue original(std::move(instance));
  StructValue result(original);
  measure([&] { result = original; }, [&] {
    ASSERT_EQ(result.get().fields.size(), count);
    ASSERT_DOUBLE_EQ(std::get<double>(result.get().fields.at("field_0")), 0.0);
  }, "copyStructFields");
}

INSTANTIATE_TEST_SUITE_P(Sizes, ModuleScalingBenchmarks, testing::Values(std::size_t{64}, std::size_t{512}, std::size_t{4096}),
  [](const auto& info) { return "N" + std::to_string(info.param); });
}
}
