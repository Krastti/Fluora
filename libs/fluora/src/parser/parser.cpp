#include "fluora/parser/parser.h"
#include "fluora/parser/modules/StatementParser.h"
#include "fluora/parser/modules/localSlotResolver.h"
#include <stdexcept>
#include <utility>
#include <cstddef>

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
        const bool native = position + 1 < tokens.size() && tokens[position + 1].type == TokenType::Native;
        const auto pathPosition = position + (native ? 2 : 1);
        const auto& path = context.requireToken(pathPosition, TokenType::String,
                                        "Ожидался путь в двойных кавычках после using");
        if (path.lexeme.size() < 3 || path.lexeme.front() != '"' || path.lexeme.back() != '"') {
          throw std::invalid_argument("Ожидался непустой путь в двойных кавычках после using");
        }
        context.moveTo(pathPosition + 1);
        statements.requireStatementEnd();
        file.imports.push_back(path.lexeme.substr(1, path.lexeme.size() - 2));
        file.nativeImports.push_back(native);
        continue;
      }
      default:
        break;
    }
    if (kind == SourceKind::Library && type != TokenType::Function && type != TokenType::Struct &&
        type != TokenType::Const && type != TokenType::Var && type != TokenType::Remember) {
      throw std::invalid_argument("На верхнем уровне библиотеки допускаются только using, объявления функций, структур, переменных и констант");
    }

    context.moveTo(position);
    auto parsedStatement = statements.parseTopLevelStatement();

    statements.requireStatementEnd();
    if (auto* function = dynamic_cast<ast::Function*>(parsedStatement.get())) resolveLocalSlots(*function);
    file.statements.push_back(std::move(parsedStatement));
  }
  throw std::invalid_argument("Ожидался токен конца файла");
}
