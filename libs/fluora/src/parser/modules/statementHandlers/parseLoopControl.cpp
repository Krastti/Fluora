#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <string>

UniquePtr<ast::Statement> StatementParser::parseLoopControl() const {
  const std::size_t position = context.position();
  const bool isBreak = context.at(position).type == TokenType::Break;

  if (!context.machine().canUseLoopControl()) {
    throw std::invalid_argument(std::string(isBreak ? "break" : "continue") + " допустим только внутри цикла");
  }
  context.moveTo(position + 1);
  requireStatementEnd();

  if (isBreak) return finish(UniquePtr<ast::Statement>(new ast::BreakStatement()), position + 1);

  return finish(UniquePtr<ast::Statement>(new ast::ContinueStatement()), position + 1);
}
