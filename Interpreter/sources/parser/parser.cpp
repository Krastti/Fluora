#include "parser/parser.h"
#include "parser/modules/StatementParser.h"
#include <stdexcept>
#include <utility>

namespace {
const Token& requireToken(ParseContext& context, const std::size_t position, const TokenType expected, const char* message) {
  if (position >= context.tokens().size() || context.at(position).type != expected) {
    throw std::invalid_argument(message);
  }
  return context.at(position);
}
}

Array<UniquePtr<ast::Statement>> Parser::parse(const Array<Token>& tokens) {
  auto file = parseFile(tokens);
  if (file.imports.size() != 0) {
    throw std::invalid_argument("Для программы с using используйте загрузчик библиотек");
  }
  return std::move(file.statements);
}

Parser::ParsedFile Parser::parseFile(const Array<Token>& tokens, const SourceKind kind) {
  ParseContext context(tokens);
  ExpressionParser expressions(context);
  StatementParser statements(context, expressions);

  ParsedFile file;

  while (context.position() < tokens.size()) {
    const std::size_t position = context.position();
    const TokenType type = tokens[position].type;
    if (type == TokenType::Newline) {
      context.moveTo(context.position() + 1);
      continue;
    }
    if (type == TokenType::EndOfFile) {
      if (position != tokens.size() - 1) {
        throw std::invalid_argument("Лишние токены после конца файла");
      }
      return file;
    }
    if (type == TokenType::Using) {
      if (file.statements.size() != 0) {
        throw std::invalid_argument("using допускается только перед инструкциями и объявлениями функций");
      }
      const auto& path = requireToken(context, position + 1, TokenType::String,
                                      "Ожидался путь в двойных кавычках после using");
      if (path.lexeme.size() < 3 || path.lexeme.front() != '"' || path.lexeme.back() != '"') {
        throw std::invalid_argument("Ожидался непустой путь в двойных кавычках после using");
      }
      context.moveTo(position + 2);
      statements.requireStatementEnd();
      file.imports.push_back(path.lexeme.substr(1, path.lexeme.size() - 2));
      continue;
    }
    if (kind == SourceKind::Library && type != TokenType::Function && type != TokenType::Struct) {
      throw std::invalid_argument("На верхнем уровне библиотеки допускаются только using, объявления функций и структур");
    }

    context.moveTo(position);
    // ReSharper disable once CppLocalVariableMayBeConst
    auto parsedStatement = type == TokenType::Function
      ? statements.parseFunction()
      : type == TokenType::Struct ? statements.parseStruct()
      : statements.parseStatement(false, false);
    statements.requireStatementEnd();
    file.statements.push_back(std::move(parsedStatement));
  }
  throw std::invalid_argument("Ожидался токен конца файла");
}
