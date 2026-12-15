#include <gtest/gtest.h>

#include "support/AllocationFailure.h"
#include "fluora/loader/programLoader.h"
#include "fluora/runtime/interpreter.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace {
namespace fs = std::filesystem;
using fluora::LoadContext;
using fluora::PreparedProgram;
using fluora::ProgramLoader;

class ProgramLoaderTests : public ::testing::Test {
protected:
  fs::path directory;

  void SetUp() override {
    static std::atomic<unsigned int> sequence{0};
    const auto time = std::chrono::steady_clock::now().time_since_epoch().count();
    directory = fs::temp_directory_path() /
      ("fluora-loader-" + std::to_string(time) + "-" + std::to_string(sequence++));
    ASSERT_TRUE(fs::create_directory(directory));
    directory = fs::canonical(directory);
  }

  void TearDown() override {
    std::error_code error;
    fs::remove_all(directory, error);
  }

  void write(const fs::path& name, const std::string& source) const {
    const auto path = directory / name;
    fs::create_directories(path.parent_path());
    std::ofstream output(path, std::ios::binary);
    output << source;
    output.close();
    ASSERT_TRUE(output) << path;
  }

  PreparedProgram load(const std::string& source) const {
    return ProgramLoader::load(source, LoadContext{.baseDirectory = directory});
  }

  std::string execute(const PreparedProgram& program) const {
    std::ostringstream output;
    Interpreter{}.execute(program.statements, output);
    return output.str();
  }

  std::string errorFor(const std::string& source) const {
    try {
      auto program = load(source);
      ADD_FAILURE() << "Ожидалась ошибка загрузки";
    } catch (const std::runtime_error& error) {
      return error.what();
    }
    return {};
  }
};

TEST_F(ProgramLoaderTests, LoadsOrdinaryAndEmptyProgramsWithoutContext) {
  EXPECT_EQ(ProgramLoader::load("").statements.size(), 0u);
  const auto program = ProgramLoader::load("remember x = 2\nprint x * 3");
  EXPECT_EQ(execute(program), "6.0\n");
  EXPECT_EQ(program.tokens[0].type, TokenType::Remember);
  EXPECT_EQ(program.tokens[program.tokens.size() - 1].type, TokenType::EndOfFile);
}

TEST_F(ProgramLoaderTests, LoadsNestedLibrariesRelativeToTheirFiles) {
  write("lib/constants.flu", "function factor(): 2 end");
  write("lib/math.flu", "using \"constants.flu\"\r\nfunction square(x): x * x * factor() end");
  const auto program = load("using \"lib/math.flu\"\nprint square(5)");
  ASSERT_EQ(program.statements.size(), 3u);
  const auto* first = dynamic_cast<const ast::Function*>(program.statements[0].get());
  ASSERT_NE(first, nullptr);
  EXPECT_EQ(first->name, "factor");
  EXPECT_EQ(execute(program), "50.0\n");
  EXPECT_EQ(program.tokens[0].type, TokenType::Using);
  EXPECT_EQ(program.tokens[1].lexeme, "\"lib/math.flu\"");
}

TEST_F(ProgramLoaderTests, UsesSuppliedMainTextAndSourceDirectory) {
  write("main.flu", "print 0");
  write("math.flu", "function square(x): x * x end");
  const auto program = ProgramLoader::load("using \"math.flu\"\nprint square(5)",
                                          LoadContext{.sourcePath = directory / "main.flu"});
  EXPECT_EQ(execute(program), "25.0\n");
}

TEST_F(ProgramLoaderTests, AcceptsAbsoluteImportsWithoutContext) {
  write("math.flu", "function square(x): x * x end");
  const auto program = ProgramLoader::load("using \"" + (directory / "math.flu").string() +
                                          "\"\nprint square(4)");
  EXPECT_EQ(execute(program), "16.0\n");
}

TEST_F(ProgramLoaderTests, RequiresContextForRelativeImports) {
  EXPECT_THROW(ProgramLoader::load("using \"math.flu\""), std::runtime_error);
  EXPECT_THROW(ProgramLoader::load("", LoadContext{directory / "main.flu", directory}),
               std::runtime_error);
}

TEST_F(ProgramLoaderTests, PreservesDirectiveOrderAndSkipsSharedDependencies) {
  write("common.flu", "function common(): 1 end");
  write("a.flu", "using \"common.flu\"\nfunction a(): return common() end");
  write("b.flu", "using \"common.flu\"\nfunction b(): common() + 1 end");
  const auto program = load("using \"a.flu\"\nusing \"b.flu\"\nprint a() + b()");
  ASSERT_EQ(program.statements.size(), 4u);
  const char* names[] = {"common", "a", "b"};
  for (std::size_t i = 0; i < 3; ++i) {
    const auto* function = dynamic_cast<const ast::Function*>(program.statements[i].get());
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, names[i]);
  }
  EXPECT_EQ(execute(program), "3.0\n");
}

