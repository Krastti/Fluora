#include "fluora/native/loading/nativePluginDescriptor.h"
#include "fluora/native/errors/nativeError.h"
#include "ds/dict/Dict.h"
#include <utility>
namespace minilang {
UniquePtr<NativePluginDescriptor> NativePluginDescriptor::load(FluoraNativeInit init, const std::string& path) {
  if (!init) throw NativeError(FLUORA_NATIVE_COMPATIBILITY, "Отсутствует fluoraPluginInit: " + path);
  return UniquePtr<NativePluginDescriptor>(new NativePluginDescriptor(init(), path));
}
bool NativePluginDescriptor::validName(const std::string& name) {
  if (name.empty() || name.size() > 255) return false;
  const auto letter = [](unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
  if (!letter(name[0])) return false;
  for (unsigned char c : name) if (!letter(c) && !(c >= '0' && c <= '9')) return false;
  for (const char* keyword : {"remember", "const", "print", "when", "otherwise", "end", "repeat", "while", "for", "in", "range", "function", "return", "global", "struct", "using", "native", "break", "continue"}) {
    if (name == keyword) return false;
  }
  return true;
}
NativePluginDescriptor::NativePluginDescriptor(const FluoraNativePlugin* descriptor, std::string path)
  : plugin(descriptor), path(std::move(path)), capabilities(0) {
  if (!plugin || plugin->size < sizeof(FluoraNativePlugin) || plugin->version != 2) throw NativeError(2, "размер или версия описателя: " + this->path);
  if (plugin->reserved || !(plugin->requiredCapabilities & FLUORA_NATIVE_SCALARS) ||
      (plugin->requiredCapabilities & ~uint64_t{63}) || !plugin->start || !plugin->finish ||
      plugin->functionCount > 4096 || (plugin->functionCount && !plugin->functions)) throw NativeError(2, "неполный описатель: " + this->path);
  capabilities = (plugin->requiredCapabilities | plugin->optionalCapabilities) & 63;
  Dict<std::string, bool> names;
  for (uint32_t i = 0; i < plugin->functionCount; ++i) {
    const auto& f = plugin->functions[i];
    if (f.size < sizeof(FluoraNativeFunction) || !f.invoke || f.arity > 4096 || f.name.size > 255 || (!f.name.data && f.name.size)) throw NativeError(3, "неполный экспорт: " + this->path);
    const auto name = NativeError::copyMessage(f.name);
    if (!validName(name) || names.containsKey(name)) throw NativeError(3, "недопустимое или повторное имя: " + name);
    names.insert(name, true);
  }
}
}
