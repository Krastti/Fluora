#pragma once

#include "ParseContext.h"
#include "ast/statements.h"
#include <initializer_list>
#include <utility>

class ExpressionParser {
public:
  explicit ExpressionParser(ParseContext& context) : context(context) {}

  using OperandParser = ast::ExpressionTree (ExpressionParser::*)();

  ast::ExpressionTree parseOperand();
  ast::ExpressionTree parsePrimary();
  ast::ExpressionTree parsePostfix();
  ast::ExpressionTree parseUnary();
  ast::ExpressionTree parseMultiplication();
  ast::ExpressionTree parseAddition();
  ast::ExpressionTree parseComparison();
  ast::ExpressionTree parseEquality();

  ast::ExpressionTree parseBinaryChain(OperandParser parseOperandAtNextLevel, std::initializer_list<TokenType> operations);
private:
  const Token& requireToken(std::size_t position, TokenType expected, const char* message) const;

  ParseContext& context;

  [[nodiscard]] ast::ExpressionTree finish(ast::ExpressionTree value, const std::size_t next) const {
    context.moveTo(next);
    return value;
  }
};
