#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace {
bool isUpdateOperator(const TokenType type) {
  return type == TokenType::Increment || type == TokenType::Decrement;
}
}

UniquePtr<ast::Statement> StatementParser::parseUpdate() {
  const std::size_t position = context.position();

  if (context.at(position).type == TokenType::Identifier) {
    readStatementToken(position, "Ожидалось имя переменной");

    if (context.at(position + 1).type == TokenType::LeftBracket) {
      readStatementToken(position + 1, "Ожидалась [");
      context.moveTo(position + 2);

      auto index = expressions.parseEquality();

      readStatementToken(context.position(), "Ожидалась ]");
      readStatementToken(context.position() + 1, "Ожидался =");

      context.moveTo(context.position() + 2);

      auto right = expressions.parseEquality();

      return finish(UniquePtr<ast::Statement>(
        new ast::IndexAssignment(context.at(position).lexeme, std::move(index), std::move(right))), context.position());
    }

    const TokenType operation = context.at(position + 1).type;

    if (operation == TokenType::PlusEquals || operation == TokenType::MinusEquals) {
      readStatementToken(position + 1, "Ожидался оператор присваивания");
      context.moveTo(position + 2);

      auto value = expressions.parseEquality();

      return finish(UniquePtr<ast::Statement>(
          new ast::Remember(context.at(position).lexeme, std::move(value), operation)), context.position());
    }

    if (context.at(position).lexeme == "writeText" && operation == TokenType::LeftParen) {
      context.moveTo(position);
      auto call = expressions.parsePrimary();
      return finish(UniquePtr<ast::Statement>(new ast::UpdateStatement(std::move(call))), context.position());
    }

    if (!isUpdateOperator(operation)) {
      throw std::invalid_argument("Ожидался оператор изменения переменной после имени");
    }
  }
  context.moveTo(position);
  auto update = expressions.parseUnary();
  return finish(UniquePtr<ast::Statement>(new ast::UpdateStatement(std::move(update))), context.position());
}
