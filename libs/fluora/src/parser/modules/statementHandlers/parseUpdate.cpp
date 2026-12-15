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
      context.moveTo(context.position() + 1);
      auto additionalIndices = expressions.parseAdditionalIndices();
      readStatementToken(context.position(), "Ожидался =");
      context.moveTo(context.position() + 1);

      auto right = expressions.parseEquality();

      return finish(UniquePtr<ast::Statement>(
        new ast::IndexAssignment(context.at(position).lexeme, std::move(index), std::move(right),
                                 std::move(additionalIndices))), context.position());
    }

    const TokenType operation = context.at(position + 1).type;

    if (operation == TokenType::Dot) return parseFieldAssignment(position);

    if (operation == TokenType::Equals || operation == TokenType::PlusEquals || operation == TokenType::MinusEquals) {
      readStatementToken(position + 1, "Ожидался оператор присваивания");
      context.moveTo(position + 2);

      auto value = expressions.parseEquality();

      const auto write = operation == TokenType::Equals ? ast::VariableWrite::Assignment : ast::VariableWrite::Legacy;
      return finish(UniquePtr<ast::Statement>(
        new ast::Remember(context.at(position).lexeme, std::move(value), operation, false, write)), context.position());
    }

    if (operation == TokenType::LeftParen) {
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

UniquePtr<ast::Statement> StatementParser::parseFieldAssignment(const std::size_t position) {
  const auto& tokens = context.tokens();
  std::size_t next = position + 1;
  context.moveTo(position);
  auto target = expressions.parseOperand();
  while (next < tokens.size() && context.at(next).type == TokenType::Dot) {
    readStatementToken(next, "Ожидалась точка перед именем поля");
    const auto& field = readStatementToken(next + 1, "Ожидалось имя поля после точки");
    target = ast::ExpressionTree::makeField(std::move(target), field.lexeme);
    next += 2;
  }
  readStatementToken(next, "Ожидался знак = после поля");
  context.moveTo(next + 1);
  auto value = expressions.parseEquality();
  return finish(UniquePtr<ast::Statement>(
    new ast::FieldAssignment(std::move(target), std::move(value))), context.position());
}
