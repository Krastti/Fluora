#include "fluora/parser/modules/StatementParser.h"
#include "ds/hash_table/HashTable.h"
#include "fluora/ast/expressions.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

UniquePtr<ast::Statement> StatementParser::parseFunction() {
  return runMachine(true);
}

namespace {
// После двоеточия выражение можно записать без return только на той же строке
bool startsResult(const ParseContext& context, const std::size_t position) {
  switch (context.at(position).type) {
    case TokenType::Identifier:
      // Присваивание полю или элементу массива тоже начинается с имени
      for (std::size_t i = position + 1; i < context.tokens().size(); ++i) {
        const auto type = context.at(i).type;
        if (type == TokenType::Newline) return false;
        if (type == TokenType::End) return true;
        if (type == TokenType::Equals || type == TokenType::PlusEquals || type == TokenType::MinusEquals) return false;
      }
      return true;
    case TokenType::Increment:
    case TokenType::Decrement:
    case TokenType::Number:
    case TokenType::String:
    case TokenType::Minus:
    case TokenType::LeftParen:
      return true;
    default: return false;
  }
}
}

UniquePtr<ast::Statement> StatementParser::parseFunctionHeader() {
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
  readStatementToken(next + 1, "Ожидалось двоеточие после списка параметров");

  next += 2;
  context.moveTo(next);
  ast::ExpressionTree result;
  Array<UniquePtr<ast::Statement>> body;
  if (startsResult(context, next)) {
    auto expression = expressions.parseEquality();
    context.requireToken(context.position(), TokenType::End, "Ожидался end после выражения функции");
    // Одиночный вызов выполняется как инструкция. Для возврата его значения нужен return
    if (dynamic_cast<const ast::Call*>(expression.getRoot())) {
      body.push_back(UniquePtr<ast::Statement>(new ast::UpdateStatement(std::move(expression))));
      body[0]->position = context.at(next).position;
    } else {
      result = std::move(expression);
    }
  }
  return UniquePtr<ast::Statement>(
    new ast::Function(name.lexeme, std::move(parameters), std::move(result), std::move(body)));
}
