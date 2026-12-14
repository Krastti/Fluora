#include "fluora/parser/modules/StatementParser.h"

#include <cstddef>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseForHeader() {
  const std::size_t position = context.position();

  const Token& name = readStatementToken(position + 1, "Ожидалось имя переменной после for");
  readStatementToken(position + 2, "Ожидалось in после имени переменной");
  readStatementToken(position + 3, "Ожидалось range после in");
  readStatementToken(position + 4, "Ожидалась открывающая скобка после range");

  context.moveTo(position + 5);
  auto stop = expressions.parseEquality();
  readStatementToken(context.position(), "Ожидалась закрывающая скобка после аргумента range");
  readStatementToken(context.position() + 1, "Ожидался перевод строки после заголовка for");

  context.moveTo(context.position() + 2);
  return UniquePtr<ast::Statement>(
    new ast::For(name.lexeme, std::move(stop), {}));
}
