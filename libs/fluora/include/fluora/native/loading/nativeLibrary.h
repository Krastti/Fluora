#ifndef DATASTRUCTURES_NATIVE_LIBRARY_H
#define DATASTRUCTURES_NATIVE_LIBRARY_H

#include "fluora/native/functions/nativeFunctionRegistry.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
#include <filesystem>

namespace minilang {

// Загружает нативную библиотеку и держит её в памяти, пока нужны её описатель и обработчики
class NativeLibrary {
private:
  // Хранит выданный системой дескриптор для поиска точки входа и последующей выгрузки библиотеки
  void* handle = nullptr;

  // Владеет проверенным описанием библиотеки, по которому создаются объекты её функций
  UniquePtr<NativePluginDescriptor> descriptor;
public:
  // Загружает библиотеку по абсолютному пути, находит fluoraPluginInit и проверяет её описание
  explicit NativeLibrary(const std::filesystem::path& path);

  // Запрещает копировать владельца загруженной библиотеки, чтобы не выгрузить её дважды
  NativeLibrary(const NativeLibrary&) = delete;
  NativeLibrary& operator=(const NativeLibrary&) = delete;

  // Добавляет функции библиотеки в реестр одним пакетом.
  // Реестр должен быть уничтожен раньше библиотеки
  void registerFunctions(NativeFunctionRegistry& registry) const;

  // Освобождает загруженный модуль, после чего его обработчики и таблицы больше недоступны
  ~NativeLibrary();
};

}

#endif // DATASTRUCTURES_NATIVE_LIBRARY_H
