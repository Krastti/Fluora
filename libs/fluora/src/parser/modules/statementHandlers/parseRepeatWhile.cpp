#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseRepeatWhileHeader() {
  const std::size_t position = context.position();
  const TokenType firstConditionToken = context.at(position + 1).type;
  if (firstConditionToken == TokenType::Do || firstConditionToken == TokenType::End ||
      firstConditionToken == TokenType::Newline || firstConditionToken == TokenType::EndOfFile) {
    throw std::invalid_argument("Ожидалось условие после while");
  }

  context.moveTo(position + 1);
  auto condition = expressions.parseEquality();
  readStatementToken(context.position(), "Ожидался do после условия while");

  context.moveTo(context.position() + 1);
  return UniquePtr<ast::Statement>(
    new ast::RepeatWhile(std::move(condition), {}));
}
