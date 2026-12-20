#ifndef DATASTRUCTURES_AST_VISITORS_H
#define DATASTRUCTURES_AST_VISITORS_H
#include "expressions.h"

namespace ast {

struct ArrayDeclaration;
struct IndexAssignment;
struct ArrayInitializer;
struct IndexAccess;
struct FieldAccess;
struct StructDeclaration;
struct FieldAssignment;
struct NumberLiteral;
struct IntegerLiteral;
struct Identifier;
struct StringLiteral;
struct Binary;
struct Remember;
struct Global;
struct Print;
struct TryExcept;
struct Throw;
struct Return;
struct When;
struct RepeatWhile;
struct For;
struct Call;
struct Function;
struct Update;
struct UpdateStatement;
struct BreakStatement;
struct ContinueStatement;

struct ExprVisitor {
  virtual ~ExprVisitor() = default;

  virtual void visit(const ArrayInitializer& node);
  virtual void visit(const IndexAccess& node) = 0;
  virtual void visit(const FieldAccess& node) = 0;
  virtual void visit(const NumberLiteral& node) = 0;
  virtual void visit(const IntegerLiteral& node) = 0;
  virtual void visit(const Identifier& node) = 0;
  virtual void visit(const StringLiteral& node) = 0;
  virtual void visit(const Call& node) = 0;
  virtual void visit(const Binary& node) = 0;
  virtual void visit(const Update& node) = 0;
};

struct StatementVisitor {
  virtual ~StatementVisitor() = default;

  virtual void visit(const ArrayDeclaration& node) = 0;
  virtual void visit(const IndexAssignment& node) = 0;
  virtual void visit(const StructDeclaration& node) = 0;
  virtual void visit(const FieldAssignment& node) = 0;
  virtual void visit(const Global& node) = 0;
  virtual void visit(const Remember& node) = 0;
  virtual void visit(const Print& node) = 0;
  virtual void visit(const TryExcept& node) = 0;
  virtual void visit(const Throw& node) = 0;
  virtual void visit(const Return& node) = 0;
  virtual void visit(const When& node) = 0;
  virtual void visit(const RepeatWhile& node) = 0;
  virtual void visit(const For& node) = 0;
  virtual void visit(const Function& node) = 0;
  virtual void visit(const UpdateStatement& node) = 0;
  virtual void visit(const BreakStatement& node) = 0;
  virtual void visit(const ContinueStatement& node) = 0;
};

}

#endif //DATASTRUCTURES_AST_VISITORS_H
