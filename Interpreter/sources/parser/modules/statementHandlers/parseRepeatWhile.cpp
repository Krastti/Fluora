#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseRepeatWhile() const {
  const std::size_t position = context.position();
  context.requireToken(position + 1, TokenType::While, "Ожидался while после repeat");

  const TokenType firstConditionToken = context.at(position + 2).type;
  if (firstConditionToken == TokenType::Newline || firstConditionToken == TokenType::EndOfFile) {
    throw std::invalid_argument("Ожидалось условие после repeat while");
  }

  context.moveTo(position + 2);
  auto condition = expressions.parseEquality();
  context.requireToken(context.position(), TokenType::Newline,
               "Ожидался перевод строки после условия repeat while");

  context.moveTo(context.position() + 1);
  ParseContextMachine::Guard guard(context.machine(), ContextFrame::BlockKind::Loop);
  auto body = parseBody({TokenType::End}, "repeat while");
  return finish(UniquePtr<ast::Statement>(
    new ast::RepeatWhile(std::move(condition), std::move(body))), context.position() + 1);
}
