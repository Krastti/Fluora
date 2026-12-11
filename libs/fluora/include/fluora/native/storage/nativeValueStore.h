#ifndef FLUORA_NATIVE_VALUE_STORE_H
#define FLUORA_NATIVE_VALUE_STORE_H
#include "fluora/native/execution/nativeCallContext.h"
#include "fluora/runtime/value.h"
namespace minilang {

// Хранит значения под числовыми ID и проверяет, какой библиотеке и вызову они доступны
class NativeValueStore {
  // Одно значение и сведения, необходимые для проверки доступа и освобождения записи
  struct Record {
    // Владеет сохранённым значением; для ресурса хранит только его идентификаторы
    Value value;

    // Указывает на библиотеку, которой доступна запись, без владения её описанием
    const NativePluginDescriptor* module;

    // Хранит номер вызова, после которого временную запись нужно удалить
    FluoraCallId frame;

    // Хранит учтённый размер содержимого, чтобы вычесть его при удалении записи
    uint64_t bytes;

    // Разрешает записи пережить свой вызов и оставаться доступной той же библиотеке
    bool retained = false;
  };

  // Владеет записями и позволяет находить их по ID значения
  Dict<FluoraValueId, UniquePtr<Record>> records;

  // Хранит последний выданный ID, чтобы не использовать номера удалённых записей повторно
  FluoraValueId next = 0;

  // Учитывает общий объём содержимого живых записей без служебных расходов контейнеров
  uint64_t bytes = 0;

  // Учитывает количество живых записей для проверки ограничения на число значений
  uint64_t live = 0;
public:
  // Задаёт допустимые размеры, глубину вложенности и общий объём хранимых значений
  FluoraNativeLimits limits;

  // Создаёт пустое хранилище с переданными ограничениями
  explicit NativeValueStore(FluoraNativeLimits limits);

  // Проверяет возможности и ограничения, сохраняет копию значения и возвращает новый ID
  FluoraValueId add(const Value& value, NativeCallContext& call, bool retained = false);

  // Проверяет доступ и возвращает ссылку без копирования, действительную до удаления записи
  const Value& get(FluoraValueId id, NativeCallContext& call) const;

  // Создаёт отдельную удержанную запись, которая переживёт текущий вызов, и возвращает её ID
  FluoraValueId retain(FluoraValueId id, NativeCallContext& call);

  // Удаляет удержанную запись; удаление значения ресурса не закрывает сам ресурс
  void release(FluoraValueId id, NativeCallContext& call);

  // Удаляет временные записи завершённого вызова, сохраняя удержанные
  void endFrame(FluoraCallId id) noexcept;

  // Удаляет все записи библиотеки, включая удержанные, при завершении её работы
  void endModule(const NativePluginDescriptor& module) noexcept;

  // Считает объём содержимого без расходов контейнеров и проверяет размеры и глубину до копирования
  [[nodiscard]] uint64_t measure(const Value& value, uint32_t depth = 0) const;
};
}
#endif
