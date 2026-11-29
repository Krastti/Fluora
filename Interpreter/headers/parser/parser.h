#ifndef DATASTRUCTURES_PARSER_H
#define DATASTRUCTURES_PARSER_H

#include "Array/Array.h"
#include "UniquePtr.h"
#include "ast/statements.h"
#include "lexer/token.h"

#include <cstddef>
#include <initializer_list>
#include <string>

// Собирает дерево программы из токенов.
class Parser {
public:
  enum class SourceKind { Main, Library };

  struct ParsedFile {
    Array<std::string> imports;
    Array<UniquePtr<ast::Statement>> statements;
  };

  // Отделяет начальные подключения от инструкций, проверяет содержимое библиотеки.
  static ParsedFile parseFile(const Array<Token>& tokens, SourceKind kind = SourceKind::Main);

  // Собирает инструкции программы по порядку. В конце массива токенов ожидает EOF.
  static Array<UniquePtr<ast::Statement>> parse(const Array<Token>& tokens);

private:
  // nextPosition — индекс следующего непрочитанного токена.
  struct ParsedExpr {
    ast::ExpressionTree expression;
    std::size_t nextPosition;
  };

  // Хранит разобранную инструкцию и позицию для продолжения разбора.
  struct ParsedStatement {
    UniquePtr<ast::Statement> statement;
    std::size_t nextPosition;
  };

  struct ParsedBody {
    Array<UniquePtr<ast::Statement>> statements;
    std::size_t nextPosition;
  };

  // Функция, которая разбирает операнд на следующем уровне приоритета.
  using ExpressionParser = ParsedExpr (*)(const Array<Token>&, std::size_t);

  // Возвращает токен нужного типа или выбрасывает исключение с переданным сообщением.
  static const Token& requireToken(const Array<Token>& tokens, std::size_t position,
                                  TokenType expected, const char* message);

  // Проверяет, что после инструкции идёт перевод строки или EOF.
  static void requireStatementEnd(const Array<Token>& tokens, std::size_t position);

  // Контекст функции разрешает return и передаётся во вложенные блоки
  static ParsedStatement parseStatement(const Array<Token>& tokens, std::size_t position,
                                       bool inFunction, bool inLoop = false);

  static ParsedStatement parseFunction(const Array<Token>& tokens, std::size_t position);

  // Собирает инструкции до маркера окончания, сохраняя контекст функции
  static ParsedBody parseBody(const Array<Token>& tokens, std::size_t position,
                              std::initializer_list<TokenType> terminators, const char* blockName,
                              bool inFunction, bool inLoop = false);

  // Создаёт лист дерева из токена числа, строки или имени переменной.
  static ast::ExpressionTree parseOperand(const Array<Token>& tokens, std::size_t position);

  // Разбирает простой операнд, отрицательное число или выражение в скобках.
  static ParsedExpr parsePrimary(const Array<Token>& tokens, std::size_t position);

  // Разбирает префиксное и постфиксное изменение переменной.
  static ParsedExpr parseUnary(const Array<Token>& tokens, std::size_t position);

  // Разбирает * и /, получая операнды через parseUnary.
  static ParsedExpr parseMultiplication(const Array<Token>& tokens, std::size_t position);

  // Разбирает + и -, сначала собирая произведения и частные.
  static ParsedExpr parseAddition(const Array<Token>& tokens, std::size_t position);

  // Разбирает <, <=, > и >= после арифметических операций.
  static ParsedExpr parseComparison(const Array<Token>& tokens, std::size_t position);

  // Разбирает == и !=. Разбор выражения начинается здесь, потому что у этих операций самый низкий приоритет.
  static ParsedExpr parseEquality(const Array<Token>& tokens, std::size_t position);

  // Собирает цепочку операций одного уровня слева направо, разбирая операнды на следующем уровне.
  static ParsedExpr parseBinaryChain(const Array<Token>& tokens, std::size_t position,
                                    ExpressionParser parseOperandAtNextLevel,
                                    std::initializer_list<TokenType> operations);
};

#endif //DATASTRUCTURES_PARSER_H
