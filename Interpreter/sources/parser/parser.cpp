#include "parser/parser.h"
#include "parser/modules/StatementParser.h"
#include <stdexcept>
#include <utility>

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

    switch (type) {
      case TokenType::Newline:
        context.moveTo(context.position() + 1);
        continue;
      case TokenType::EndOfFile:
        if (position != tokens.size() - 1) {
          throw std::invalid_argument("Лишние токены после конца файла");
        }
        return file;
      case TokenType::Using: {
        if (file.statements.size() != 0) {
          throw std::invalid_argument("using допускается только перед инструкциями и объявлениями функций");
        }
        const auto& path = context.requireToken(position + 1, TokenType::String,
                                        "Ожидался путь в двойных кавычках после using");
        if (path.lexeme.size() < 3 || path.lexeme.front() != '"' || path.lexeme.back() != '"') {
          throw std::invalid_argument("Ожидался непустой путь в двойных кавычках после using");
        }
        context.moveTo(position + 2);
        statements.requireStatementEnd();
        file.imports.push_back(path.lexeme.substr(1, path.lexeme.size() - 2));
        continue;
      }
      default:
        break;
    }
    if (kind == SourceKind::Library && type != TokenType::Function && type != TokenType::Struct &&
        type != TokenType::Const && type != TokenType::Remember) {
      throw std::invalid_argument("На верхнем уровне библиотеки допускаются только using, объявления функций, структур, переменных и констант");
    }

    context.moveTo(position);
    UniquePtr<ast::Statement> parsedStatement;
    switch (type) {
      case TokenType::Function:
        parsedStatement = statements.parseFunction();
        break;
      case TokenType::Struct:
        parsedStatement = statements.parseStruct();
        break;
      default:
        parsedStatement = statements.parseStatement(false, false);
        break;
    }

    statements.requireStatementEnd();
    file.statements.push_back(std::move(parsedStatement));
  }
  throw std::invalid_argument("Ожидался токен конца файла");
}
