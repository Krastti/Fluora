#ifndef FLUORA_NATIVE_VALUE_STORE_H
#define FLUORA_NATIVE_VALUE_STORE_H
#include "fluora/native/execution/nativeCallContext.h"
#include "fluora/runtime/value.h"
namespace minilang {
class NativeValueStore {
  struct Record {
    Value value;
    const NativePluginDescriptor* module;
    FluoraCallId frame;
    uint64_t bytes;
    bool retained = false;
  };
  Dict<FluoraValueId, UniquePtr<Record>> records;
  FluoraValueId next = 0;
  uint64_t bytes = 0;
  uint64_t live = 0;
public:
  FluoraNativeLimits limits;
  explicit NativeValueStore(FluoraNativeLimits limits);
  // До копирования проверяем вид, глубину, число записей и общий бюджет
  FluoraValueId add(const Value& value, NativeCallContext& call, bool retained = false);
  // Заимствование действует до конца кадра либо release удержанной записи
  const Value& get(FluoraValueId id, NativeCallContext& call) const;
  FluoraValueId retain(FluoraValueId id, NativeCallContext& call);
  void release(FluoraValueId id, NativeCallContext& call);
  // Удаляем временные записи кадра, сохраняя удержанные копии модуля
  void endFrame(FluoraCallId id) noexcept;
  void endModule(const NativePluginDescriptor& module) noexcept;
  // Подсчитываем содержимое без расходов контейнеров, проверяя пределы до копирования
  uint64_t measure(const Value& value, uint32_t depth = 0) const;
};
}
#endif
