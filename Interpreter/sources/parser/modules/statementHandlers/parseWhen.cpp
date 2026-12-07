#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseWhen() const {
  const std::size_t position = context.position();
  const TokenType firstConditionToken = context.at(position + 1).type;
  if (firstConditionToken == TokenType::Newline || firstConditionToken == TokenType::EndOfFile) {
    throw std::invalid_argument("Ожидалось условие после when");
  }

  context.moveTo(position + 1);
  auto condition = expressions.parseEquality();
  context.requireToken(context.position(), TokenType::Newline,
               "Ожидался перевод строки после условия when");

  context.moveTo(context.position() + 1);
  ParseContextMachine::Guard guard(context.machine(), ContextFrame::BlockKind::When);
  auto thenBranch = parseBody({TokenType::Otherwise, TokenType::End}, "when");
  std::size_t endPosition = context.position();

  Array<UniquePtr<ast::Statement>> otherwiseBranch;
  if (context.at(endPosition).type == TokenType::Otherwise) {
    context.requireToken(endPosition + 1, TokenType::Newline,
                 "Ожидался перевод строки после otherwise");

    context.moveTo(endPosition + 2);
    auto branch = parseBody({TokenType::End}, "when");
    otherwiseBranch = std::move(branch);
    endPosition = context.position();
  }

  context.requireToken(endPosition, TokenType::End, "Ожидался end для блока when");
  return finish(UniquePtr<ast::Statement>(
    new ast::When(std::move(condition), std::move(thenBranch),
                  std::move(otherwiseBranch))), endPosition + 1);
}
