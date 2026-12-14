#include "fluora/parser/modules/StatementParser.h"
#include "ds/hash_table/HashTable.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseStruct() {
  return runMachine(true);
}

UniquePtr<ast::Statement> StatementParser::parseStructDeclaration() {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();

  const auto& name = readStatementToken(position + 1, "Ожидалось имя структуры после struct");

  readStatementToken(position + 2, "Ожидался перевод строки после имени структуры");

  Array<std::string> fields;
  Array<ast::ExpressionTree> defaults;
  HashTable<std::string_view, bool> seenNames;
  std::size_t next = position + 3;

  while (next < tokens.size() && context.at(next).type != TokenType::End) {
    if (context.at(next).type == TokenType::Newline) {
      readStatementToken(next, "Ожидался перевод строки между полями");
      ++next;
      continue;
    }

    const auto& field = readStatementToken(next, "Ожидалось имя поля или end структуры");

    if (seenNames.contains(field.lexeme)) {
      throw std::invalid_argument("Повторное поле структуры: " + field.lexeme);
    }
    seenNames.insert(field.lexeme, true);

    fields.push_back(field.lexeme);
    ++next;
    
    ast::ExpressionTree defaultValue;

    if (next < tokens.size() && context.at(next).type == TokenType::Equals) {
      readStatementToken(next, "Ожидался знак = перед значением поля");
      context.moveTo(next + 1);
      defaultValue = expressions.parseEquality();
      advanceStatement(StatementEvent::ExpressionParsed);
      next = context.position();
    }

    defaults.push_back(std::move(defaultValue));
    readStatementToken(next, "Ожидался перевод строки после имени поля");

    ++next;
  }

  readStatementToken(next, "Ожидался end структуры");
  return finish(UniquePtr<ast::Statement>(new ast::StructDeclaration(name.lexeme, std::move(fields), std::move(defaults))), next + 1);
}
