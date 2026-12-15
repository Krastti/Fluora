#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseDeclaration() {
  const std::size_t position = context.position();
  const TokenType keyword = context.at(position).type;
  const Token& name = readStatementToken(position + 1, keyword == TokenType::Var
    ? "Ожидалось имя после var" : "Ожидалось имя после remember или const");
  const TokenType nextType = context.at(position + 2).type;

  if (nextType == TokenType::LeftBracket) {
    return parseArrayDeclaration(name, keyword);
  }
  if (nextType == TokenType::Dot) {
    if (keyword == TokenType::Remember) return parseFieldAssignment(position + 1);
    throw std::invalid_argument("Ожидался знак = после имени переменной");
  }

  readStatementToken(position + 2, "Ожидался знак = после имени переменной");
  context.moveTo(position + 3);
  auto value = expressions.parseEquality();

  const auto write = keyword == TokenType::Var ? ast::VariableWrite::Declaration : ast::VariableWrite::Legacy;
  return finish(UniquePtr<ast::Statement>(
    new ast::Remember(name.lexeme, std::move(value), TokenType::Equals, keyword == TokenType::Const, write)),
    context.position());
}

UniquePtr<ast::Statement> StatementParser::parseArrayDeclaration(const Token& name, const TokenType keyword) {
  const std::size_t next = context.position() + 2;
  readStatementToken(next, "Ожидалась [");
  if (keyword == TokenType::Const) throw std::invalid_argument("Константные массивы не поддерживаются");
  context.moveTo(next + 1);

  Optional<ast::ExpressionTree> size;
  if (context.at(context.position()).type != TokenType::RightBracket) {
    size = expressions.parseEquality();
  }
  readStatementToken(context.position(), "Ожидалась ]");
  if (size.has_value() && context.at(context.position() + 1).type != TokenType::Equals) {
    context.moveTo(context.position() + 1);
    if (!context.machine().inFunctionBody() || context.at(context.position()).type != TokenType::End) {
      requireStatementEnd();
    }
    return finish(UniquePtr<ast::Statement>(
      new ast::ArrayDeclaration(name.lexeme, std::move(size), {}, keyword == TokenType::Var)), context.position());
  }

  readStatementToken(context.position() + 1, "Ожидался =");
  context.moveTo(context.position() + 2);
  auto values = parseArrayInitializer();

  return finish(UniquePtr<ast::Statement>(
    new ast::ArrayDeclaration(name.lexeme, std::move(size), std::move(values), keyword == TokenType::Var)),
    context.position());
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
      values.push_back(parseArrayElement());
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

ast::ExpressionTree StatementParser::parseArrayElement() {
  const auto& token = context.at(context.position());
  if (token.type != TokenType::LeftBrace) return expressions.parseEquality();

  // Для автомата объявления весь вложенный список является одним элементом
  context.moveTo(context.position() + 1);
  Array<ast::ExpressionTree> elements;
  if (context.at(context.position()).type != TokenType::RightBrace) {
    while (true) {
      elements.push_back(parseArrayElement());
      if (context.at(context.position()).type != TokenType::Comma) break;
      context.moveTo(context.position() + 1);
    }
  }
  context.requireToken(context.position(), TokenType::RightBrace, "Ожидалась }");
  context.moveTo(context.position() + 1);
  auto tree = ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::ArrayInitializer(std::move(elements))));
  tree.setPosition(token.position);
  return tree;
}
