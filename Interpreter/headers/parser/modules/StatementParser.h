#pragma once

#include "ParseContext.h"
#include "ast/statements.h"
#include "ExpressionParser.h"
#include <initializer_list>
#include <utility>

class StatementParser {
public:
  explicit StatementParser(ParseContext& context, ExpressionParser& expressions) : context(context), expressions(expressions) {}

  [[nodiscard]] UniquePtr<ast::Statement> parseStatement() const;

  [[nodiscard]] UniquePtr<ast::Statement> parseStruct() const;

  [[nodiscard]] UniquePtr<ast::Statement> parseFunction() const;

  Array<UniquePtr<ast::Statement>> parseBody(
    std::initializer_list<TokenType> terminators,
    const char* blockName
  ) const;

  void requireStatementEnd() const;

private:
  ParseContext& context;
  ExpressionParser& expressions;

  [[nodiscard]] UniquePtr<ast::Statement> parseGlobal() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseDeclaration() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseUpdate() const;
  [[nodiscard]] UniquePtr<ast::Statement> parsePrint() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseWhen() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseRepeatWhile() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseFor() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseReturn() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseLoopControl() const;

  [[nodiscard]] UniquePtr<ast::Statement> finish(UniquePtr<ast::Statement> value, const std::size_t next) const {
    context.moveTo(next);
    return value;
  }

  [[nodiscard]] Array<UniquePtr<ast::Statement>> finish(Array<UniquePtr<ast::Statement>> value, const std::size_t next) const {
    context.moveTo(next);
    return value;
  }
};
