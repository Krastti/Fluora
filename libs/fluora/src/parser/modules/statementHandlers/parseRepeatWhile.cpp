#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseRepeatWhileHeader() {
  const std::size_t position = context.position();
  readStatementToken(position + 1, "Ожидался while после repeat");

  const TokenType firstConditionToken = context.at(position + 2).type;
  if (firstConditionToken == TokenType::Newline || firstConditionToken == TokenType::EndOfFile) {
    throw std::invalid_argument("Ожидалось условие после repeat while");
  }

  context.moveTo(position + 2);
  auto condition = expressions.parseEquality();
  readStatementToken(context.position(), "Ожидался перевод строки после условия repeat while");

  context.moveTo(context.position() + 1);
  return UniquePtr<ast::Statement>(
    new ast::RepeatWhile(std::move(condition), {}));
}
