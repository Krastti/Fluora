#ifndef FLUORA_NATIVE_PLUGIN_DESCRIPTOR_H
#define FLUORA_NATIVE_PLUGIN_DESCRIPTOR_H
#include "fluora/native/abi/plugin.h"
#include <string>
#include "smart_pointers/UniquePtr.h"
namespace minilang {
// Проверяет описание библиотеки и хранит сведения,
// необходимые для регистрации и вызова её функций
class NativePluginDescriptor {
public:
  // Проверяет версию ABI, обязательные обработчики и описания функций, отклоняя некорректную библиотеку
  NativePluginDescriptor(const FluoraNativePlugin* descriptor, std::string path);

  // Ссылается на таблицу библиотеки без владения ею; таблица доступна только пока библиотека загружена
  const FluoraNativePlugin* plugin;

  // Хранит путь библиотеки, чтобы указывать источник ошибки
  std::string path;

  // Хранит согласованные флаги возможностей, по которым хост разрешает операции библиотеки
  uint64_t capabilities;

  // Вызывает fluoraPluginInit и создаёт проверенное описание.
  // Отсутствие точки входа или дефект прерывает загрузку
  static UniquePtr<NativePluginDescriptor> load(FluoraNativeInit init, const std::string& path);

  // Проверяет длину и символы имени, а также запрещает ключевые слова языка
  static bool validName(const std::string& name);
};
}
#endif
