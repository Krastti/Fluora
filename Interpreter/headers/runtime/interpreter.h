#ifndef DATASTRUCTURES_INTERPRETER_H
#define DATASTRUCTURES_INTERPRETER_H

#include "Array/Array.h"
#include "Optional/Optional.h"
#include "UniquePtr.h"
#include "environment.h"
#include "ast/statements.h"
#include "ast/visitors.h"

#include <iosfwd>
#include <string>

class Interpreter : public ast::ExprVisitor, public ast::StatementVisitor {
public:
  using Value = minilang::Environment::Value;
  using Variables = minilang::Environment::Variables;

  struct Observer {
    virtual ~Observer() = default;
    virtual void enterStatement(const ast::Statement& statement) = 0;
    virtual void enterExpression(const ast::Expr& expression) = 0;

    // Значение передаётся только при успешном завершении evaluate.
    virtual void leaveCall(const Value* value) = 0;
  };

  // Каждый запуск начинает с пустых таблиц переменных и функций. Поток должен жить до конца вызова.
  void execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
               Observer* trace = nullptr);

  // Потоки принадлежат вызывающему коду и должны жить до конца исполнения
  void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
               std::ostream& output, Observer* trace = nullptr);

  void visit(const ast::StructDeclaration& node) override;
  void visit(const ast::FieldAccess& node) override;
  void visit(const ast::FieldAssignment& node) override;
  void visit(const ast::NumberLiteral& node) override;
  void visit(const ast::Identifier& node) override;
  void visit(const ast::StringLiteral& node) override;
  void visit(const ast::Call& node) override;
  void visit(const ast::Binary& node) override;
  void visit(const ast::Update& node) override;

  void visit(const ast::Remember& node) override;
  void visit(const ast::UpdateStatement& node) override;
  void visit(const ast::Print& node) override;
  void visit(const ast::Return& node) override;
  void visit(const ast::When& node) override;
  void visit(const ast::RepeatWhile& node) override;
  void visit(const ast::For& node) override;
  void visit(const ast::Function& node) override;
  void visit(const ast::BreakStatement& node) override;
  void visit(const ast::ContinueStatement& node) override;

private:
  using FunctionTable = Map<std::string, const ast::Function*>;

  using StructTable = Map<std::string, const ast::StructDeclaration*>;

  minilang::Environment environment;
  StructTable* structures = nullptr;
  FunctionTable* functions = nullptr;

  // visit возвращает void, поэтому результат выражения сохраняем отдельно.
  Optional<Value> lastValue;
  // Слот принадлежит активному вызову и восстанавливается при выходе из него
  Optional<Value>* currentReturn = nullptr;
  enum class LoopControl { None, Break, Continue };
  LoopControl loopControl = LoopControl::None;
  std::istream* input = nullptr;
  std::ostream* output = nullptr;
  Observer* observer = nullptr;

  // Забирает результат после accept, до перехода к следующему выражению.
  Value evaluate(const ast::Expr& expression);
  // Разрешает только путь от существующей переменной через поля
  // Только последнее поле цели присваивания может ещё не иметь значения
  Value& resolveTarget(const ast::Expr& expression, bool allowUninitialized = false);
  double lookupNumber(const std::string& name) const;
  bool evaluateCondition(const ast::ExpressionTree& condition, const char* instruction);
  void executeStatements(const Array<UniquePtr<ast::Statement>>& statements);
  void executeStatement(const ast::Statement& statement);
};

#endif //DATASTRUCTURES_INTERPRETER_H
