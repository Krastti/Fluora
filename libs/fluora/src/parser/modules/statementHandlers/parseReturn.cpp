#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseReturn() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  if (!context.machine().canUseFunctionControl()) throw std::invalid_argument("return допустим только внутри функции");
  if (position + 1 >= tokens.size() || context.at(position + 1).type == TokenType::Newline ||
      context.at(position + 1).type == TokenType::End || context.at(position + 1).type == TokenType::EndOfFile) {
    throw std::invalid_argument("Ожидалось выражение после return");
  }
  context.moveTo(position + 1);
  auto value = expressions.parseEquality();
  return finish(UniquePtr<ast::Statement>(new ast::Return(std::move(value))), context.position());
}
