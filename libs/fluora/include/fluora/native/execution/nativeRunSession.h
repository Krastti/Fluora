#ifndef FLUORA_NATIVE_RUN_SESSION_H
#define FLUORA_NATIVE_RUN_SESSION_H
#include "fluora/native/storage/nativeValueStore.h"
#include "fluora/native/storage/nativeResourceStore.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
#include <mutex>
#include <thread>
namespace minilang {
struct ExecutionContext;
class NativeRunSession {
  struct ModuleState {
    const NativePluginDescriptor* module;
    void* state = nullptr;
    const FluoraNativeHost* host = nullptr;
    bool finishCalled = false;
  };
  Array<UniquePtr<ModuleState>> modules;
  Array<UniquePtr<NativeCallContext>> frames;
  bool finished = false;
  bool finishing = false;
  bool cleanupComplete = false;
public:
  explicit NativeRunSession(ExecutionContext& context);
  ~NativeRunSession() noexcept;
  NativeRunSession(const NativeRunSession&) = delete;
  NativeRunSession& operator=(const NativeRunSession&) = delete;
  ExecutionContext& context;
  const FluoraSessionId id;
  const std::thread::id thread;
  NativeValueStore values;
  NativeResourceStore resources;
  static FluoraNativeLimits defaultLimits();
  // Шлюз держит блокировку до завершения операции, исключая разрушение живого сеанса
  static std::recursive_mutex& gatewayMutex();
  static NativeRunSession& lookup(FluoraSessionId session);
  NativeCallContext& call(FluoraCallId call);
  // Кадр и его временные значения живут до парного pop, токены не переиспользуются
  NativeCallContext& push(const NativePluginDescriptor& module, NativePhase phase);
  void pop() noexcept;
  NativeCallContext* current() const;
  // Сохраняем частичное состояние до вызова start, чтобы finish получил его и при отказе
  void start(const Array<const NativePluginDescriptor*>& descriptions);
  // Идемпотентно закрываем ресурсы, затем завершаем модули в обратном порядке
  Array<std::string> finish();
  Value invoke(const NativePluginDescriptor& module, const FluoraNativeFunction& function, const Array<Value>& arguments);
  const FluoraNativeHost* host(const NativePluginDescriptor& module) const;
};
}
#endif
