#ifndef DATASTRUCTURES_INTERPRETER_H
#define DATASTRUCTURES_INTERPRETER_H

#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include "fluora/ast/statements.h"
#include "fluora/runtime/environment.h"
#include "fluora/runtime/modules/observer.h"

namespace minilang {
class NativeFunctionRegistry;
}

#include <iosfwd>

class Interpreter {
public:
  using Value = minilang::Environment::Value;
  using Observer = minilang::RuntimeObserver;

  Interpreter() = default;
  Interpreter(const Interpreter&) = delete;
  Interpreter& operator=(const Interpreter&) = delete;

  // Запускает программу с пустым вводом
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
                      Observer* trace = nullptr);

  // Потоки и наблюдатель принадлежат вызывающему коду и действуют до конца исполнения
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                      std::ostream& output, Observer* trace = nullptr);
  // Реестр и принадлежащие ему функции должны жить до завершения запуска
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
                      const minilang::NativeFunctionRegistry& nativeFunctions, Observer* trace = nullptr);
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                      std::ostream& output, const minilang::NativeFunctionRegistry& nativeFunctions,
                      Observer* trace = nullptr);
};

#endif //DATASTRUCTURES_INTERPRETER_H
