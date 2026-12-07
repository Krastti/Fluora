#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseFor() const {
  const std::size_t position = context.position();
  const Token& name = context.requireToken(position + 1, TokenType::Identifier,
                                  "Ожидалось имя переменной после for");
  context.requireToken(position + 2, TokenType::In, "Ожидалось in после имени переменной");
  context.requireToken(position + 3, TokenType::Range, "Ожидалось range после in");
  context.requireToken(position + 4, TokenType::LeftParen, "Ожидалась открывающая скобка после range");

  context.moveTo(position + 5);
  auto stop = expressions.parseEquality();
  context.requireToken(context.position(), TokenType::RightParen, "Ожидалась закрывающая скобка после аргумента range");
  context.requireToken(context.position() + 1, TokenType::Newline,
               "Ожидался перевод строки после заголовка for");

  context.moveTo(context.position() + 2);
  ParseContextMachine::Guard guard(context.machine(), ContextFrame::BlockKind::Loop);
  auto body = parseBody({TokenType::End}, "for");
  return finish(UniquePtr<ast::Statement>(
    new ast::For(name.lexeme, std::move(stop), std::move(body))), context.position() + 1);
}
