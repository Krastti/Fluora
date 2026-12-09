#ifndef DATASTRUCTURES_RUNTIME_OBSERVER_H
#define DATASTRUCTURES_RUNTIME_OBSERVER_H

#include "fluora/runtime/value.h"

namespace ast {
struct Expr;
struct Statement;
}

namespace minilang {

struct RuntimeObserver {
  using Value = minilang::Value;

  virtual ~RuntimeObserver() = default;
  virtual void enterStatement(const ast::Statement& statement) = 0;
  virtual void enterExpression(const ast::Expr& expression) = 0;

  // Указатель на результат успешного выражения действует только до выхода из callback
  virtual void leaveCall(const Value* value) = 0;
};

}

#endif //DATASTRUCTURES_RUNTIME_OBSERVER_H
