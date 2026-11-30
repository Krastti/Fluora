#pragma once

#include "ParseContext.h"
#include "ast/statements.h"
#include "ExpressionParser.h"
#include <initializer_list>
#include <utility>

class StatementParser {
public:
  explicit StatementParser(ParseContext& context, ExpressionParser& expressions) : context(context), expressions(expressions) {}

  UniquePtr<ast::Statement> parseStatement(bool inFunction, bool inLoop);

  [[nodiscard]] UniquePtr<ast::Statement> parseStruct() const;

  UniquePtr<ast::Statement> parseFunction();

  Array<UniquePtr<ast::Statement>> parseBody(
    std::initializer_list<TokenType> terminators,
    const char* blockName,
    bool inFunction, bool inLoop
  );

  void requireStatementEnd();

private:
  const Token& requireToken(std::size_t position, TokenType expected, const char* message) const;

  ParseContext& context;
  ExpressionParser& expressions;

  [[nodiscard]] UniquePtr<ast::Statement> finish(UniquePtr<ast::Statement> value, const std::size_t next) const {
    context.moveTo(next);
    return value;
  }

  [[nodiscard]] Array<UniquePtr<ast::Statement>> finish(Array<UniquePtr<ast::Statement>> value, const std::size_t next) const {
    context.moveTo(next);
    return value;
  }
};
