#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseDeclaration() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  const bool isConstant = context.at(position).type == TokenType::Const;
  const Token& name = context.requireToken(position + 1, TokenType::Identifier,
                                  "Ожидалось имя после remember или const");
  std::size_t next = position + 2;
  if (context.at(next).type == TokenType::LeftBracket) {
    if (isConstant) throw std::invalid_argument("Константные массивы не поддерживаются");
    context.moveTo(next + 1);
    Optional<ast::ExpressionTree> size;
    if (context.at(context.position()).type != TokenType::RightBracket) size = expressions.parseEquality();
    context.requireToken(context.position(), TokenType::RightBracket, "Ожидалась ]");
    if (size.has_value() && context.at(context.position() + 1).type != TokenType::Equals) {
      context.moveTo(context.position() + 1);
      requireStatementEnd();
      return finish(UniquePtr<ast::Statement>(
        new ast::ArrayDeclaration(name.lexeme, std::move(size), {})), context.position());
    }
    context.requireToken(context.position() + 1, TokenType::Equals, "Ожидался =");
    context.moveTo(context.position() + 2);
    Array<ast::ExpressionTree> values;
    if (context.at(context.position()).type == TokenType::LeftBrace) {
      context.moveTo(context.position() + 1);
      if (context.at(context.position()).type != TokenType::RightBrace) {
        while (true) {
          values.push_back(expressions.parseEquality());
          if (context.at(context.position()).type != TokenType::Comma) break;
          context.moveTo(context.position() + 1);
        }
      }
      context.requireToken(context.position(), TokenType::RightBrace, "Ожидалась }");
      context.moveTo(context.position() + 1);
    } else {
      values.push_back(expressions.parseEquality());
    }
    return finish(UniquePtr<ast::Statement>(
      new ast::ArrayDeclaration(name.lexeme, std::move(size), std::move(values))), context.position());
  }
  if (!isConstant && context.at(next).type == TokenType::Dot) {
    context.moveTo(position + 1);
    auto target = expressions.parseOperand();
    while (next < tokens.size() && context.at(next).type == TokenType::Dot) {
      const auto& field = context.requireToken(next + 1, TokenType::Identifier,
                                       "Ожидалось имя поля после точки");
      target = ast::ExpressionTree::makeField(std::move(target), field.lexeme);
      next += 2;
    }
    context.requireToken(next, TokenType::Equals, "Ожидался знак = после поля");
    context.moveTo(next + 1);
    auto value = expressions.parseEquality();
    return finish(UniquePtr<ast::Statement>(
      new ast::FieldAssignment(std::move(target), std::move(value))), context.position());
  }
  context.requireToken(position + 2, TokenType::Equals,
               "Ожидался знак = после имени переменной");
  context.moveTo(position + 3);
  auto value = expressions.parseEquality();

  return finish(UniquePtr<ast::Statement>(
    new ast::Remember(name.lexeme, std::move(value), TokenType::Equals, isConstant)), context.position());
}
