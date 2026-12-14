#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseDeclaration() {
  const std::size_t position = context.position();
  const bool isConstant = context.at(position).type == TokenType::Const;
  const Token& name = readStatementToken(position + 1, "Ожидалось имя после remember или const");
  const TokenType nextType = context.at(position + 2).type;

  if (nextType == TokenType::LeftBracket) {
    return parseArrayDeclaration(name, isConstant);
  }
  if (!isConstant && nextType == TokenType::Dot) {
    return parseFieldAssignment(position);
  }

  readStatementToken(position + 2, "Ожидался знак = после имени переменной");
  context.moveTo(position + 3);
  auto value = expressions.parseEquality();

  return finish(UniquePtr<ast::Statement>(
    new ast::Remember(name.lexeme, std::move(value), TokenType::Equals, isConstant)), context.position());
}

UniquePtr<ast::Statement> StatementParser::parseArrayDeclaration(const Token& name, const bool isConstant) {
  const std::size_t next = context.position() + 2;
  readStatementToken(next, "Ожидалась [");
  if (isConstant) throw std::invalid_argument("Константные массивы не поддерживаются");
  context.moveTo(next + 1);

  Optional<ast::ExpressionTree> size;
  if (context.at(context.position()).type != TokenType::RightBracket) {
    size = expressions.parseEquality();
  }
  readStatementToken(context.position(), "Ожидалась ]");
  if (size.has_value() && context.at(context.position() + 1).type != TokenType::Equals) {
    context.moveTo(context.position() + 1);
    requireStatementEnd();
    return finish(UniquePtr<ast::Statement>(
      new ast::ArrayDeclaration(name.lexeme, std::move(size), {})), context.position());
  }

  readStatementToken(context.position() + 1, "Ожидался =");
  context.moveTo(context.position() + 2);
  auto values = parseArrayInitializer();

  return finish(UniquePtr<ast::Statement>(
    new ast::ArrayDeclaration(name.lexeme, std::move(size), std::move(values))), context.position());
}

Array<ast::ExpressionTree> StatementParser::parseArrayInitializer() {
  Array<ast::ExpressionTree> values;
  if (context.at(context.position()).type != TokenType::LeftBrace) {
    values.push_back(expressions.parseEquality());
    return values;
  }

  readStatementToken(context.position(), "Ожидалась {");
  context.moveTo(context.position() + 1);
  if (context.at(context.position()).type != TokenType::RightBrace) {
    while (true) {
      values.push_back(expressions.parseEquality());
      advanceStatement(StatementEvent::ExpressionParsed);
      if (context.at(context.position()).type != TokenType::Comma) break;
      readStatementToken(context.position(), "Ожидалась запятая");
      context.moveTo(context.position() + 1);
    }
  }
  readStatementToken(context.position(), "Ожидалась }");
  context.moveTo(context.position() + 1);
  return values;
}

UniquePtr<ast::Statement> StatementParser::parseFieldAssignment(const std::size_t position) {
  const auto& tokens = context.tokens();
  std::size_t next = position + 2;
  context.moveTo(position + 1);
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
