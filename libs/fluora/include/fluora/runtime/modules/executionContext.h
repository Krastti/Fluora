#ifndef DATASTRUCTURES_EXECUTION_CONTEXT_H
#define DATASTRUCTURES_EXECUTION_CONTEXT_H

#include "ds/optional/Optional.h"
#include "ds/array/Array.h"
#include "fluora/native/functions/nativeFunctionRegistry.h"
#include "fluora/runtime/modules/executionControl.h"
#include "ds/dict/Dict.h"
#include "fluora/runtime/environment.h"
#include "fluora/runtime/modules/observer.h"

#include <functional>
#include <iosfwd>
#include <string>
#include <string_view>

namespace ast {
struct Function;
struct StructDeclaration;
}

namespace fluora {

struct ExecutionFrame {
  enum class Kind { Program, Function };

  explicit ExecutionFrame(const Kind kind) : kind(kind) {}

  const Kind kind;
  ExecutionControl control;
};

class NativeRunSession;

struct ExecutionContext {
  ExecutionContext(std::istream& input, std::ostream& output, RuntimeObserver* observer);
  ExecutionContext(const ExecutionContext&) = delete;
  ExecutionContext& operator=(const ExecutionContext&) = delete;
  ExecutionContext(ExecutionContext&&) = delete;
  ExecutionContext& operator=(ExecutionContext&&) = delete;

  // При раскрутке стека сохраняем исходное исключение, даже если callback завершения тоже бросит
  void leaveFailedCall() const noexcept;

  // Реестр заимствуется у вызывающего кода только на время запуска
  const NativeFunctionRegistry* nativeFunctions = nullptr;

  NativeRunSession* nativeSession = nullptr;
  bool nativeInputAvailable = true;
  const Dict<const void*, std::string>* sources = nullptr;
  // Заимствует путь из неизменяемой таблицы PreparedProgram на время запуска
  std::string_view source;
  Environment environment;

  // Объявления заимствуются у AST на время запуска
  Dict<std::string, const ast::StructDeclaration*> structures;
  Dict<std::string, const ast::Function*> functions;

  ExecutionFrame rootFrame{ExecutionFrame::Kind::Program};
  // Заимствует корневой кадр или живой локальный кадр активного вызова
  ExecutionFrame* currentFrame = &rootFrame;

  std::istream& input;
  std::ostream& output;
  RuntimeObserver* const observer;

  // Фасад связывает вызов функции из выражения с исполнением её тела
  std::function<Optional<Value>(const ast::Function&, const Array<Value>&)> executeFunction;
};

}

#endif //DATASTRUCTURES_EXECUTION_CONTEXT_H
