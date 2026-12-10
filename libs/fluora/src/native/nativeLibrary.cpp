#include "fluora/native/nativeLibrary.h"
#include "fluora/native/plugin.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace minilang {
namespace {
std::string copyString(const FluoraNativeString& text) {
  if (!text.data && text.size) throw std::runtime_error("Неверная строка native-плагина");
  return text.size ? std::string(text.data, text.size) : std::string{};
}

class PluginFunction : public NativeFunction {
public:
  explicit PluginFunction(const FluoraNativeFunction& descriptor)
    : functionName(descriptor.name), argumentCount(descriptor.arity), callback(descriptor.invoke) {}
  std::string name() const override { return functionName; }
  std::size_t arity() const override { return argumentCount; }
  Value invoke(const Array<Value>& arguments) const override {
    if (arguments.size() != argumentCount) throw std::invalid_argument("Неверное число аргументов: " + functionName);
    Array<FluoraNativeValue> values;
    for (const auto& argument : arguments) {
      FluoraNativeValue value{};
      if (const auto* number = std::get_if<double>(&argument)) {
        value.type = FLUORA_NATIVE_NUMBER;
        value.number = *number;
      } else if (const auto* boolean = std::get_if<bool>(&argument)) {
        value.type = FLUORA_NATIVE_BOOL;
        value.boolean = *boolean;
      } else if (const auto* text = std::get_if<std::string>(&argument)) {
        value.type = FLUORA_NATIVE_STRING;
        value.string = {text->data(), text->size()};
      } else throw std::invalid_argument("Native ABI поддерживает только числа, bool и строки: " + functionName);
      values.push_back(value);
    }
    FluoraNativeValue result{};
    result.type = UINT32_MAX;
    FluoraNativeString error{};
    const auto status = callback(values.size() ? &values[0] : nullptr, values.size(), &result, &error);
    if (status != 0) throw std::runtime_error("Ошибка native-функции " + functionName + ": " + copyString(error));
    switch (result.type) {
      case FLUORA_NATIVE_NUMBER: return result.number;
      case FLUORA_NATIVE_BOOL:
        if (result.boolean > 1) throw std::runtime_error("Некорректный bool native-плагина");
        return result.boolean != 0;
      case FLUORA_NATIVE_STRING: return copyString(result.string);
      default: throw std::runtime_error("Некорректный тип результата native-плагина");
    }
  }
private:
  std::string functionName;
  std::size_t argumentCount;
  FluoraNativeInvoke callback;
};
}

NativeLibrary::NativeLibrary(const std::filesystem::path& path) {
  if (!path.is_absolute() || path.string().find('\0') != std::string::npos) {
    throw std::invalid_argument("Ожидался абсолютный путь native-библиотеки без нулевых байтов");
  }
#ifdef _WIN32
  handle = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  if (!handle) throw std::runtime_error("Не удалось загрузить native-библиотеку: " + path.string());
#else
  handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (!handle) throw std::runtime_error("Не удалось загрузить native-библиотеку: " + std::string(dlerror()));
#endif
}

NativeLibrary::~NativeLibrary() {
  if (!handle) return;
#ifdef _WIN32
  FreeLibrary(static_cast<HMODULE>(handle));
#else
  dlclose(handle);
#endif
}

void NativeLibrary::registerFunctions(NativeFunctionRegistry& registry) const {
#ifdef _WIN32
  const auto init = reinterpret_cast<FluoraNativeInit>(GetProcAddress(static_cast<HMODULE>(handle), "fluoraPluginInitV1"));
#else
  const auto init = reinterpret_cast<FluoraNativeInit>(dlsym(handle, "fluoraPluginInitV1"));
#endif
  if (!init) throw std::runtime_error("Отсутствует fluoraPluginInitV1");
  const auto* plugin = init();
  if (!plugin || plugin->version != 1 || plugin->size < sizeof(FluoraNativePlugin) ||
      plugin->count > 4096 || (plugin->count && !plugin->functions)) {
    throw std::runtime_error("Несовместимый описатель native-плагина");
  }
  for (std::size_t i = 0; i < plugin->count; ++i) {
    const auto& function = plugin->functions[i];
    if (!function.name || !function.invoke) throw std::runtime_error("Неполный описатель native-функции");
    registry.add(UniquePtr<NativeFunction>(new PluginFunction(function)));
  }
}

}
