#include "parser/modules/StatementParser.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseFunction() const {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();
  const Token& name = context.requireToken(position + 1, TokenType::Identifier,
                                  "Ожидалось имя функции после function");
  context.requireToken(position + 2, TokenType::LeftParen,
               "Ожидалась открывающая скобка после имени функции");

  Array<std::string> parameters;
  std::size_t next = position + 3;
  if (next < tokens.size() && context.at(next).type != TokenType::RightParen) {
    while (true) {
      const Token& parameter = context.requireToken(next, TokenType::Identifier,
                                           "Ожидалось имя параметра функции");
      for (const auto & i : parameters) {
        if (i == parameter.lexeme) {
          throw std::invalid_argument("Повторяющееся имя параметра: " + parameter.lexeme);
        }
      }
      parameters.push_back(parameter.lexeme);
      ++next;
      if (next >= tokens.size() || context.at(next).type != TokenType::Comma) break;
      ++next;
    }
  }
  context.requireToken(next, TokenType::RightParen,
               "Ожидалась закрывающая скобка после списка параметров");
  context.requireToken(next + 1, TokenType::Arrow,
               "Ожидалась стрелка -> после списка параметров");

  ParseContextMachine::Guard guard(context.machine(), ContextFrame::BlockKind::Function);
  next += 2;
  if (next < tokens.size() && context.at(next).type == TokenType::Newline) {
    context.moveTo(next + 1);
    auto body = parseBody({TokenType::End}, "function");
    return finish(UniquePtr<ast::Statement>(
        new ast::Function(name.lexeme, std::move(parameters), {}, std::move(body))), context.position() + 1);
  }

  context.moveTo(next);
  auto result = expressions.parseEquality();
  context.requireToken(context.position(), TokenType::End, "Ожидался end после выражения функции");
  return finish(UniquePtr<ast::Statement>(
      new ast::Function(name.lexeme, std::move(parameters), std::move(result))), context.position() + 1);
}
