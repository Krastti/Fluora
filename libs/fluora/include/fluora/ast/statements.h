#ifndef DATASTRUCTURES_AST_STATEMENTS_H
#define DATASTRUCTURES_AST_STATEMENTS_H

#include "ds/array/Array.h"
#include "ds/optional/Optional.h"
#include "smart_pointers/UniquePtr.h"
#include "fluora/ast/expressionTree.h"
#include "fluora/lexer/sourcePosition.h"

#include <cstddef>
#include <string>

namespace ast {

struct StatementVisitor;

struct Statement {
  fluora::SourcePosition position{};
  virtual ~Statement() = default;
  virtual void accept(StatementVisitor& visitor) const = 0;
};

struct BreakStatement : Statement {
  void accept(StatementVisitor& visitor) const override;
};

struct ContinueStatement : Statement {
  void accept(StatementVisitor& visitor) const override;
};

struct StructDeclaration : Statement {
  std::string name;
  Array<std::string> fields;

  // Пустое дерево в позиции поля означает отсутствие значения по умолчанию
  Array<ExpressionTree> defaults;

  StructDeclaration(std::string name, Array<std::string> fields,
                    Array<ExpressionTree> defaults = {});
  void accept(StatementVisitor& visitor) const override;
};

struct FieldAssignment : Statement {
  ExpressionTree target;
  ExpressionTree right;

  FieldAssignment(ExpressionTree target, ExpressionTree right);
  void accept(StatementVisitor& visitor) const override;
};

struct Global : Statement {
  std::string variable;

  explicit Global(std::string variable);
  void accept(StatementVisitor& visitor) const override;
};

struct ArrayDeclaration : Statement {
  std::string variable;
  mutable std::size_t localSlot = noLocalSlot;
  Optional<ExpressionTree> size;
  Array<ExpressionTree> initializers;

  bool isDeclaration;

  ArrayDeclaration(std::string variable, Optional<ExpressionTree> size, Array<ExpressionTree> initializers,
                   bool isDeclaration = false);
  void accept(StatementVisitor& visitor) const override;
};

struct IndexAssignment : Statement {
  std::string variable;
  mutable std::size_t localSlot = noLocalSlot;
  ExpressionTree index;
  Array<ExpressionTree> additionalIndices;
  ExpressionTree right;

  IndexAssignment(std::string variable, ExpressionTree index, ExpressionTree right,
                  Array<ExpressionTree> additionalIndices = {});
  void accept(StatementVisitor& visitor) const override;
};

enum class VariableWrite {
  Legacy,
  Declaration,
  Assignment
};

struct Remember : Statement {
  std::string variable;
  mutable std::size_t localSlot = noLocalSlot;
  ExpressionTree right;
  TokenType operation;
  bool isConstant;

  VariableWrite write;

  Remember(std::string variable, ExpressionTree right, TokenType operation = TokenType::Equals,
           bool isConstant = false, VariableWrite write = VariableWrite::Legacy);
  void accept(StatementVisitor& visitor) const override;
};

// Изменение переменной или вызов функции, результат которого отбрасывается
struct UpdateStatement : Statement {
  ExpressionTree expression;

  explicit UpdateStatement(ExpressionTree expression);
  void accept(StatementVisitor& visitor) const override;
};

struct Print : Statement {
  ExpressionTree forOutput;

  explicit Print(ExpressionTree forOutput);
  void accept(StatementVisitor& visitor) const override;
};

struct Return : Statement {
  ExpressionTree expression;

  explicit Return(ExpressionTree expression);
  void accept(StatementVisitor& visitor) const override;
};

struct TryExcept : Statement {
  Array<UniquePtr<Statement>> body;
  Array<UniquePtr<Statement>> handler;
  void accept(StatementVisitor& visitor) const override;
};

struct Throw : Statement {
  ExpressionTree expression;

  explicit Throw(ExpressionTree expression);
  void accept(StatementVisitor& visitor) const override;
};

struct When : Statement {
  ExpressionTree condition;
  Array<UniquePtr<Statement>> thenBranch;
  Array<UniquePtr<Statement>> otherwiseBranch;

  explicit When(ExpressionTree condition, Array<UniquePtr<Statement>> thenBranch,
    Array<UniquePtr<Statement>> otherwiseBranch);
  void accept(StatementVisitor& visitor) const override;
};

struct RepeatWhile : Statement {
  ExpressionTree condition;
  Array<UniquePtr<Statement>> body;

  explicit RepeatWhile(ExpressionTree condition, Array<UniquePtr<Statement>> body);
  void accept(StatementVisitor& visitor) const override;
};

struct For : Statement {
  std::string variable;
  ExpressionTree stop;
  Array<UniquePtr<Statement>> body;

  For(std::string variable, ExpressionTree stop, Array<UniquePtr<Statement>> body);
  void accept(StatementVisitor& visitor) const override;
};

struct Function : Statement {
  std::string name;
  Array<std::string> parameters;
  Array<UniquePtr<Statement>> body;
  ExpressionTree result;

  // Имена слотов определяются после чтения тела; параметры занимают первые позиции
  Array<std::string> localSlotNames;

  Function(std::string name, Array<std::string> parameters, ExpressionTree result,
           Array<UniquePtr<Statement>> body = {});
  void accept(StatementVisitor& visitor) const override;
};

}

#endif //DATASTRUCTURES_AST_STATEMENTS_H
