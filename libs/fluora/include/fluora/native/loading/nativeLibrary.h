#ifndef DATASTRUCTURES_NATIVE_LIBRARY_H
#define DATASTRUCTURES_NATIVE_LIBRARY_H

#include "fluora/native/functions/nativeFunctionRegistry.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
#include <filesystem>

namespace minilang {

class NativeLibrary {
private:
  void* handle = nullptr;
  UniquePtr<NativePluginDescriptor> descriptor;
public:
  explicit NativeLibrary(const std::filesystem::path& path);

  NativeLibrary(const NativeLibrary&) = delete;
  NativeLibrary& operator=(const NativeLibrary&) = delete;

  // Реестр должен быть разрушен раньше библиотеки, которой принадлежат callbacks
  void registerFunctions(NativeFunctionRegistry& registry) const;

  ~NativeLibrary();
};

}

#endif // DATASTRUCTURES_NATIVE_LIBRARY_H
