#ifndef DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H
#define DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H

#include "ds/dict/Dict.h"
#include "fluora/native/functions/nativeFunction.h"
#include "smart_pointers/UniquePtr.h"

#include <string>

namespace minilang {
class NativePluginDescriptor;

// Хранит нативные функции и позволяет интерпретатору находить их по имени
class NativeFunctionRegistry {
private:
  // Группа функций, которые добавляются в реестр вместе
  struct Package {
    // Владеет функциями пакета и связывает каждую с её именем
    Dict<std::string, UniquePtr<NativeFunction>> functions;

    // Указывает на описание библиотеки без владения им.
    // nullptr означает пакет без связанного модуля
    const NativePluginDescriptor* module = nullptr;

    // Владеет предыдущим пакетом, связывая все добавленные пакеты в цепочку
    UniquePtr<Package> previous;
  };

  // Владеет последним добавленным пакетом и через него всей цепочкой
  UniquePtr<Package> packages;

  // Удаляет пакеты по одному, чтобы длинная цепочка не вызывала рекурсивное уничтожение
  void clear() noexcept;

public:
  // Создаёт пустой реестр, в который затем можно добавлять функции
  NativeFunctionRegistry() = default;

  NativeFunctionRegistry(const NativeFunctionRegistry&) = delete;
  NativeFunctionRegistry& operator=(const NativeFunctionRegistry&) = delete;

  // Передаёт новому реестру владение пакетами без копирования функций
  NativeFunctionRegistry(NativeFunctionRegistry&&) noexcept = default;
  NativeFunctionRegistry& operator=(NativeFunctionRegistry&& other) noexcept;

  // Принимает владение одной функцией.
  void add(UniquePtr<NativeFunction> function);

  // Проверяет все функции и добавляет пакет целиком, чтобы при ошибке не менять содержимое реестра
  void addPackage(Array<UniquePtr<NativeFunction>> functions, const NativePluginDescriptor* module = nullptr);

  // Возвращает описания связанных библиотек в порядке добавления пакетов, не передавая владение ими
  [[nodiscard]] Array<const NativePluginDescriptor*> modules() const;

  // Находит функцию по имени без передачи владения.
  // Nullptr означает отсутствие, удаление пакета делает указатель недействительным
  [[nodiscard]] const NativeFunction* find(const std::string& name) const;

  // Освобождает все пакеты и принадлежащие им функции
  ~NativeFunctionRegistry();
};

}

#endif // DATASTRUCTURES_NATIVE_FUNCTION_REGISTRY_H
