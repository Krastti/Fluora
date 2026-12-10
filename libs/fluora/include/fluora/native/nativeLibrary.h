#ifndef DATASTRUCTURES_NATIVE_LIBRARY_H
#define DATASTRUCTURES_NATIVE_LIBRARY_H

#include "fluora/native/nativeFunctionRegistry.h"
#include <filesystem>

namespace minilang {

class NativeLibrary {
public:
  explicit NativeLibrary(const std::filesystem::path& path);
  NativeLibrary(const NativeLibrary&) = delete;
  NativeLibrary& operator=(const NativeLibrary&) = delete;
  ~NativeLibrary();

  // Реестр должен быть разрушен раньше библиотеки, которой принадлежат callbacks
  void registerFunctions(NativeFunctionRegistry& registry) const;

private:
  void* handle = nullptr;
};

}

#endif // DATASTRUCTURES_NATIVE_LIBRARY_H
