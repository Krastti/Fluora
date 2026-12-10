#include <gtest/gtest.h>
#include "fluora/native/nativeLibrary.h"
#include "fluora/loader/programLoader.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <variant>

TEST(NativeLibraryTests, LoadsPluginAndCopiesScalarResults) {
  minilang::NativeLibrary library(NATIVE_TEST_PLUGIN);
  minilang::NativeFunctionRegistry registry;
  library.registerFunctions(registry);
  const auto* function = registry.find("nativeEcho");
  ASSERT_NE(function, nullptr);
  Array<minilang::Value> arguments;
  arguments.push_back(4.0);
  EXPECT_EQ(std::get<double>(function->invoke(arguments)), 4.0);
  arguments[0] = true;
  EXPECT_TRUE(std::get<bool>(function->invoke(arguments)));
  arguments[0] = std::string("a\0b", 3);
  EXPECT_EQ(std::get<std::string>(function->invoke(arguments)), std::string("a\0b", 3));
  Array<minilang::Value> empty;
  EXPECT_THROW(function->invoke(empty), std::invalid_argument);
}

TEST(NativeLibraryTests, ReportsMissingLibrary) {
  const auto missing = std::filesystem::path(NATIVE_TEST_PLUGIN).parent_path() / "fluora_native_missing";
  ASSERT_TRUE(missing.is_absolute());
  ASSERT_FALSE(std::filesystem::exists(missing));
  EXPECT_THROW(minilang::NativeLibrary{missing}, std::runtime_error);
}

TEST(NativeImportParserTests, DistinguishesNativeImportsAndPreservesOrdinaryImports) {
  const auto parsed = Parser::parseFile(Lexer::tokenize("using native \"math.so\"\nusing \"math.flu\""));
  ASSERT_EQ(parsed.imports.size(), 2u);
  EXPECT_EQ(parsed.imports[0], "math.so");
  EXPECT_TRUE(parsed.nativeImports[0]);
  EXPECT_FALSE(parsed.nativeImports[1]);
  EXPECT_THROW(Parser::parseFile(Lexer::tokenize("using native")), std::invalid_argument);
  EXPECT_THROW(Parser::parseFile(Lexer::tokenize("print 1\nusing native \"math.so\"")), std::invalid_argument);
}

TEST(NativeImportLoaderTests, ResolvesRelativePathsAndDeduplicatesModules) {
  const std::filesystem::path path(NATIVE_TEST_PLUGIN);
  const auto directive = "using native \"" + path.filename().string() + "\"\n";
  auto program = minilang::ProgramLoader::load(directive + directive, {.baseDirectory = path.parent_path()});
  EXPECT_EQ(program.nativeLibraries.size(), 1u);
  EXPECT_NE(program.nativeFunctions.find("nativeEcho"), nullptr);
  const auto empty = minilang::ProgramLoader::load("");
  EXPECT_EQ(empty.nativeFunctions.find("nativeEcho"), nullptr);
}

TEST(NativeImportLoaderTests, ReportsNativeImportContext) {
  try {
    minilang::ProgramLoader::load("using native \"missing.so\"", {.baseDirectory = "/tmp"});
    FAIL() << "Ожидалась ошибка загрузки";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string(error.what()).find("missing.so"), std::string::npos);
    EXPECT_NE(std::string(error.what()).find("Цепочка подключений"), std::string::npos);
  }
}

TEST(NativeLibraryTests, RejectsIncompatibleVersionAndMissingEntryPoint) {
  minilang::NativeFunctionRegistry registry;
  minilang::NativeLibrary badVersion(NATIVE_BAD_VERSION_PLUGIN);
  EXPECT_THROW(badVersion.registerFunctions(registry), std::runtime_error);
  minilang::NativeLibrary noEntry(NATIVE_NO_ENTRY_PLUGIN);
  EXPECT_THROW(noEntry.registerFunctions(registry), std::runtime_error);
  EXPECT_EQ(registry.find("nativeEcho"), nullptr);
}

TEST(NativeImportLoaderTests, RejectsDeclarationConflictBeforeReturningProgram) {
  const std::filesystem::path path(NATIVE_TEST_PLUGIN);
  const auto source = "using native \"" + path.filename().string() + "\"\nfunction nativeEcho(x) ->\nreturn x\nend";
  EXPECT_THROW(minilang::ProgramLoader::load(source, {.baseDirectory = path.parent_path()}), std::runtime_error);
}

TEST(NativeImportParserTests, RecognizesNativeByTokenTypeInsteadOfLexeme) {
  auto tokens = Lexer::tokenize("using native \"math.so\"");
  tokens[1].lexeme = "unused";
  const auto parsed = Parser::parseFile(tokens);
  ASSERT_EQ(parsed.imports.size(), 1u);
  EXPECT_EQ(parsed.imports[0], "math.so");
  EXPECT_TRUE(parsed.nativeImports[0]);

  tokens[1].type = TokenType::Identifier;
  tokens[1].lexeme = "native";
  EXPECT_THROW(Parser::parseFile(tokens), std::invalid_argument);
}

TEST(NativeImportParserTests, ReservesNativeKeywordForImportSyntax) {
  EXPECT_THROW(Parser::parse(Lexer::tokenize("remember native = 1")), std::invalid_argument);
  EXPECT_THROW(Parser::parseFile(Lexer::tokenize("using native native \"math.so\"")), std::invalid_argument);
  EXPECT_THROW(Parser::parseFile(Lexer::tokenize("using native \"\"")), std::invalid_argument);
}

TEST(NativeLibraryTests, RejectsRelativeLibraryPath) {
  EXPECT_THROW(minilang::NativeLibrary("fluora_native_missing"), std::invalid_argument);
}
