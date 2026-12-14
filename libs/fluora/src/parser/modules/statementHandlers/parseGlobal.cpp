#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>

UniquePtr<ast::Statement> StatementParser::parseGlobal() {
  const std::size_t position = context.position();

  if (!context.machine().canUseFunctionControl()) {
    throw std::invalid_argument("global допускается только внутри функции");
  }

  const auto& name = readStatementToken(position + 1, "Ожидалось имя после global");

  return finish(UniquePtr<ast::Statement>(new ast::Global(name.lexeme)), position + 2);
}
