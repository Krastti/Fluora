#include "parser/modules/StatementParser.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
bool isUpdateOperator(const TokenType type) {
  return type == TokenType::Increment || type == TokenType::Decrement;
}
}

UniquePtr<ast::Statement> StatementParser::parseStatement(const bool inFunction, const bool inLoop) {
  const auto& tokens = context.tokens();
  const std::size_t position = context.position();

  switch (context.at(position).type) {
    case TokenType::Global: {
      if (!inFunction) throw std::invalid_argument("global допускается только внутри функции");
      const auto& name = context.requireToken(position + 1, TokenType::Identifier,
                                             "Ожидалось имя после global");
      return finish(UniquePtr<ast::Statement>(new ast::Global(name.lexeme)), position + 2);
    }
    case TokenType::Const:
    case TokenType::Remember: {
      const bool isConstant = context.at(position).type == TokenType::Const;
      const Token& name = context.requireToken(position + 1, TokenType::Identifier,
                                      "Ожидалось имя после remember или const");
      std::size_t next = position + 2;
      if (context.at(next).type == TokenType::LeftBracket) {
        if (isConstant) throw std::invalid_argument("Константные массивы не поддерживаются");
        context.moveTo(next + 1);
        Optional<ast::ExpressionTree> size;
        if (context.at(context.position()).type != TokenType::RightBracket) size = expressions.parseEquality();
        context.requireToken(context.position(), TokenType::RightBracket, "Ожидалась ]");
        if (size.has_value() && context.at(context.position() + 1).type != TokenType::Equals) {
          context.moveTo(context.position() + 1);
          requireStatementEnd();
          return finish(UniquePtr<ast::Statement>(
            new ast::ArrayDeclaration(name.lexeme, std::move(size), {})), context.position());
        }
        context.requireToken(context.position() + 1, TokenType::Equals, "Ожидался =");
        context.moveTo(context.position() + 2);
        Array<ast::ExpressionTree> values;
        if (context.at(context.position()).type == TokenType::LeftBrace) {
          context.moveTo(context.position() + 1);
          if (context.at(context.position()).type != TokenType::RightBrace) {
            while (true) {
              values.push_back(expressions.parseEquality());
              if (context.at(context.position()).type != TokenType::Comma) break;
              context.moveTo(context.position() + 1);
            }
          }
          context.requireToken(context.position(), TokenType::RightBrace, "Ожидалась }");
          context.moveTo(context.position() + 1);
        } else {
          values.push_back(expressions.parseEquality());
        }
        return finish(UniquePtr<ast::Statement>(
          new ast::ArrayDeclaration(name.lexeme, std::move(size), std::move(values))), context.position());
      }
      if (!isConstant && context.at(next).type == TokenType::Dot) {
        context.moveTo(position + 1);
        auto target = expressions.parseOperand();
        while (next < tokens.size() && context.at(next).type == TokenType::Dot) {
          const auto& field = context.requireToken(next + 1, TokenType::Identifier,
                                           "Ожидалось имя поля после точки");
          target = ast::ExpressionTree::makeField(std::move(target), field.lexeme);
          next += 2;
        }
        context.requireToken(next, TokenType::Equals, "Ожидался знак = после поля");
        context.moveTo(next + 1);
        auto value = expressions.parseEquality();
        return finish(UniquePtr<ast::Statement>(
          new ast::FieldAssignment(std::move(target), std::move(value))), context.position());
      }
      context.requireToken(position + 2, TokenType::Equals,
                   "Ожидался знак = после имени переменной");
      context.moveTo(position + 3);
      auto value = expressions.parseEquality();

      return finish(UniquePtr<ast::Statement>(
        new ast::Remember(name.lexeme, std::move(value), TokenType::Equals, isConstant)), context.position());
    }
    case TokenType::Identifier:
    case TokenType::Increment:
    case TokenType::Decrement: {
      if (context.at(position).type == TokenType::Identifier) {
        if (context.at(position + 1).type == TokenType::LeftBracket) {
          context.moveTo(position + 2);
          auto index = expressions.parseEquality();
          context.requireToken(context.position(), TokenType::RightBracket, "Ожидалась ]");
          context.requireToken(context.position() + 1, TokenType::Equals, "Ожидался =");
          context.moveTo(context.position() + 2);
          auto right = expressions.parseEquality();
          return finish(UniquePtr<ast::Statement>(
            new ast::IndexAssignment(context.at(position).lexeme, std::move(index), std::move(right))), context.position());
        }
        const TokenType operation = context.at(position + 1).type;
        if (operation == TokenType::PlusEquals || operation == TokenType::MinusEquals) {
          context.moveTo(position + 2);
          auto value = expressions.parseEquality();
          return finish(UniquePtr<ast::Statement>(
              new ast::Remember(context.at(position).lexeme, std::move(value), operation)), context.position());
        }
        if (context.at(position).lexeme == "writeText" && operation == TokenType::LeftParen) {
          context.moveTo(position);
          auto call = expressions.parsePrimary();
          return finish(UniquePtr<ast::Statement>(new ast::UpdateStatement(std::move(call))), context.position());
        }
        if (!isUpdateOperator(operation)) {
          throw std::invalid_argument("Ожидался оператор изменения переменной после имени");
        }
      }
      context.moveTo(position);
      auto update = expressions.parseUnary();
      return finish(UniquePtr<ast::Statement>(new ast::UpdateStatement(std::move(update))), context.position());
    }
    case TokenType::Print: {
      context.moveTo(position + 1);
      auto value = expressions.parseEquality();
      return finish(UniquePtr<ast::Statement>(
        new ast::Print(std::move(value))), context.position());
    }
    case TokenType::When: {
      const TokenType firstConditionToken = context.at(position + 1).type;
      if (firstConditionToken == TokenType::Newline || firstConditionToken == TokenType::EndOfFile) {
        throw std::invalid_argument("Ожидалось условие после when");
      }

      context.moveTo(position + 1);
      auto condition = expressions.parseEquality();
      context.requireToken(context.position(), TokenType::Newline,
                   "Ожидался перевод строки после условия when");

      context.moveTo(context.position() + 1);
      auto thenBranch = parseBody({TokenType::Otherwise, TokenType::End}, "when", inFunction, inLoop);
      std::size_t endPosition = context.position();

      Array<UniquePtr<ast::Statement>> otherwiseBranch;
      if (context.at(endPosition).type == TokenType::Otherwise) {
        context.requireToken(endPosition + 1, TokenType::Newline,
                     "Ожидался перевод строки после otherwise");

        context.moveTo(endPosition + 2);
        auto branch = parseBody({TokenType::End}, "when", inFunction, inLoop);
        otherwiseBranch = std::move(branch);
        endPosition = context.position();
      }

      context.requireToken(endPosition, TokenType::End, "Ожидался end для блока when");
      return finish(UniquePtr<ast::Statement>(
        new ast::When(std::move(condition), std::move(thenBranch),
                      std::move(otherwiseBranch))), endPosition + 1);
    }
    case TokenType::Repeat: {
      context.requireToken(position + 1, TokenType::While, "Ожидался while после repeat");

      const TokenType firstConditionToken = context.at(position + 2).type;
      if (firstConditionToken == TokenType::Newline || firstConditionToken == TokenType::EndOfFile) {
        throw std::invalid_argument("Ожидалось условие после repeat while");
      }

      context.moveTo(position + 2);
      auto condition = expressions.parseEquality();
      context.requireToken(context.position(), TokenType::Newline,
                   "Ожидался перевод строки после условия repeat while");

      context.moveTo(context.position() + 1);
      auto body = parseBody({TokenType::End}, "repeat while", inFunction, true);
      return finish(UniquePtr<ast::Statement>(
        new ast::RepeatWhile(std::move(condition), std::move(body))), context.position() + 1);
    }
    case TokenType::For: {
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
      auto body = parseBody({TokenType::End}, "for", inFunction, true);
      return finish(UniquePtr<ast::Statement>(
        new ast::For(name.lexeme, std::move(stop), std::move(body))), context.position() + 1);
    }
    case TokenType::Using:
      throw std::invalid_argument("using допускается только в начале файла на верхнем уровне");
    case TokenType::Struct:
      throw std::invalid_argument("Объявление структуры допустимо только на верхнем уровне программы");
    case TokenType::Function:
      throw std::invalid_argument("Объявление функции допустимо только на верхнем уровне программы");
    case TokenType::Return: {
      if (!inFunction) throw std::invalid_argument("return допустим только внутри функции");
      if (position + 1 >= tokens.size() || context.at(position + 1).type == TokenType::Newline ||
          context.at(position + 1).type == TokenType::End || context.at(position + 1).type == TokenType::EndOfFile) {
        throw std::invalid_argument("Ожидалось выражение после return");
      }
      context.moveTo(position + 1);
      auto value = expressions.parseEquality();
      return finish(UniquePtr<ast::Statement>(new ast::Return(std::move(value))), context.position());
    }
    case TokenType::Break:
    case TokenType::Continue: {
      const bool isBreak = context.at(position).type == TokenType::Break;
      if (!inLoop) throw std::invalid_argument(std::string(isBreak ? "break" : "continue") + " допустим только внутри цикла");
      context.moveTo(position + 1);
      requireStatementEnd();
      if (isBreak) return finish(UniquePtr<ast::Statement>(new ast::BreakStatement()), position + 1);
      return finish(UniquePtr<ast::Statement>(new ast::ContinueStatement()), position + 1);
    }
    case TokenType::Otherwise:
      throw std::invalid_argument("Неожиданный otherwise вне блока when");
    case TokenType::End:
      throw std::invalid_argument("Неожиданный end вне блока");
    default:
      throw std::invalid_argument("Неожиданный токен в начале инструкции");
  }
}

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

UniquePtr<ast::Statement> StatementParser::parseFunction() {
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

  next += 2;
  if (next < tokens.size() && context.at(next).type == TokenType::Newline) {
    context.moveTo(next + 1);
    auto body = parseBody({TokenType::End}, "function", true, false);
    return finish(UniquePtr<ast::Statement>(
        new ast::Function(name.lexeme, std::move(parameters), {}, std::move(body))), context.position() + 1);
  }

  context.moveTo(next);
  auto result = expressions.parseEquality();
  context.requireToken(context.position(), TokenType::End, "Ожидался end после выражения функции");
  return finish(UniquePtr<ast::Statement>(
      new ast::Function(name.lexeme, std::move(parameters), std::move(result))), context.position() + 1);
}

Array<UniquePtr<ast::Statement>> StatementParser::parseBody(const std::initializer_list<TokenType> terminators,
                                     const char* blockName, const bool inFunction, const bool inLoop) {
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
    auto statement = parseStatement(inFunction, inLoop);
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
