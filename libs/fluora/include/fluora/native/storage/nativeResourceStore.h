#ifndef FLUORA_NATIVE_RESOURCE_STORE_H
#define FLUORA_NATIVE_RESOURCE_STORE_H
#include "fluora/native/execution/nativeCallContext.h"
#include "fluora/runtime/value.h"
namespace minilang {
class NativeResourceStore {
  struct Record {
    const NativePluginDescriptor* module;
    std::string type;
    void* state;
    FluoraNativeDestroy destroy;
    FluoraResourceId previous = 0;
    FluoraResourceId next = 0;
  };
  Dict<FluoraResourceId, UniquePtr<Record>> records;
  FluoraResourceId nextResource = 0;
  FluoraResourceId last = 0;
  Record& lookup(ResourceValue value, NativeCallContext& call);
public:
  uint64_t nextId() const { return nextResource + 1; }
  // Владение state переходит таблице только после успешной вставки записи
  ResourceValue create(std::string type, void* state, FluoraNativeDestroy destroy, NativeCallContext& call);
  void* get(ResourceValue value, const std::string& type, NativeCallContext& call);
  // Удаляем запись до destroy, поэтому ошибочный обработчик не вызывается повторно
  void close(ResourceValue value, NativeCallContext& call);
  // Закрываем живые ресурсы в обратном порядке и собираем ошибки всех обработчиков
  Array<std::string> cleanup(NativeRunSession& session);
};
}
#endif
