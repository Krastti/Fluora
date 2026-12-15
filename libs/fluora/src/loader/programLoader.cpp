// ReSharper disable CppUseStructuredBinding
#include "fluora/loader/programLoader.h"

#include "fluora/lexer/lexer.h"
#include "fluora/native/errors/nativeError.h"

#include <cstddef>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace fluora {
namespace fs = std::filesystem;
namespace {
// Итеративный обход сохраняет источник каждого узла без изменения AST
void mapSources(const ast::Statement& root, const std::string& path, Dict<const void*, std::string>& sources) {
  Stack<const ast::Statement*> statements;
  Stack<const ast::Expr*> expressions;
  statements.push(&root);
  const auto tree = [&](const ast::ExpressionTree& value) { if (value.getRoot()) expressions.push(value.getRoot()); };
  const auto block = [&](const Array<UniquePtr<ast::Statement>>& body) { for (const auto& value : body) if (value) statements.push(value.get()); };
  while (!statements.empty()) {
    const auto* node = statements.top(); statements.pop(); sources.insert(node, path);
    if (const auto* n = dynamic_cast<const ast::Remember*>(node)) tree(n->right);
    else if (const auto* n = dynamic_cast<const ast::Print*>(node)) tree(n->forOutput);
    else if (const auto* n = dynamic_cast<const ast::TryExcept*>(node)) { block(n->body); block(n->handler); }
    else if (const auto* n = dynamic_cast<const ast::Throw*>(node)) tree(n->expression);
    else if (const auto* n = dynamic_cast<const ast::Return*>(node)) tree(n->expression);
    else if (const auto* n = dynamic_cast<const ast::UpdateStatement*>(node)) tree(n->expression);
    else if (const auto* n = dynamic_cast<const ast::FieldAssignment*>(node)) { tree(n->target); tree(n->right); }
    else if (const auto* n = dynamic_cast<const ast::IndexAssignment*>(node)) {
      tree(n->index);
      for (const auto& index : n->additionalIndices) tree(index);
      tree(n->right);
    }
    else if (const auto* n = dynamic_cast<const ast::ArrayDeclaration*>(node)) { if (n->size.has_value()) tree(n->size.value()); for (const auto& t : n->initializers) tree(t); }
    else if (const auto* n = dynamic_cast<const ast::StructDeclaration*>(node)) { for (const auto& t : n->defaults) tree(t); }
    else if (const auto* n = dynamic_cast<const ast::Function*>(node)) { tree(n->result); block(n->body); }
    else if (const auto* n = dynamic_cast<const ast::When*>(node)) { tree(n->condition); block(n->thenBranch); block(n->otherwiseBranch); }
    else if (const auto* n = dynamic_cast<const ast::RepeatWhile*>(node)) { tree(n->condition); block(n->body); }
    else if (const auto* n = dynamic_cast<const ast::For*>(node)) { tree(n->stop); block(n->body); }
  }
  while (!expressions.empty()) {
    const auto* node = expressions.top(); expressions.pop(); sources.insert(node, path);
    if (const auto* n = dynamic_cast<const ast::Call*>(node)) { for (const auto& t : n->arguments) tree(t); }
    else if (const auto* n = dynamic_cast<const ast::Binary*>(node)) { expressions.push(n->leftOperand()); expressions.push(n->rightOperand()); }
    else if (const auto* n = dynamic_cast<const ast::FieldAccess*>(node)) expressions.push(n->object());
    else if (const auto* n = dynamic_cast<const ast::IndexAccess*>(node)) {
      expressions.push(n->index());
      for (const auto& index : n->additionalIndices) tree(index);
    } else if (const auto* n = dynamic_cast<const ast::ArrayInitializer*>(node)) {
      for (const auto& element : n->elements) tree(element);
    }
  }
}
}


[[noreturn]] void LoadState::fail(const std::string& stage, const std::string& path, const std::string& reason) const {
  std::string message = "Ошибка " + stage + " в " + path + ": " + reason;

  message += "\nЦепочка подключений: ";
  for (std::size_t i = 0; i < chain.size(); ++i) {
    if (i != 0) message += " → ";
    message += chain[i];
  }
  if (chain.size() == 0 || chain[chain.size() - 1] != path) {
    if (chain.size() != 0) message += " → ";
    message += path;
  }
  for (auto position = message.find('\0'); position != std::string::npos;
       position = message.find('\0', position + 2)) {
    message.replace(position, 1, "\\0");
  }
  throw std::runtime_error(message);
}

fs::path LoadState::canonicalFile(const fs::path& path) const {
  if (path.string().find('\0') != std::string::npos) {
    fail("загрузки", path.string(), "Путь содержит нулевой байт");
  }

  std::error_code error;
  auto canonical = fs::canonical(path, error);

  if (error) fail("загрузки", path.string(), "Не удалось разрешить путь: " + error.message());

  if (!fs::is_regular_file(canonical, error)) {
    fail("загрузки", canonical.string(), "Ожидался обычный файл");
  }
  return canonical;
}