TEST_F(ProgramLoaderTests, CanonicalizesAlternatePathsAndSymbolicLinks) {
  write("lib/my math.flu", "function square(x): x * x end");
  std::error_code error;
  fs::create_symlink(directory / "lib/my math.flu", directory / "alias.flu", error);
  if (error) GTEST_SKIP() << error.message();
  const auto program = load("using \"lib/my math.flu\"\nusing \"lib/../lib/./my math.flu\"\n"
                            "using \"alias.flu\"\nprint square(3)");
  EXPECT_EQ(program.statements.size(), 2u);
  EXPECT_EQ(execute(program), "9.0\n");
}

TEST_F(ProgramLoaderTests, ReportsCompleteCycleAndSelfImport) {
  write("a.flu", "using \"b.flu\"");
  write("b.flu", "using \"a.flu\"");
  const auto message = errorFor("using \"a.flu\"");
  const auto a = fs::canonical(directory / "a.flu").string();
  const auto b = fs::canonical(directory / "b.flu").string();
  EXPECT_NE(message.find("Циклическая зависимость"), std::string::npos);
  EXPECT_NE(message.find(a + " → " + b + " → " + a), std::string::npos);
  write("a.flu", "using \"./a.flu\"");
  EXPECT_NE(errorFor("using \"a.flu\"").find(a + " → " + a), std::string::npos);
}

TEST_F(ProgramLoaderTests, DetectsImportsBackToMainFileBeforeLibraryParsing) {
  write("main.flu", "print 0");
  write("a.flu", "using \"main.flu\"");
  try {
    ProgramLoader::load("using \"a.flu\"", LoadContext{.sourcePath = directory / "main.flu"});
    FAIL() << "Ожидался цикл через основной файл";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string(error.what()).find("Циклическая зависимость"), std::string::npos);
  }
}

TEST_F(ProgramLoaderTests, ReportsMissingFilesAndDirectoriesWithImportChain) {
  write("a.flu", "using \"missing.flu\"");
  const auto message = errorFor("using \"a.flu\"");
  EXPECT_NE(message.find("Ошибка загрузки"), std::string::npos);
  EXPECT_NE(message.find("a.flu → " + (directory / "missing.flu").string()), std::string::npos);
  fs::create_directory(directory / "folder");
  EXPECT_NE(errorFor("using \"folder\"").find("Ожидался обычный файл"), std::string::npos);
}

TEST_F(ProgramLoaderTests, ReportsUnreadableLibrary) {
  write("private.flu", "function f(): 1 end");
  const auto path = directory / "private.flu";
  fs::permissions(path, fs::perms::none);
  std::ifstream probe(path);
  if (probe) GTEST_SKIP() << "Текущий пользователь может читать файл без прав доступа";
  const auto message = errorFor("using \"private.flu\"");
  EXPECT_NE(message.find("Не удалось открыть файл"), std::string::npos);
  EXPECT_NE(message.find("private.flu"), std::string::npos);
}

TEST_F(ProgramLoaderTests, RejectsNullBytesInPaths) {
  std::string source = "using \"math";
  source.push_back('\0');
  source += ".flu\"";
  EXPECT_NE(errorFor(source).find("нулевой байт"), std::string::npos);
}

TEST_F(ProgramLoaderTests, ReportsLexicalAndSyntaxErrorsInLibraries) {
  write("a.flu", "using \"b.flu\"");
  write("b.flu", "function f(): 1. end");
  auto message = errorFor("using \"a.flu\"");
  EXPECT_NE(message.find("Ошибка лексического анализа"), std::string::npos);
  EXPECT_NE(message.find((directory / "b.flu").string()), std::string::npos);
  EXPECT_NE(message.find("a.flu → " + (directory / "b.flu").string()), std::string::npos);
  write("b.flu", "print 1");
  message = errorFor("using \"a.flu\"");
  EXPECT_NE(message.find("Ошибка синтаксического анализа"), std::string::npos);
  EXPECT_NE(message.find("b.flu"), std::string::npos);
}

TEST_F(ProgramLoaderTests, KeepsDuplicateDeclarationsForRuntimeValidation) {
  write("a.flu", "function f(): 1 end");
  write("b.flu", "function f(): 2 end");
  const auto program = load("using \"a.flu\"\nusing \"b.flu\"\nprint f()");
  EXPECT_THROW(execute(program), std::invalid_argument);
}

TEST_F(ProgramLoaderTests, ReloadsFilesAfterSuccessAndFailure) {
  write("a.flu", "function f(): 1 end");
  auto first = load("using \"a.flu\"\nprint f()");
  write("a.flu", "function f(): 2 end");
  EXPECT_EQ(execute(first), "1.0\n");
  EXPECT_EQ(execute(load("using \"a.flu\"\nprint f()")), "2.0\n");
  write("a.flu", "function f(): return + end");
  EXPECT_THROW(load("using \"a.flu\""), std::runtime_error);
  write("a.flu", "function f(): 3 end");
  EXPECT_EQ(execute(load("using \"a.flu\"\nprint f()")), "3.0\n");
}

