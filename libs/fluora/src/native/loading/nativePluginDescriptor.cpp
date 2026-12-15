#include "fluora/native/loading/nativePluginDescriptor.h"
#include "fluora/native/errors/nativeError.h"
#include "ds/dict/Dict.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <utility>

namespace fluora {
namespace {
constexpr uint32_t supportedVersion = 2;
constexpr std::size_t maxNameLength = 255;
constexpr uint32_t maxFunctionCount = 4096;
constexpr uint32_t maxArgumentCount = 4096;
constexpr uint64_t supportedCapabilities = FLUORA_NATIVE_SCALARS | FLUORA_NATIVE_ARRAYS |
  FLUORA_NATIVE_STRUCTS | FLUORA_NATIVE_RESOURCES | FLUORA_NATIVE_CALLBACKS | FLUORA_NATIVE_IO;
}

UniquePtr<NativePluginDescriptor> NativePluginDescriptor::load(const FluoraNativeInit init, const std::string& path) {
  if (!init) {
    throw NativeError(FLUORA_NATIVE_COMPATIBILITY, "Отсутствует fluoraPluginInit: " + path);
  }

  const FluoraNativePlugin* descriptor = init();
  return UniquePtr(new NativePluginDescriptor(descriptor, path));
}

bool NativePluginDescriptor::validName(const std::string& name) {
  if (name.empty() || name.size() > maxNameLength) {
    return false;
  }

  const auto isIdentifierStart = [](const unsigned char character) {
    return (character >= 'a' && character <= 'z') ||
      (character >= 'A' && character <= 'Z') || character == '_';
  };
  if (!isIdentifierStart(name.front())) {
    return false;
  }

  for (const unsigned char character : name) {
    const bool isDigit = character >= '0' && character <= '9';
    if (!isIdentifierStart(character) && !isDigit) {
      return false;
    }
  }

  for (const char* keyword : {
    "var", "remember", "const", "print", "when", "otherwise", "end", "repeat", "while", "do",
    "for", "in", "range", "function", "return", "global", "struct", "using",
    "native", "break", "continue"
  }) {
    if (name == keyword) {
      return false;
    }
  }
  return true;
}

NativePluginDescriptor::NativePluginDescriptor(const FluoraNativePlugin* descriptor, std::string path)
  : plugin(descriptor), path(std::move(path)), capabilities(0) {
  if (!plugin || plugin->size < sizeof(FluoraNativePlugin) || plugin->version != supportedVersion) {
    throw NativeError(FLUORA_NATIVE_COMPATIBILITY, "размер или версия описателя: " + this->path);
  }

  const bool requiresScalars = (plugin->requiredCapabilities & FLUORA_NATIVE_SCALARS) != 0;
  const bool requiresUnsupportedCapabilities = (plugin->requiredCapabilities & ~supportedCapabilities) != 0;
  if (plugin->reserved || !requiresScalars || requiresUnsupportedCapabilities ||
      !plugin->start || !plugin->finish || plugin->functionCount > maxFunctionCount ||
      (plugin->functionCount && !plugin->functions)) {
    throw NativeError(FLUORA_NATIVE_COMPATIBILITY, "неполный описатель: " + this->path);
  }

  capabilities = (plugin->requiredCapabilities | plugin->optionalCapabilities) & supportedCapabilities;

  Dict<std::string, bool> names;
  for (uint32_t index = 0; index < plugin->functionCount; ++index) {
    const auto& function = plugin->functions[index];
    if (function.size < sizeof(FluoraNativeFunction) || !function.invoke ||
        function.arity > maxArgumentCount || function.name.size > maxNameLength ||
        (!function.name.data && function.name.size)) {
      throw NativeError(FLUORA_NATIVE_REGISTRATION, "неполный экспорт: " + this->path);
    }

    const auto name = NativeError::copyMessage(function.name);
    if (!validName(name) || names.containsKey(name)) {
      throw NativeError(FLUORA_NATIVE_REGISTRATION, "недопустимое или повторное имя: " + name);
    }
    names.insert(name, true);
  }
}

}
