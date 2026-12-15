#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>

UniquePtr<ast::Statement> StatementParser::parseTryHeader() {
  const std::size_t position = context.position();
  if (position != 0 && context.at(position - 1).type != TokenType::Newline) {
    throw std::invalid_argument("try должен начинаться с новой строки");
  }
  readStatementToken(position + 1, "Ожидался перевод строки после try");
  context.moveTo(position + 2);
  return UniquePtr<ast::Statement>(new ast::TryExcept);
}
