#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parsePrint() const {
  const std::size_t position = context.position();
  context.moveTo(position + 1);
  auto value = expressions.parseEquality();
  return finish(UniquePtr<ast::Statement>(
    new ast::Print(std::move(value))), context.position());
}
