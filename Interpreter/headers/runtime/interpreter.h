#ifndef DATASTRUCTURES_INTERPRETER_H
#define DATASTRUCTURES_INTERPRETER_H

#include "Array/Array.h"
#include "UniquePtr.h"
#include "ast/statements.h"
#include "runtime/environment.h"
#include "runtime/modules/observer.h"

#include <iosfwd>

class Interpreter {
public:
  using Value = minilang::Environment::Value;
  using Variables = minilang::Environment::Variables;
  using Observer = minilang::RuntimeObserver;

  Interpreter() = default;
  Interpreter(const Interpreter&) = delete;
  Interpreter& operator=(const Interpreter&) = delete;

  // Запускает программу с пустым вводом
  void execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
               Observer* trace = nullptr);

  // Потоки и наблюдатель принадлежат вызывающему коду и действуют до конца исполнения
  void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
               std::ostream& output, Observer* trace = nullptr);
};

#endif //DATASTRUCTURES_INTERPRETER_H
