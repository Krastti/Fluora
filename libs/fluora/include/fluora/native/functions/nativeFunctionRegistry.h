#ifndef DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H
#define DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H

#include "ds/dict/Dict.h"
#include "fluora/native/functions/nativeFunction.h"
#include "smart_pointers/UniquePtr.h"

#include <string>

namespace minilang {
class NativePluginDescriptor;

class NativeFunctionRegistry {
private:
  struct Package {
    Dict<std::string, UniquePtr<NativeFunction>> functions;
    const NativePluginDescriptor* module = nullptr;
    UniquePtr<Package> previous;
  };
  UniquePtr<Package> packages;
  void clear() noexcept;
public:
  NativeFunctionRegistry() = default;
  ~NativeFunctionRegistry();

  NativeFunctionRegistry(const NativeFunctionRegistry&) = delete;
  NativeFunctionRegistry& operator=(const NativeFunctionRegistry&) = delete;

  NativeFunctionRegistry(NativeFunctionRegistry&&) noexcept = default;
  NativeFunctionRegistry& operator=(NativeFunctionRegistry&& other) noexcept;

  // Реестр владеет функциями. Связанные внешние ресурсы должны жить до его разрушения
  void add(UniquePtr<NativeFunction> function);
  // Полностью готовим пакет до единственного не бросающего перемещения владельца
  void addPackage(Array<UniquePtr<NativeFunction>> functions, const NativePluginDescriptor* module = nullptr);
  [[nodiscard]] Array<const NativePluginDescriptor*> modules() const;

  // Заимствованный указатель действует до разрушения реестра, nullptr означает отсутствие имени
  [[nodiscard]] const NativeFunction* find(const std::string& name) const;
};

}

#endif // DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H
