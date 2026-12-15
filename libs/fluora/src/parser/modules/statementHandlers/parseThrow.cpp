#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseThrow() const {
  const std::size_t position = context.position();
  const TokenType type = context.at(position + 1).type;
  if (type == TokenType::Newline || type == TokenType::EndOfFile || type == TokenType::End) {
    throw std::invalid_argument("После throw ожидалось выражение");
  }

  context.moveTo(position + 1);
  auto message = expressions.parseEquality();
  return finish(UniquePtr<ast::Statement>(new ast::Throw(std::move(message))), context.position());
}