TEST_F(ProgramLoaderTests, ReloadsChangedTransitiveImportWithSameSizeAndTimestamp) {
  write("lib/wrapper.flu", "using \"leaf.flu\"\nfunction answer(): value end");
  write("lib/leaf.flu", "const value = 1");
  const auto leaf = directory / "lib" / "leaf.flu";
  const auto originalTimestamp = fs::last_write_time(leaf);
  const std::string source = "using \"lib/wrapper.flu\"\nprint answer()";
  const auto previous = load(source);

  write("lib/leaf.flu", "const value = 2");
  fs::last_write_time(leaf, originalTimestamp);
  ASSERT_EQ(fs::last_write_time(leaf), originalTimestamp);

  const auto expectImportedLiteral = [](const PreparedProgram& program, const char* lexeme) {
    ASSERT_GT(program.statements.size(), 0u);
    const auto* declaration = dynamic_cast<const ast::Remember*>(program.statements[0].get());
    ASSERT_NE(declaration, nullptr);
    EXPECT_EQ(declaration->variable, "value");
    const auto* literal = dynamic_cast<const ast::NumberLiteral*>(declaration->right.getRoot());
    ASSERT_NE(literal, nullptr);
    EXPECT_EQ(literal->lexeme, lexeme);
  };
  expectImportedLiteral(load(source), "2");
  expectImportedLiteral(previous, "1");
}

TEST_F(ProgramLoaderTests, ReleasesPartialProgramAndLoadedFilesOnFailure) {
  write("good.flu", "function square(x): x * x end");
  write("bad.flu", "function f(): 1 end\nfunction broken(): return + end");
  const std::string source = "using \"good.flu\"\nusing \"bad.flu\"\nprint 1";
  // Общие таблицы лексера и парсера живут дольше одной загрузки.
  (void)load("");
  std::ptrdiff_t balance = 0;
  bool failed = false;
  {
    test::TrackAllocations guard(balance);
    try { auto program = load(source); }
    catch (const std::runtime_error&) { failed = true; }
  }
  EXPECT_TRUE(failed);
  EXPECT_EQ(balance, 0);
}

TEST_F(ProgramLoaderTests, ReleasesPreparedProgramAfterSuccess) {
  write("a.flu", "function f(): 1 end");
  const std::string source = "using \"a.flu\"\nprint f()";
  // Общие таблицы лексера и парсера живут дольше одной загрузки.
  (void)load("");
  std::ptrdiff_t balance = 0;
  {
    test::TrackAllocations guard(balance);
    auto program = load(source);
  }
  EXPECT_EQ(balance, 0);
}

TEST_F(ProgramLoaderTests, LoadsEmptyLibrariesAndLongDependencyChains) {
  write("empty.flu", "\n\r\n");
  EXPECT_EQ(load("using \"empty.flu\"").statements.size(), 0u);
  for (int i = 0; i < 150; ++i) {
    const auto source = i == 149 ? "function f(): 7 end" :
      "using \"" + std::to_string(i + 1) + ".flu\"";
    write(std::to_string(i) + ".flu", source);
  }
  EXPECT_EQ(execute(load("using \"0.flu\"\nprint f()")), "7.0\n");
}
}

TEST_F(ProgramLoaderTests, CapturesLibraryFailureAndBothCallerLocations) {
  write("math.flu", "function divide(x): 10 / x end");
  const std::string source = "using \"math.flu\"\nfunction calc(x): return divide(x) end\nprint calc(0)";
  write("main.flu", source);
  std::ostringstream output;
  try {
    Interpreter::execute(ProgramLoader::load(source, {.sourcePath = directory / "main.flu"}), output);
    FAIL();
  } catch (const fluora::RuntimeError& error) {
    ASSERT_EQ(error.trace.size(), 3u);
    EXPECT_EQ(error.trace[0].function, "divide");
    EXPECT_EQ(error.trace[0].path, (directory / "math.flu").string());
    EXPECT_EQ(error.trace[0].position.line, 1u);
    EXPECT_EQ(error.trace[0].position.column, 24u);
    EXPECT_EQ(error.trace[1].function, "calc");
    EXPECT_EQ(error.trace[1].path, (directory / "main.flu").string());
    EXPECT_EQ(error.trace[1].position.line, 2u);
    EXPECT_EQ(error.trace[2].path, error.trace[1].path);
    EXPECT_EQ(error.trace[2].position.line, 3u);
    EXPECT_EQ(error.trace[2].position.column, 7u);
  }
}
