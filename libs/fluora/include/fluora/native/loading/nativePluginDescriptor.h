#ifndef FLUORA_NATIVE_PLUGIN_DESCRIPTOR_H
#define FLUORA_NATIVE_PLUGIN_DESCRIPTOR_H
#include "fluora/native/abi/plugin.h"
#include <string>
#include "smart_pointers/UniquePtr.h"
namespace minilang {
class NativePluginDescriptor {
public:
  NativePluginDescriptor(const FluoraNativePlugin* descriptor, std::string path);
  const FluoraNativePlugin* plugin;
  std::string path;
  uint64_t capabilities;
  // Отсутствие точки входа или дефект описателя прерывает загрузку
  static UniquePtr<NativePluginDescriptor> load(FluoraNativeInit init, const std::string& path);
  static bool validName(const std::string& name);
};
}
#endif
