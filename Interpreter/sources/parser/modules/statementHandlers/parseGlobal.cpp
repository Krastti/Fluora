#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>

UniquePtr<ast::Statement> StatementParser::parseGlobal() const {
  const std::size_t position = context.position();
  if (!context.machine().canUseFunctionControl()) throw std::invalid_argument("global допускается только внутри функции");
  const auto& name = context.requireToken(position + 1, TokenType::Identifier,
                                         "Ожидалось имя после global");
  return finish(UniquePtr<ast::Statement>(new ast::Global(name.lexeme)), position + 2);
}
