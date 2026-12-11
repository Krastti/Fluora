#ifndef FLUORA_NATIVE_RUN_SESSION_H
#define FLUORA_NATIVE_RUN_SESSION_H
#include "fluora/native/storage/nativeValueStore.h"
#include "fluora/native/storage/nativeResourceStore.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
#include <mutex>
#include <thread>
namespace minilang {
struct ExecutionContext;

// Данный класс управляет работой нативных библиотек в рамках одного выполнения программы.
class NativeRunSession {

  // Состояние одной библиотеки.
  struct ModuleState {
    const NativePluginDescriptor* module{};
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
  // Конструктор создания сессии. Получает ссылку на контекст исполнителя.
  explicit NativeRunSession(ExecutionContext& context);

  NativeRunSession(const NativeRunSession&) = delete;
  NativeRunSession& operator=(const NativeRunSession&) = delete;

  ExecutionContext& context;
  const FluoraSessionId id;
  const std::thread::id thread;
  NativeValueStore values;
  NativeResourceStore resources;

  // Возвращает набор стандартных ограничений.
  static FluoraNativeLimits defaultLimits();

  // Шлюз держит блокировку до завершения операции, исключая разрушение живого сеанса
  static std::recursive_mutex& gatewayMutex();

  // Находит сессию по её номеру.
  static NativeRunSession& lookup(FluoraSessionId session);

  // Проверяет номер текущего вызова и возвращает текущий контекст, если номер совпадает с переданным.
  [[nodiscard]] NativeCallContext& call(FluoraCallId call) const;

  // Начинает новый вызов.
  // Создаёт контекст для указанной библиотеки и этапа.
  NativeCallContext& push(const NativePluginDescriptor& module, NativePhase phase);

  // Завершает текущий вызов.
  // Освобождает временные значения текущего кадра и удаляет сам контекст из frames.
  void pop() noexcept;

  // Посмотреть текущий вызов.
  [[nodiscard]] NativeCallContext* current() const;

  // Запустить библиотеки из массива описаний библиотек.
  void start(const Array<const NativePluginDescriptor*>& descriptions);

  // Завершить работу и очистить ресурсы.
  Array<std::string> finish();

  // Выполнить функцию библиотеки
  Value invoke(const NativePluginDescriptor& module, const FluoraNativeFunction& function, const Array<Value>& arguments);

  [[nodiscard]] const FluoraNativeHost* host(const NativePluginDescriptor& module) const;

  ~NativeRunSession() noexcept;
};
}
#endif
