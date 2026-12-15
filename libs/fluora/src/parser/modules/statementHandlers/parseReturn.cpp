#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseReturn() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  if (!context.machine().canUseFunctionControl()) throw std::invalid_argument("return допустим только внутри функции");
  std::size_t next = position + 1;
  if (context.at(next).type == TokenType::Newline || context.at(next).type == TokenType::End) {
    while (next < tokens.size() && context.at(next).type == TokenType::Newline) ++next;
    if (!context.machine().inFunctionBody() || context.at(next).type != TokenType::End) {
      throw std::invalid_argument("Пустой return допустим только в конце тела функции");
    }
    return finish(UniquePtr<ast::Statement>(new ast::Return({})), next);
  }
  context.moveTo(position + 1);
  auto value = expressions.parseEquality();
  return finish(UniquePtr<ast::Statement>(new ast::Return(std::move(value))), context.position());
}
