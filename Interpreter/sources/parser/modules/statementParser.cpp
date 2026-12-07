#include "parser/modules/StatementParser.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseStatement() const {
  switch (context.at(context.position()).type) {
    case TokenType::Global:
      return parseGlobal();
    case TokenType::Const:
    case TokenType::Remember:
      return parseDeclaration();
    case TokenType::Identifier:
    case TokenType::Increment:
    case TokenType::Decrement:
      return parseUpdate();
    case TokenType::Print:
      return parsePrint();
    case TokenType::When:
      return parseWhen();
    case TokenType::Repeat:
      return parseRepeatWhile();
    case TokenType::For:
      return parseFor();
    case TokenType::Using:
      throw std::invalid_argument("using допускается только в начале файла на верхнем уровне");
    case TokenType::Struct:
      throw std::invalid_argument("Объявление структуры допустимо только на верхнем уровне программы");
    case TokenType::Function:
      throw std::invalid_argument("Объявление функции допустимо только на верхнем уровне программы");
    case TokenType::Return:
      return parseReturn();
    case TokenType::Break:
    case TokenType::Continue:
      return parseLoopControl();
    case TokenType::Otherwise:
      throw std::invalid_argument("Неожиданный otherwise вне блока when");
    case TokenType::End:
      throw std::invalid_argument("Неожиданный end вне блока");
    default:
      throw std::invalid_argument("Неожиданный токен в начале инструкции");
  }
}

Array<UniquePtr<ast::Statement>> StatementParser::parseBody(const std::initializer_list<TokenType> terminators,
                                     const char* blockName) const {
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
    context.requireToken(context.position(), TokenType::Newline,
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
