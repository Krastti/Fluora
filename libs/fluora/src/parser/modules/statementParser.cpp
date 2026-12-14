#include "fluora/parser/modules/StatementParser.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseStatement() {
  return runMachine(false);
}

Array<UniquePtr<ast::Statement>> StatementParser::parseBody(const std::initializer_list<TokenType> terminators,
                                     const char* blockName) {
  const auto& tokens = context.tokens();
  Array<UniquePtr<ast::Statement>> statements;
  while (context.position() < tokens.size()) {
    const std::size_t position = context.position();
    const TokenType type = context.at(position).type;
    if (type == TokenType::EndOfFile) break;
    if (type == TokenType::Newline) {
      context.moveTo(context.position() + 1);
      continue;
    }
    if (std::ranges::find(terminators, type) != terminators.end()) {
      return finish(std::move(statements), position);
    }
    if (type == TokenType::Otherwise) {
      throw std::invalid_argument(std::string("Неожиданный otherwise в блоке ") + blockName);
    }

    context.moveTo(position);
    auto statement = parseStatement();
    statements.push_back(std::move(statement));
    if (context.position() == tokens.size() || context.at(context.position()).type == TokenType::EndOfFile) break;
    readStatementToken(context.position(),
                 "Ожидался перевод строки после инструкции в блоке");
    context.moveTo(context.position() + 1);
  }
  throw std::invalid_argument(std::string("Ожидался end для блока ") + blockName);
}

void StatementParser::requireStatementEnd() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  if (position < tokens.size()) {
    const TokenType type = context.at(position).type;
    if (type == TokenType::Newline || type == TokenType::EndOfFile) return;
  }
  throw std::invalid_argument("Ожидался перевод строки или конец файла");
}
