#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseStruct() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  const auto& name = context.requireToken(position + 1, TokenType::Identifier,
                                   "Ожидалось имя структуры после struct");
  context.requireToken(position + 2, TokenType::Newline,
               "Ожидался перевод строки после имени структуры");
  Array<std::string> fields;
  Array<ast::ExpressionTree> defaults;
  std::size_t next = position + 3;
  while (next < tokens.size() && context.at(next).type != TokenType::End) {
    if (context.at(next).type == TokenType::Newline) {
      ++next;
      continue;
    }
    const auto& field = context.requireToken(next, TokenType::Identifier,
                                     "Ожидалось имя поля или end структуры");
    for (const auto & i : fields) {
      if (i == field.lexeme) throw std::invalid_argument("Повторное поле структуры: " + field.lexeme);
    }
    fields.push_back(field.lexeme);
    ++next;
    ast::ExpressionTree defaultValue;
    if (next < tokens.size() && context.at(next).type == TokenType::Equals) {
      context.moveTo(next + 1);
      defaultValue = expressions.parseEquality();
      next = context.position();
    }
    defaults.push_back(std::move(defaultValue));
    context.requireToken(next, TokenType::Newline,
                 "Ожидался перевод строки после имени поля");
    ++next;
  }
  context.requireToken(next, TokenType::End, "Ожидался end структуры");
  return finish(UniquePtr<ast::Statement>(new ast::StructDeclaration(name.lexeme, std::move(fields), std::move(defaults))), next + 1);
}
