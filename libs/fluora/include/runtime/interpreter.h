#ifndef DATASTRUCTURES_INTERPRETER_H
#define DATASTRUCTURES_INTERPRETER_H

#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include "ast/statements.h"
#include "environment/environment.h"
#include "runtime/runtimeError.h"

namespace fluora {
class NativeFunctionRegistry;
struct PreparedProgram;
}

#include <iosfwd>

class Interpreter {
public:
  using Value = fluora::Environment::Value;

  Interpreter() = default;
  Interpreter(const Interpreter&) = delete;
  Interpreter& operator=(const Interpreter&) = delete;

  static void execute(const fluora::PreparedProgram& program, std::istream& input, std::ostream& output);
  static void execute(const fluora::PreparedProgram& program, std::ostream& output);

  // Запускает программу с пустым вводом
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output);

  // Потоки принадлежат вызывающему коду и действуют до конца исполнения
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                      std::ostream& output);
  // Реестр и принадлежащие ему функции должны жить до завершения запуска
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
                      const fluora::NativeFunctionRegistry& nativeFunctions);
  static void execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                      std::ostream& output, const fluora::NativeFunctionRegistry& nativeFunctions);
private:
  static void run(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                  std::ostream& output, const fluora::NativeFunctionRegistry& nativeFunctions,
                  bool inputAvailable, const Dict<const void*, std::string>* sources);
};

#endif //DATASTRUCTURES_INTERPRETER_H
