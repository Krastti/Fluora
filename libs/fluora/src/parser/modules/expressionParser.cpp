#include "parser/modules/ExpressionParser.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
bool isUpdateOperator(const TokenType type) {
  return type == TokenType::Increment || type == TokenType::Decrement;
}

UniquePtr<ast::Expr> makeNumericLiteral(std::string lexeme) {
  if (lexeme.find('.') == std::string::npos) {
    return UniquePtr<ast::Expr>(new ast::IntegerLiteral(std::move(lexeme)));
  }

  return UniquePtr<ast::Expr>(new ast::NumberLiteral(std::move(lexeme)));
}
}

ast::ExpressionTree ExpressionParser::parseOperand() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  if (position >= tokens.size()) {
    throw std::invalid_argument("Ожидалось число, строка или имя, получен конец ввода");
  }
  const Token& token = context.at(position);
  switch (token.type) {
    case TokenType::Number: return finish(ast::ExpressionTree::makeLeaf(makeNumericLiteral(token.lexeme)), position + 1);
    case TokenType::String: return finish(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::StringLiteral(token.lexeme))), position + 1);
    case TokenType::Identifier: return finish(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::Identifier(token.lexeme))), position + 1);
    default: throw std::invalid_argument("Ожидалось число, строка или имя");
  }
}

ast::ExpressionTree ExpressionParser::parsePrimary() {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  if (position < tokens.size() && context.at(position).type == TokenType::Minus) {
    const auto& number = context.requireToken(position + 1, TokenType::Number,
                                      "Ожидалось число после минуса в отрицательном литерале");
    return finish(ast::ExpressionTree::makeLeaf(makeNumericLiteral("-" + number.lexeme)), position + 2);
  }
  if (position < tokens.size() && context.at(position).type == TokenType::Identifier &&
      position + 1 < tokens.size() && context.at(position + 1).type == TokenType::LeftParen) {

    Array<ast::ExpressionTree> arguments;
    std::size_t next = position + 2;

    if (next < tokens.size() && context.at(next).type != TokenType::RightParen) {
      while (true) {
        context.moveTo(next);
        auto argument = parseEquality();
        arguments.push_back(std::move(argument));
        next = context.position();
        if (next >= tokens.size() || context.at(next).type != TokenType::Comma) break;
        ++next;
      }
    }
    context.requireToken(next, TokenType::RightParen, "Ожидалась закрывающая скобка вызова");
    context.moveTo(position);
    return finish(ast::ExpressionTree::makeLeaf(
        UniquePtr<ast::Expr>(new ast::Call(context.at(position).lexeme, std::move(arguments)))), next + 1);
  }

  // Если текущий токен является открывающей скобкой, то разбираем всё выражение внутри скобок.
  if (position < tokens.size() && context.at(position).type == TokenType::LeftParen) {
    context.moveTo(position + 1);
    auto inner = parseEquality();
    context.requireToken(context.position(), TokenType::RightParen, "Ожидалась закрывающая скобка");
    // Пропускаем закрывающую скобку. Отдельный узел для скобок не нужен.
    context.moveTo(context.position() + 1);
    return inner;
  }
  context.moveTo(position);
  return parseOperand();
}

Array<ast::ExpressionTree> ExpressionParser::parseAdditionalIndices() {
  Array<ast::ExpressionTree> indices;
  while (context.at(context.position()).type == TokenType::LeftBracket) {
    context.moveTo(context.position() + 1);
    indices.push_back(parseEquality());
    context.requireToken(context.position(), TokenType::RightBracket, "Ожидалась ]");
    context.moveTo(context.position() + 1);
  }
  return indices;
}

ast::ExpressionTree ExpressionParser::parsePostfix() {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  auto result = parsePrimary();
  if (context.at(context.position()).type == TokenType::LeftBracket) {
    const auto* name = dynamic_cast<const ast::Identifier*>(result.getRoot());
    if (!name) throw std::invalid_argument("Индекс допускается только после имени массива");
    const std::string variable = name->name;
    context.moveTo(context.position() + 1);
    auto index = parseEquality();
    context.requireToken(context.position(), TokenType::RightBracket, "Ожидалась ]");
    context.moveTo(context.position() + 1);
    result = ast::ExpressionTree::makeIndex(variable, std::move(index), parseAdditionalIndices());
    result.setPosition(context.at(position).position);
  }
  while (context.position() < tokens.size() && context.at(context.position()).type == TokenType::Dot) {
    const auto& field = context.requireToken(context.position() + 1, TokenType::Identifier,
                                     "Ожидалось имя поля после точки");
    result = ast::ExpressionTree::makeField(std::move(result), field.lexeme);
    result.setPosition(field.position);
    context.moveTo(context.position() + 2);
  }
  return result;
}

ast::ExpressionTree ExpressionParser::parseUnary() {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  if (position < tokens.size()) {
    const auto& current = context.at(position);
    if (isUpdateOperator(current.type)) {
      const auto& name = context.requireToken(position + 1, TokenType::Identifier,
                                      "Ожидалось имя переменной после ++ или --");
      return finish(ast::ExpressionTree::makeLeaf(
          UniquePtr<ast::Expr>(new ast::Update(name.lexeme, current.type, false))), position + 2);
    }
    if (current.type == TokenType::Identifier && position + 1 < tokens.size() &&
        isUpdateOperator(context.at(position + 1).type)) {
      return finish(ast::ExpressionTree::makeLeaf(
          UniquePtr<ast::Expr>(new ast::Update(current.lexeme, context.at(position + 1).type, true))), position + 2);
    }
  }
  context.moveTo(position);
  return parsePostfix();
}

ast::ExpressionTree ExpressionParser::parseMultiplication() {
  return parseBinaryChain(&ExpressionParser::parseUnary,
{TokenType::Star, TokenType::Slash, TokenType::Percent});
}

ast::ExpressionTree ExpressionParser::parseAddition() {
  return parseBinaryChain(&ExpressionParser::parseMultiplication,
{TokenType::Plus, TokenType::Minus});
}

ast::ExpressionTree ExpressionParser::parseComparison() {
  return parseBinaryChain(&ExpressionParser::parseAddition,
{TokenType::Less, TokenType::LessEqual, TokenType::Greater, TokenType::GreaterEqual});
}

ast::ExpressionTree ExpressionParser::parseEquality() {
  return parseBinaryChain(&ExpressionParser::parseComparison,
{TokenType::EqualEqual, TokenType::BangEqual});
}

ast::ExpressionTree ExpressionParser::parseBinaryChain(const OperandParser parseOperandAtNextLevel,
                                           const std::initializer_list<TokenType> operations) {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  auto left = (this->*parseOperandAtNextLevel)();

  while (context.position() < tokens.size()) {
    const auto operatorPosition = context.at(context.position()).position;
    const TokenType operation = context.at(context.position()).type;

    // ReSharper disable once CppUseRangeAlgorithm
    if (std::find(operations.begin(), operations.end(), operation) == operations.end()) break;

    context.moveTo(context.position() + 1);
    auto right = (this->*parseOperandAtNextLevel)();
    // Собираем слева направо: a - b - c превращается в (a - b) - c.
    left = ast::ExpressionTree::makeBinary(
        operation, std::move(left), std::move(right)
    );
    left.setPosition(operatorPosition);
  }
  return left;
}
