#include "BenchmarkSupport.h"
#include "fluora/loader/programLoader.h"

namespace minilang::bench {
namespace {
TEST(LoaderBenchmarks, EditorTextWithoutImports) {
  PreparedProgram result;
  measure([&] { result = ProgramLoader::load("print 2 + 3\n"); }, [&] {
    ASSERT_EQ(result.statements.size(), 1u);
    ASSERT_EQ(result.tokens.size(), 6u);
    std::ostringstream output;
    Interpreter::execute(result.statements, output);
    ASSERT_EQ(output.str(), "5.0\n");
  }, "loadEditorText");
}

TEST(LoaderBenchmarks, NestedDiamondImportsAndCanonicalDuplicates) {
  TemporaryDirectory files;
  files.write("common.flu", "const base = 2\n");
  files.write("sub/left.flu", "using \"../common.flu\"\nfunction left() -> base + 1 end\n");
  files.write("right.flu", "using \"common.flu\"\nfunction right() -> base + 2 end\n");
  const std::string source = "using \"sub/left.flu\"\nusing \"right.flu\"\nusing \"./common.flu\"\nprint left() + right()\n";
  const auto main = files.write("main.flu", source);
  PreparedProgram result;
  measure([&] { result = ProgramLoader::load(source, {.sourcePath = main}); }, [&] {
    ASSERT_EQ(result.statements.size(), 4u);
    std::ostringstream output;
    Interpreter::execute(result.statements, output);
    ASSERT_EQ(output.str(), "7.0\n");
  }, "loadDiamondImports");
}

TEST(LoaderBenchmarks, AbsoluteAndBaseDirectoryImports) {
  TemporaryDirectory files;
  const auto library = files.write("lib.flu", "remember x = 4\n");
  for (const auto& source : {std::string("using \"lib.flu\"\nprint x"),
                            "using \"" + library.generic_string() + "\"\nprint x"}) {
    PreparedProgram result;
    measure([&] { result = ProgramLoader::load(source, {.baseDirectory = files.path}); }, [&] {
      ASSERT_EQ(result.statements.size(), 2u);
      std::ostringstream output;
      Interpreter::execute(result.statements, output);
      ASSERT_EQ(output.str(), "4.0\n");
    }, source.starts_with("using \"lib.flu") ? "loadRelativeImport" : "loadAbsoluteImport");
  }
}

TEST(LoaderBenchmarks, DeepChain) {
  TemporaryDirectory files;
  for (int i = 0; i < 64; ++i) {
    files.write(std::to_string(i) + ".flu", (i == 63 ? "" : "using \"" + std::to_string(i + 1) + ".flu\"\n") +
      "const x" + std::to_string(i) + " = " + std::to_string(i) + "\n");
  }
  PreparedProgram result;
  measure([&] { result = ProgramLoader::load("using \"0.flu\"\nprint x63", {.baseDirectory = files.path}); }, [&] {
    ASSERT_EQ(result.statements.size(), 65u);
    std::ostringstream output;
    Interpreter::execute(result.statements, output);
    ASSERT_EQ(output.str(), "63.0\n");
  }, "load64LibraryChain");
}

TEST(LoaderBenchmarks, CyclicMissingAndDirectoryImports) {
  TemporaryDirectory files;
  files.write("a.flu", "using \"b.flu\"\n");
  files.write("b.flu", "using \"a.flu\"\n");
  measureError<std::runtime_error>([&] { ProgramLoader::load("using \"a.flu\"", {.baseDirectory = files.path}); }, "Циклическая зависимость", "rejectImportCycle");
  measureError<std::runtime_error>([&] { ProgramLoader::load("using \"missing.flu\"", {.baseDirectory = files.path}); }, "Цепочка подключений", "rejectMissingImport");
  measureError<std::runtime_error>([&] { ProgramLoader::load("using \".\"", {.baseDirectory = files.path}); }, "обычный файл", "rejectDirectoryImport");
  measureError<std::runtime_error>([&] { ProgramLoader::load("using \"a.flu\""); }, "базовый каталог", "rejectMissingBaseDirectory");
  measureError<std::runtime_error>([&] { ProgramLoader::load("", {.sourcePath = files.path / "a.flu", .baseDirectory = files.path}); }, "либо", "rejectConflictingLoadOptions");
}

TEST(LoaderBenchmarks, ImportedLexerAndParserDiagnostics) {
  TemporaryDirectory files;
  files.write("lexer.flu", "@");
  files.write("parser.flu", "remember = 1");
  files.write("executable.flu", "print 1");
  for (const auto* name : {"lexer.flu", "parser.flu", "executable.flu"}) {
    const std::string source = std::string("using \"") + name + '"';
    measureError<std::runtime_error>([&] { ProgramLoader::load(source, {.baseDirectory = files.path}); }, name, std::string("rejectImported:") + name);
  }
  std::string source = "using \"a";
  source.push_back('\0');
  source += "b\"";
  measureError<std::runtime_error>([&] { ProgramLoader::load(source, {.baseDirectory = files.path}); }, "нулевой байт", "rejectNulImportPath");
}

TEST(LoaderBenchmarks, ReadsChangedLibraryOnEveryLoad) {
  TemporaryDirectory files;
  files.write("lib.flu", "const x = 1");
  auto previous = ProgramLoader::load("using \"lib.flu\"", {.baseDirectory = files.path});
  files.write("lib.flu", "const x = 2");
  PreparedProgram result;
  measure([&] { result = ProgramLoader::load("using \"lib.flu\"\nprint x", {.baseDirectory = files.path}); }, [&] {
    std::ostringstream output;
    Interpreter::execute(result.statements, output);
    ASSERT_EQ(output.str(), "2.0\n");
  }, "reloadChangedLibrary");
}
}
}

namespace minilang::bench {
TEST(LoaderBenchmarks, SymbolicLinkAliasLoadedOnce) {
  TemporaryDirectory files;
  const auto original = files.write("original.flu", "const x = 1");
  std::error_code error;
  std::filesystem::create_symlink(original, files.path / "alias.flu", error);
  if (error) GTEST_SKIP() << error.message();
  PreparedProgram result;
  measure([&] { result = ProgramLoader::load("using \"original.flu\"\nusing \"alias.flu\"", {.baseDirectory = files.path}); }, [&] {
    ASSERT_EQ(result.statements.size(), 1u);
  }, "deduplicateSymlinkImport");
}

TEST(LoaderBenchmarks, MainSelfImportDetected) {
  TemporaryDirectory files;
  const auto main = files.write("main.flu", "using \"main.flu\"");
  measureError<std::runtime_error>([&] { ProgramLoader::load("using \"main.flu\"", {.sourcePath = main}); }, "Циклическая зависимость", "rejectSelfImport");
}
}
