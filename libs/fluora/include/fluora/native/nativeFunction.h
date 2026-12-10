#ifndef DATASTRUCTURES_NATIVE_FUNCTION_H
#define DATASTRUCTURES_NATIVE_FUNCTION_H

#include "ds/array/Array.h"
#include "fluora/runtime/value.h"

#include <cstddef>
#include <string>

namespace minilang {

class NativeFunction {
public:
  [[nodiscard]] virtual std::string name() const = 0;
  [[nodiscard]] virtual std::size_t arity() const = 0;

  // Аргументы принадлежат вызывающему коду и действуют только до завершения вызова
  // Реализация проверяет число и типы аргументов, ошибки сообщает исключениями
  [[nodiscard]] virtual Value invoke(const Array<Value>& arguments) const = 0;

  virtual ~NativeFunction() = default;
};

}

#endif // DATASTRUCTURES_NATIVE_FUNCTION_H
