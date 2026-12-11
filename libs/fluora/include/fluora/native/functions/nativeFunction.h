#ifndef DATASTRUCTURES_NATIVE_FUNCTION_H
#define DATASTRUCTURES_NATIVE_FUNCTION_H

#include "ds/array/Array.h"
#include "fluora/runtime/value.h"

#include <cstddef>
#include <string>

namespace minilang {
struct ExecutionContext;

class NativeFunction {
public:
  [[nodiscard]] virtual std::string name() const = 0;
  [[nodiscard]] virtual std::size_t arity() const = 0;

  [[nodiscard]] virtual Value invoke(const Array<Value>& arguments) const = 0;

  [[nodiscard]] virtual bool acceptsArrays() const { return false; }
  virtual Value invoke(const Array<Value>& arguments, ExecutionContext&) const { return invoke(arguments); }
  virtual ~NativeFunction() = default;
};

}

#endif // DATASTRUCTURES_NATIVE_FUNCTION_H
