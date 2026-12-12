#ifndef DATASTRUCTURES_NATIVE_FUNCTION_H
#define DATASTRUCTURES_NATIVE_FUNCTION_H

#include "ds/array/Array.h"
#include "fluora/runtime/value.h"

#include <cstddef>
#include <string>

namespace minilang {
struct ExecutionContext;

// Общий интерфейс нативной функции, по которому интерпретатор узнаёт её имя и вызывает её
class NativeFunction {
public:
  // Возвращает имя, по которому функцию можно найти при выполнении программы
  [[nodiscard]] virtual std::string name() const = 0;
  // Возвращает ожидаемое количество аргументов для проверки вызова
  [[nodiscard]] virtual std::size_t arity() const = 0;

  // Выполняет функцию с переданными значениями и возвращает результат
  [[nodiscard]] virtual Value invoke(const Array<Value>& arguments) const = 0;

  // Сообщает, можно ли передавать массив целиком; по умолчанию это запрещено
  [[nodiscard]] virtual bool acceptsArrays() const { return false; }
  // Позволяет реализации использовать контекст исполнения; по умолчанию вызывает обычный invoke
  virtual Value invoke(const Array<Value>& arguments, ExecutionContext&) const { return invoke(arguments); }
  // Позволяет правильно уничтожить реализацию функции через указатель на общий интерфейс
  virtual ~NativeFunction() = default;
};

}

#endif // DATASTRUCTURES_NATIVE_FUNCTION_H
