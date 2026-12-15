#ifndef DATASTRUCTURES_INTERPRETER_H
#define DATASTRUCTURES_INTERPRETER_H

#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include "fluora/ast/statements.h"
#include "fluora/runtime/environment.h"
#include "fluora/runtime/runtimeError.h"
#include "fluora/runtime/modules/observer.h"

namespace fluora {
class NativeFunctionRegistry;
struct PreparedProgram;
}

#include <iosfwd>

class Interpreter {
public:
  using Value = fluora::Environment::Value;
  using Observer = fluora::RuntimeObserver;

  static void execute(const fluora::PreparedProgram& program, std::istream& input, std::ostream& output, Observer* trace = nullptr);
  static void execute(const fluora::PreparedProgram& program, std::ostream& output, Observer* trace = nullptr);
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
                      const fluora::NativeFunctionRegistry& nativeFunctions, Observer* trace = nullptr);
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                      std::ostream& output, const fluora::NativeFunctionRegistry& nativeFunctions,
                      Observer* trace = nullptr);
private:
  static void run(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                  std::ostream& output, const fluora::NativeFunctionRegistry& nativeFunctions,
                  Observer* trace, bool inputAvailable, const Dict<const void*, std::string>* sources);
};

#endif //DATASTRUCTURES_INTERPRETER_H
