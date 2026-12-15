#pragma once

#include "fluora/parser/modules/ParseContext.h"
#include "fluora/ast/statements.h"
#include <initializer_list>
#include <utility>

class ExpressionParser {
public:
  explicit ExpressionParser(ParseContext& context) : context(context) {}

  using OperandParser = ast::ExpressionTree (ExpressionParser::*)();

  ast::ExpressionTree parseOperand() const;
  ast::ExpressionTree parsePrimary();
  Array<ast::ExpressionTree> parseAdditionalIndices();
  ast::ExpressionTree parsePostfix();
  ast::ExpressionTree parseUnary();
  ast::ExpressionTree parseMultiplication();
  ast::ExpressionTree parseAddition();
  ast::ExpressionTree parseComparison();
  ast::ExpressionTree parseEquality();

  ast::ExpressionTree parseBinaryChain(OperandParser parseOperandAtNextLevel, std::initializer_list<TokenType> operations);
private:
  ParseContext& context;

  [[nodiscard]] ast::ExpressionTree finish(ast::ExpressionTree value, const std::size_t next) const {
    value.setPosition(context.at(context.position()).position);
    context.moveTo(next);
    return value;
  }
};
