#include "fluora/native/loading/nativeLibrary.h"
#include "fluora/native/abi/plugin.h"
#include "fluora/native/functions/pluginFunction.h"
#include "fluora/native/errors/nativeError.h"
#include <utility>

#include <stdexcept>
#include <string>
#include <variant>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace minilang {
NativeLibrary::NativeLibrary(const std::filesystem::path& path) {
  if (!path.is_absolute() || path.string().find('\0') != std::string::npos) {
    throw std::invalid_argument("Ожидался абсолютный путь native-библиотеки без нулевых байтов");
  }
#ifdef _WIN32
  handle = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  if (!handle) throw NativeError(FLUORA_NATIVE_LOAD, "Не удалось загрузить native-библиотеку: " + path.string());
#else
  handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (!handle) throw NativeError(FLUORA_NATIVE_LOAD, "Не удалось загрузить native-библиотеку: " + std::string(dlerror()));
#endif
  try {
#ifdef _WIN32
    const auto init = reinterpret_cast<FluoraNativeInit>(GetProcAddress(static_cast<HMODULE>(handle), "fluoraPluginInit"));
#else
    const auto init = reinterpret_cast<FluoraNativeInit>(dlsym(handle, "fluoraPluginInit"));
#endif
    descriptor = NativePluginDescriptor::load(init, path.string());
  } catch (...) {
#ifdef _WIN32
    FreeLibrary(static_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
    handle = nullptr;
    throw;
  }
}


void NativeLibrary::registerFunctions(NativeFunctionRegistry& registry) const {
  Array<UniquePtr<NativeFunction>> functions;
  for (uint32_t i = 0; i < descriptor->plugin->functionCount; ++i) {
    functions.push_back(UniquePtr<NativeFunction>(new PluginFunction(*descriptor, descriptor->plugin->functions[i])));
  }
  registry.addPackage(std::move(functions), descriptor.get());
}

NativeLibrary::~NativeLibrary() {
  if (!handle) return;
#ifdef _WIN32
  FreeLibrary(static_cast<HMODULE>(handle));
#else
  dlclose(handle);
#endif
}

}
