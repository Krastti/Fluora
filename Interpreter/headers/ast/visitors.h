#ifndef DATASTRUCTURES_AST_VISITORS_H
#define DATASTRUCTURES_AST_VISITORS_H

#include <stdexcept>

namespace ast {

struct FieldAccess;
struct StructDeclaration;
struct FieldAssignment;
struct NumberLiteral;
struct Identifier;
struct StringLiteral;
struct Binary;
struct Remember;
struct Global;
struct Print;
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

  // Пока потребитель не поддерживает поля, обход завершается явной ошибкой
  virtual void visit(const FieldAccess&) {
    throw std::logic_error("Посетитель не поддерживает чтение поля");
  }
  virtual void visit(const NumberLiteral& node) = 0;
  virtual void visit(const Identifier& node) = 0;
  virtual void visit(const StringLiteral& node) = 0;
  virtual void visit(const Call& node) = 0;
  virtual void visit(const Binary& node) = 0;
  virtual void visit(const Update& node) = 0;
};

struct StatementVisitor {
  virtual ~StatementVisitor() = default;

  // Объявления и присваивания ещё не имеют семантики выполнения
  virtual void visit(const StructDeclaration&) {
    throw std::logic_error("Посетитель не поддерживает объявление структуры");
  }
  virtual void visit(const FieldAssignment&) {
    throw std::logic_error("Посетитель не поддерживает присваивание полю");
  }
  // Потребитель без поддержки global завершает обход явной ошибкой
  virtual void visit(const Global&) {
    throw std::logic_error("Посетитель не поддерживает global");
  }
  virtual void visit(const Remember& node) = 0;
  virtual void visit(const Print& node) = 0;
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
