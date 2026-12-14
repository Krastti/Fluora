#include "fluora/parser/modules/StatementParser.h"
#include "ds/hash_table/HashTable.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseFunction() {
  return runMachine(true);
}

// Блочная функция возвращается с пустым телом, которое заполнит общий драйвер
UniquePtr<ast::Statement> StatementParser::parseFunctionHeader(bool& hasBody) {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  const Token& name = readStatementToken(position + 1, "Ожидалось имя функции после function");
  readStatementToken(position + 2, "Ожидалась открывающая скобка после имени функции");

  Array<std::string> parameters;
  std::size_t next = position + 3;
  if (next < tokens.size() && context.at(next).type != TokenType::RightParen) {
    HashTable<std::string_view, bool> seenNames;
    while (true) {
      const Token& parameter = readStatementToken(next, "Ожидалось имя параметра функции");
      if (seenNames.contains(parameter.lexeme)) {
        throw std::invalid_argument("Повторяющееся имя параметра: " + parameter.lexeme);
      }
      seenNames.insert(parameter.lexeme, true);
      parameters.push_back(parameter.lexeme);
      ++next;
      if (next >= tokens.size() || context.at(next).type != TokenType::Comma) break;
      readStatementToken(next, "Ожидалась запятая между параметрами");
      ++next;
    }
  }
  readStatementToken(next, "Ожидалась закрывающая скобка после списка параметров");
  readStatementToken(next + 1, "Ожидалась стрелка -> после списка параметров");

  next += 2;
  if (next < tokens.size() && context.at(next).type == TokenType::Newline) {
    readStatementToken(next, "Ожидался перевод строки после заголовка функции");
    context.moveTo(next + 1);
    hasBody = true;
    return UniquePtr<ast::Statement>(
      new ast::Function(name.lexeme, std::move(parameters), {}, {}));
  }

  context.moveTo(next);
  auto result = expressions.parseEquality();
  advanceStatement(StatementEvent::ExpressionParsed);
  readStatementToken(context.position(), "Ожидался end после выражения функции");
  return finish(UniquePtr<ast::Statement>(
      new ast::Function(name.lexeme, std::move(parameters), std::move(result))), context.position() + 1);
}
