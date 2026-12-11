#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/native/execution/nativeHostServices.h"
#include "fluora/runtime/modules/executionContext.h"
#include <exception>
#include <limits>
#include <string>
#include <utility>

namespace minilang {
namespace {
// Таблица существует только пока есть живые сеансы, без постоянного выделения при обычном запуске
UniquePtr<Dict<FluoraSessionId, NativeRunSession*>>& sessions() {
  static UniquePtr<Dict<FluoraSessionId, NativeRunSession*>> value;
  return value;
}

// Снимает кадр и временные значения даже при ошибке построения диагностики
class NativeFrameScope {
  NativeRunSession& session;
public:
  NativeFrameScope(NativeRunSession& session, const NativePluginDescriptor& module, NativePhase phase)
    : session(session), frame(session.push(module, phase)) {}
  NativeFrameScope(const NativeFrameScope&) = delete;
  NativeFrameScope& operator=(const NativeFrameScope&) = delete;
  ~NativeFrameScope() { session.pop(); }

  NativeCallContext& frame;
};

uint64_t nextSession = 0;
}

std::recursive_mutex& NativeRunSession::gatewayMutex() {
  static std::recursive_mutex value;
  return value;
}

FluoraNativeLimits NativeRunSession::defaultLimits() {
  return {
    .exports = 4096,
    .nameBytes = 255,
    .arguments = 4096,
    .fields = 4096,
    .stringBytes = 16777216,
    .arrayElements = 1048576,
    .valueDepth = 64,
    .callDepth = 64,
    .resources = 65536,
    .values = 1048576,
    .contentBytes = 268435456
  };
}

NativeRunSession::NativeRunSession(ExecutionContext& context)
  : context(context), id([] {
      std::lock_guard lock(gatewayMutex());
      if (nextSession == std::numeric_limits<uint64_t>::max()) {
        throw NativeError(FLUORA_NATIVE_CONTEXT, "исчерпаны токены запусков");
      }
      return ++nextSession;
    }()), thread(std::this_thread::get_id()), values(defaultLimits()) {
  std::lock_guard lock(gatewayMutex());
  if (sessions()) {
    sessions()->insert(id, this);
  } else {
    UniquePtr<Dict<FluoraSessionId, NativeRunSession*>> active(new Dict<FluoraSessionId, NativeRunSession*>);
    active->insert(id, this);
    sessions() = std::move(active);
  }
}

NativeRunSession::~NativeRunSession() noexcept {
  try {
    finish();
  } catch (...) {
    // Деструктор не передаёт ошибки завершения наружу
  }
  std::lock_guard lock(gatewayMutex());
  sessions()->remove(id);
  if (!sessions()->size()) {
    sessions().reset();
  }
}

NativeRunSession& NativeRunSession::lookup(const FluoraSessionId session) {
  const auto* found = sessions() ? sessions()->find(session) : nullptr;
  if (!found || (*found)->thread != std::this_thread::get_id()) {
    throw NativeError(FLUORA_NATIVE_CONTEXT, "завершённый запуск или неверный поток");
  }
  return **found;
}

NativeCallContext* NativeRunSession::current() const {
  return frames.size() ? frames[frames.size() - 1].get() : nullptr;
}

NativeCallContext& NativeRunSession::call(const FluoraCallId call) const {
  auto* active = current();
  if (!active || active->id != call || thread != std::this_thread::get_id()) {
    throw NativeError(FLUORA_NATIVE_CONTEXT, "вызов уже завершён или не активен");
  }
  return *active;
}

NativeCallContext& NativeRunSession::push(const NativePluginDescriptor& module, NativePhase phase) {
  if (thread != std::this_thread::get_id() || frames.size() >= values.limits.callDepth) {
    throw NativeError(FLUORA_NATIVE_CONTEXT, "поток или глубина вызовов");
  }
  frames.push_back(UniquePtr<NativeCallContext>(new NativeCallContext(*this, module, phase)));
  return *current();
}

void NativeRunSession::pop() noexcept {
  if (!frames.size()) {
    return;
  }
  values.endFrame(current()->id);
  frames.pop_back();
}

const FluoraNativeHost* NativeRunSession::host(const NativePluginDescriptor& module) const {
  for (const auto& entry : modules) {
    if (entry->module == &module) {
      return entry->host;
    }
  }
  throw NativeError(FLUORA_NATIVE_CONTEXT, "модуль не инициализирован");
}

void NativeRunSession::start(const Array<const NativePluginDescriptor*>& descriptions) {
  for (const auto* module : descriptions) {
    UniquePtr entry(new ModuleState{
      .module = module,
      .state = nullptr,
      .host = NativeHostServices::table(module->capabilities)
    });

    modules.push_back(std::move(entry));
    auto& state = *modules[modules.size() - 1];
    const auto& frame = push(*module, NativePhase::Start);

    FluoraNativeError error{};

    try {
      const auto status = module->plugin->start(state.host, id, frame.id, &state.state, &error);
      NativeError::check(status, error);
    } catch (...) {
      pop();
      throw;
    }
    pop();
  }
}

Array<std::string> NativeRunSession::finish() {
  if (cleanupComplete || finishing) {
    return {};
  }
  finished = true;
  finishing = true;
  try {
    auto errors = resources.cleanup(*this);
    for (std::size_t i = modules.size(); i; --i) {
      auto& state = *modules[i - 1];
      if (!state.finishCalled) {
        NativeFrameScope scope(*this, *state.module, NativePhase::Finish);
        FluoraNativeError error{};
        // Повторная очистка не вызывает обработчик, уже получивший управление
        state.finishCalled = true;
        try {
          const auto status = state.module->plugin->finish(state.state, state.host, id, scope.frame.id, &error);
          NativeError::check(status, error);
          // ReSharper disable once CppDeclarationHidesLocal
        } catch (const std::exception& error) {
          errors.push_back(error.what());
        } catch (...) {
          errors.push_back("неизвестная ошибка finish");
        }
      }
      values.endModule(*state.module);
    }
    cleanupComplete = true;
    finishing = false;
    return errors;
  } catch (...) {
    finishing = false;
    throw;
  }
}

Value NativeRunSession::invoke(const NativePluginDescriptor& module, const FluoraNativeFunction& function, const Array<Value>& arguments) {
  if (finished || arguments.size() != function.arity) {
    throw NativeError(FLUORA_NATIVE_ARGUMENT, "неверная арность или завершённый запуск");
  }
  void* state = nullptr;
  for (const auto& entry : modules) {
    if (entry->module == &module) {
      state = entry->state;
    }
  }
  NativeFrameScope scope(*this, module, NativePhase::Invoke);
  auto& frame = scope.frame;
  try {
    Array<FluoraValueId> argumentIds;
    for (const auto& argument : arguments) {
      argumentIds.push_back(values.add(argument, frame));
    }
    FluoraValueId result = 0;
    FluoraNativeError error{};
    const auto* argumentData = argumentIds.size() ? &argumentIds[0] : nullptr;
    const auto status = function.invoke(
      state, host(module), id, frame.id, argumentData,
      static_cast<uint32_t>(argumentIds.size()), &result, &error);
    NativeError::check(status, error);
    Value value;
    try {
      value = values.get(result, frame);
    } catch (const std::exception& error) {
      throw NativeError(FLUORA_NATIVE_RESULT, error.what());
    }
    return value;
  } catch (const std::exception& e) {
    const std::string message = module.path + ": " + NativeError::copyMessage(function.name) + ": " + e.what();
    const auto* error = dynamic_cast<const NativeError*>(&e);
    const auto category = error ? error->originalStatus : FLUORA_NATIVE_EXTERNAL;
    throw NativeError(category, message);
  } catch (...) {
    throw NativeError(FLUORA_NATIVE_EXTERNAL, "исключение модуля: " + module.path);
  }
}
}
