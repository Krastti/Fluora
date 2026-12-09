#include <gtest/gtest.h>

#include "fluora/loader/loadState.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {
// Открываем защищённые методы для отдельных проверок загрузчика.
class LoadStateProbe : public minilang::LoadState {
public:
  using LoadState::canonicalFile;
  using LoadState::loadImport;
  using LoadState::read;

  bool hasPendingFile() const { return !pending.empty(); }
  const minilang::FileFrame& pendingFile() const { return pending.top(); }
};

class BasicLoaderMethods : public testing::Test {
protected:
  std::filesystem::path directory;
  std::filesystem::path library;
  LoadStateProbe loader;

  void SetUp() override {
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    directory = std::filesystem::temp_directory_path() / ("minilang-basic-" + std::to_string(id));
    ASSERT_TRUE(std::filesystem::create_directory(directory));
    library = directory / "lib.flu";
    std::ofstream file(library);
    file << "function f() -> 2 end";
    ASSERT_TRUE(file.good());
  }

  void TearDown() override {
    std::error_code error;
    std::filesystem::remove_all(directory, error);
  }
};
}

TEST_F(BasicLoaderMethods, CanonicalFileResolvesExistingFile) {
  EXPECT_EQ(loader.canonicalFile(library), std::filesystem::canonical(library));
}

TEST_F(BasicLoaderMethods, CanonicalFileRejectsMissingFile) {
  EXPECT_THROW(static_cast<void>(loader.canonicalFile(directory / "missing.flu")), std::runtime_error);
}

TEST_F(BasicLoaderMethods, ReadReturnsFileContents) {
  EXPECT_EQ(loader.read(library), "function f() -> 2 end");
}

TEST_F(BasicLoaderMethods, ReadRejectsMissingFile) {
  EXPECT_THROW(static_cast<void>(loader.read(directory / "missing.flu")), std::runtime_error);
}

TEST_F(BasicLoaderMethods, LoadImportAddsOnePendingFile) {
  loader.loadImport("lib.flu", directory);
  ASSERT_TRUE(loader.hasPendingFile());
  EXPECT_EQ(loader.pendingFile().path, std::filesystem::canonical(library));
  EXPECT_EQ(loader.pendingFile().parsed.statements.size(), 1u);
}
