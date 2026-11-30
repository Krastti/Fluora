#ifndef DATASTRUCTURES_EXECUTION_CONTEXT_H
#define DATASTRUCTURES_EXECUTION_CONTEXT_H

#include "Array/Array.h"
#include "Optional/Optional.h"
#include "RedBlackTree.h"
#include "runtime/environment.h"
#include "runtime/modules/observer.h"

#include <functional>
#include <iosfwd>
#include <string>

namespace ast {
struct Function;
struct StructDeclaration;
}

namespace minilang {

struct ExecutionContext {
  enum class LoopControl { None, Break, Continue };

  ExecutionContext(std::istream& input, std::ostream& output, RuntimeObserver* observer);

  // При раскрутке стека сохраняем исходное исключение, даже если callback завершения тоже бросит
  void leaveFailedCall() const noexcept;

  Environment environment;

  // Объявления заимствуются у AST на время запуска
  Map<std::string, const ast::StructDeclaration*> structures;
  Map<std::string, const ast::Function*> functions;

  // Слот принадлежит активному кадру функции
  Optional<Value>* currentReturn = nullptr;
  LoopControl loopControl = LoopControl::None;

  std::istream& input;
  std::ostream& output;
  RuntimeObserver* const observer;

  // Фасад связывает вызов функции из выражения с исполнением её тела
  std::function<Value(const ast::Function&, const Array<Value>&)> executeFunction;
};

}

#endif //DATASTRUCTURES_EXECUTION_CONTEXT_H