Parser::ParsedFile LoadState::parse(const std::string& source, const std::string& path, const Parser::SourceKind kind, Array<Token>& tokens) const {
  try {
    tokens = Lexer::tokenize(source);
  } catch (const std::invalid_argument& error) {
    fail("лексического анализа", path, error.what());
  }

  try {
    return Parser::parseFile(tokens, kind);
  } catch (const std::invalid_argument& error) {
    fail("синтаксического анализа", path, error.what());
  }
}

std::string LoadState::read(const fs::path& path) const {
  std::ifstream input(path, std::ios::binary);

  if (!input) fail("загрузки", path.string(), "Не удалось открыть файл");

  try {
    const std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());

    if (input.bad()) fail("загрузки", path.string(), "Не удалось прочитать файл");

    return source;
  } catch (const std::ios_base::failure& error) {
    fail("загрузки", path.string(), "Не удалось прочитать файл: " + std::string(error.what()));
  }
}

void LoadState::loadImport(const std::string& import, const fs::path& directory, const bool native) {
  const fs::path requested(import);

  if (requested.is_relative() && directory.empty()) {
    fail("загрузки", import, "Для относительного пути нужен путь исходного файла или базовый каталог");
  }

  const auto path = canonicalFile(requested.is_absolute() ? requested : directory / requested);
  const auto key = path.string();

  if (native) {
    if (nativeFiles.containsKey(key)) return;
    try {
      UniquePtr<NativeLibrary> library(new NativeLibrary(path));
      library->registerFunctions(program.nativeFunctions);
      program.nativeLibraries.push_back(std::move(library));
      nativeFiles.insert(key, true);
    } catch (const NativeError& error) {
      try { fail("загрузки native-библиотеки", key, error.what()); }
      catch (const std::runtime_error& contextual) { throw NativeError(error.originalStatus, contextual.what()); }
    } catch (const std::exception& error) {
      fail("загрузки native-библиотеки", key, error.what());
    }
    return;
  }

  const auto* state = files.find(key);
  const auto transition = FileLoadMachine::transition(
    state ? *state : FileLoadState::Unvisited, FileLoadEvent::Discover);
  if (transition.action == FileLoadMachine::Action::Skip) return;
  if (transition.action == FileLoadMachine::Action::Cycle) {
    chain.push_back(key);
    fail("загрузки", key, "Циклическая зависимость");
  }
  chain.push_back(key);
  files.insert(key, transition.state);

  Array<Token> tokens;
  auto parsed = parse(read(path), key, Parser::SourceKind::Library, tokens);

  pending.push(FileFrame{.path = path, .directory = path.parent_path(), .parsed = std::move(parsed)});
}

PreparedProgram LoadState::loadProgram(const std::string& source, const LoadContext& context) {
  if (!context.sourcePath.empty() && !context.baseDirectory.empty()) {
    fail("загрузки", context.sourcePath.string(), "Задайте путь исходного файла либо базовый каталог");
  }

  fs::path path;
  fs::path directory;

  if (!context.sourcePath.empty()) {
    path = canonicalFile(context.sourcePath);
    directory = path.parent_path();
    files.insert(path.string(), FileLoadMachine::transition(
      FileLoadState::Unvisited, FileLoadEvent::Discover).state);
  } else if (!context.baseDirectory.empty()) {
    std::error_code error;
    directory = fs::absolute(context.baseDirectory, error);
    if (error) fail("загрузки", context.baseDirectory.string(), error.message());
  }

  const auto label = path.empty() ? std::string("<редактор>") : path.string();
  chain.push_back(label);

  auto parsed = parse(source, label, Parser::SourceKind::Main, program.tokens);
  pending.push(FileFrame{.path = path, .directory = directory, .parsed = std::move(parsed)});

  while (!pending.empty()) {
    auto& frame = pending.top();

    if (frame.nextImport < frame.parsed.imports.size()) {
      const auto index = frame.nextImport++;
      const auto& import = frame.parsed.imports[index];
      loadImport(import, frame.directory, frame.parsed.nativeImports[index]);
      continue;
    }
    for (auto & statement : frame.parsed.statements) {
      if (statement) mapSources(*statement, frame.path.empty() ? label : frame.path.string(), program.sources);
      program.statements.push_back(std::move(statement));
    }
    if (!frame.path.empty()) {
      auto& state = files.at(frame.path.string());
      state = FileLoadMachine::transition(state, FileLoadEvent::Finish).state;
    }
    pending.pop();
    chain.pop_back();
  }
  for (const auto& statement : program.statements) {
    std::string name;
    if (const auto* function = dynamic_cast<const ast::Function*>(statement.get())) name = function->name;
    if (const auto* structure = dynamic_cast<const ast::StructDeclaration*>(statement.get())) name = structure->name;
    if (!name.empty() && program.nativeFunctions.find(name)) {
      fail("загрузки", label, "Имя объявления конфликтует с native-функцией: " + name);
    }
  }
  return std::move(program);
}

PreparedProgram ProgramLoader::load(const std::string& source, const LoadContext& context) {
  return ProgramLoader{}.loadProgram(source, context);
}

}
