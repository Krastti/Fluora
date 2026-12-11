#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/native/execution/nativeHostServices.h"
#include "fluora/runtime/modules/executionContext.h"
#include <limits>
#include <utility>
namespace minilang {
namespace {
// Таблица существует только пока есть живые сеансы, без постоянного выделения при обычном запуске
UniquePtr<Dict<FluoraSessionId, NativeRunSession*>>& sessions() {
  static UniquePtr<Dict<FluoraSessionId, NativeRunSession*>> value;
  return value;
}
uint64_t nextSession = 0;
}
std::recursive_mutex& NativeRunSession::gatewayMutex() { static std::recursive_mutex value; return value; }
FluoraNativeLimits NativeRunSession::defaultLimits() { return {4096,255,4096,4096,16777216,1048576,64,64,65536,1048576,268435456}; }
NativeRunSession::NativeRunSession(ExecutionContext& context)
  : context(context), id([] { std::lock_guard lock(gatewayMutex()); if (nextSession == std::numeric_limits<uint64_t>::max()) throw NativeError(9, "исчерпаны токены запусков"); return ++nextSession; }()), thread(std::this_thread::get_id()), values(defaultLimits()) {
  std::lock_guard lock(gatewayMutex()); if (sessions()) {
    sessions()->insert(id, this);
  } else {
    UniquePtr<Dict<FluoraSessionId, NativeRunSession*>> active(new Dict<FluoraSessionId, NativeRunSession*>);
    active->insert(id, this);
    sessions() = std::move(active);
  }
}
NativeRunSession::~NativeRunSession() noexcept {
  try { finish(); } catch (...) {}
  std::lock_guard lock(gatewayMutex()); sessions()->remove(id);
  if (!sessions()->size()) sessions().reset();
}
NativeRunSession& NativeRunSession::lookup(FluoraSessionId id) {
  auto* found = sessions() ? sessions()->find(id) : nullptr;
  if (!found || (*found)->thread != std::this_thread::get_id()) throw NativeError(9, "завершённый запуск или неверный поток");
  return **found;
}
NativeCallContext* NativeRunSession::current() const { return frames.size() ? frames[frames.size() - 1].get() : nullptr; }
NativeCallContext& NativeRunSession::call(FluoraCallId id) {
  auto* active = current();
  if (!active || active->id != id || thread != std::this_thread::get_id()) throw NativeError(9, "вызов уже завершён или не активен");
  return *active;
}
NativeCallContext& NativeRunSession::push(const NativePluginDescriptor& module, NativePhase phase) {
  if (thread != std::this_thread::get_id() || frames.size() >= values.limits.callDepth) throw NativeError(9, "поток или глубина вызовов");
  frames.push_back(UniquePtr<NativeCallContext>(new NativeCallContext(*this, module, phase)));
  return *current();
}
void NativeRunSession::pop() noexcept {
  if (!frames.size()) return;
  values.endFrame(current()->id); frames.pop_back();
}
const FluoraNativeHost* NativeRunSession::host(const NativePluginDescriptor& module) const {
  for (const auto& entry : modules) if (entry->module == &module) return entry->host;
  throw NativeError(9, "модуль не инициализирован");
}
void NativeRunSession::start(const Array<const NativePluginDescriptor*>& descriptions) {
  for (const auto* module : descriptions) {
    UniquePtr<ModuleState> entry(new ModuleState{module, nullptr, NativeHostServices::table(module->capabilities)});
    modules.push_back(std::move(entry));
    auto& state = *modules[modules.size() - 1];
    auto& frame = push(*module, NativePhase::Start);
    FluoraNativeError error{};
    try { NativeError::check(module->plugin->start(state.host, id, frame.id, &state.state, &error), error); }
    catch (...) { pop(); throw; }
    pop();
  }
}
Array<std::string> NativeRunSession::finish() {
  if (finished) return {};
  finished = true;
  auto errors = resources.cleanup(*this);
  for (std::size_t i = modules.size(); i; --i) {
    auto& state = *modules[i - 1];
    auto& frame = push(*state.module, NativePhase::Finish);
    FluoraNativeError error{};
    try { NativeError::check(state.module->plugin->finish(state.state, state.host, id, frame.id, &error), error); }
    catch (const std::exception& e) { errors.push_back(e.what()); }
    catch (...) { errors.push_back("неизвестная ошибка finish"); }
    pop(); values.endModule(*state.module);
  }
  return errors;
}
Value NativeRunSession::invoke(const NativePluginDescriptor& module, const FluoraNativeFunction& function, const Array<Value>& arguments) {
  if (finished || arguments.size() != function.arity) throw NativeError(4, "неверная арность или завершённый запуск");
  void* state = nullptr;
  for (const auto& entry : modules) if (entry->module == &module) state = entry->state;
  auto& frame = push(module, NativePhase::Invoke);
  try {
    Array<FluoraValueId> ids;
    for (const auto& argument : arguments) ids.push_back(values.add(argument, frame));
    FluoraValueId result = 0;
    FluoraNativeError error{};
    NativeError::check(function.invoke(state, host(module), id, frame.id, ids.size() ? &ids[0] : nullptr, static_cast<uint32_t>(ids.size()), &result, &error), error);
    Value value;
    try { value = values.get(result, frame); }
    catch (const std::exception& e) { throw NativeError(5, e.what()); }
    pop(); return value;
  } catch (const std::exception& e) {
    const std::string message = module.path + ": " + NativeError::copyMessage(function.name) + ": " + e.what();
    const auto* error = dynamic_cast<const NativeError*>(&e);
    const auto category = error ? error->originalStatus : FLUORA_NATIVE_EXTERNAL;
    pop(); throw NativeError(category, message);
  } catch (...) { pop(); throw NativeError(6, "исключение модуля: " + module.path); }
}
}
