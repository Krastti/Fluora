#ifndef DATASTRUCTURES_PARSER_H
#define DATASTRUCTURES_PARSER_H

#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include "fluora/ast/statements.h"
#include "fluora/lexer/token.h"

#include <cstddef>
#include <initializer_list>
#include <string>

// Собирает дерево программы из токенов.
class Parser {
public:
  enum class SourceKind {
    Main, Library
  };

  struct ParsedFile {
    Array<std::string> imports;
    Array<bool> nativeImports;
    Array<UniquePtr<ast::Statement>> statements;
  };

  static ParsedFile parseFile(const Array<Token>& tokens, SourceKind kind = SourceKind::Main);

  static Array<UniquePtr<ast::Statement>> parse(const Array<Token>& tokens);

};

#endif //DATASTRUCTURES_PARSER_H
