#ifndef DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H
#define DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H

#include "ds/dict/Dict.h"
#include "fluora/native/nativeFunction.h"
#include "smart_pointers/UniquePtr.h"

#include <string>

namespace minilang {

class NativeFunctionRegistry {
public:
  NativeFunctionRegistry() = default;
  NativeFunctionRegistry(const NativeFunctionRegistry&) = delete;
  NativeFunctionRegistry& operator=(const NativeFunctionRegistry&) = delete;

  NativeFunctionRegistry(NativeFunctionRegistry&&) noexcept = default;
  NativeFunctionRegistry& operator=(NativeFunctionRegistry&&) noexcept = default;

  // Реестр владеет функциями; связанные внешние ресурсы должны жить до его разрушения
  void add(UniquePtr<NativeFunction> function);

  // Заимствованный указатель действует до разрушения реестра, nullptr означает отсутствие имени
  [[nodiscard]] const NativeFunction* find(const std::string& name) const;

private:
  Dict<std::string, UniquePtr<NativeFunction>> functions;
};

}

#endif // DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H
