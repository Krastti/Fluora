#pragma once

#include "fluora/parser/modules/ParseContext.h"
#include "fluora/ast/statements.h"
#include "fluora/parser/modules/ExpressionParser.h"
#include "state_machine/StateMachine.h"
#include "fluora/parser/statementState.h"
#include <initializer_list>
#include <utility>

class StatementParser {
public:
  explicit StatementParser(ParseContext& context, ExpressionParser& expressions);

  [[nodiscard]] UniquePtr<ast::Statement> parseStatement();

  [[nodiscard]] UniquePtr<ast::Statement> parseTopLevelStatement();

  [[nodiscard]] UniquePtr<ast::Statement> parseStruct();

  [[nodiscard]] UniquePtr<ast::Statement> parseFunction();

  Array<UniquePtr<ast::Statement>> parseBody(
    std::initializer_list<TokenType> terminators,
    const char* blockName
  );

  void requireStatementEnd() const;

private:
  using Machine = StateMachine<StatementState, StatementEvent>;
  [[nodiscard]] static Machine makeStatementMachine();
  [[nodiscard]] static const Machine& statementTransitions();
  Machine::Cursor statementMachine;
  ParseContext& context;
  ExpressionParser& expressions;

  const Token& readStatementToken(std::size_t position, const char* message);

  void advanceStatement(StatementEvent event);

  static void configureTokenTransitions(Machine& transitions);

  [[nodiscard]] UniquePtr<ast::Statement> parseStructDeclaration();

  [[nodiscard]] UniquePtr<ast::Statement> runMachine(bool allowDeclarations);

  [[nodiscard]] UniquePtr<ast::Statement> parseFunctionHeader();
  UniquePtr<ast::Statement> parseGlobal();
  UniquePtr<ast::Statement> parseDeclaration();
  UniquePtr<ast::Statement> parseArrayDeclaration(const Token& name, TokenType keyword);
  Array<ast::ExpressionTree> parseArrayInitializer();
  ast::ExpressionTree parseArrayElement();
  UniquePtr<ast::Statement> parseFieldAssignment(std::size_t position);
  UniquePtr<ast::Statement> parseUpdate();
  [[nodiscard]] UniquePtr<ast::Statement> parsePrint() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseThrow() const;
  [[nodiscard]] UniquePtr<ast::Statement> parseTryHeader();
  UniquePtr<ast::Statement> parseWhenHeader();
  UniquePtr<ast::Statement> parseRepeatWhileHeader();
  UniquePtr<ast::Statement> parseForHeader();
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
