#include "fluora/runtime/environment.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace fluora {

void Environment::reset() {
  callFrames.reset();
  variables = Variables{};
  constants = Dict<std::string, bool>{};
}

const Environment::Value& Environment::lookup(const std::string& name, std::size_t slot) const {
  if (const auto* local = findLocalValue(name)) return *local;
  if (!callFrames.empty()) {
    const auto* binding = callFrames.top().find(name, slot);
    if (binding && binding->kind == CallFrame::BindingKind::Local) return binding->value;
  }
  if (const auto* value = variables.find(name)) return *value;
  throw std::invalid_argument("Ошибка выполнения: неизвестная переменная: " + name);
}

Environment::Value& Environment::lookupMutable(const std::string& name, std::size_t slot) const {
  requireMutable(name, slot);
  return const_cast<Value&>(lookup(name, slot));
}

void Environment::assign(const std::string& name, Value value, std::size_t slot) {
  requireMutable(name, slot);
  if (auto* local = findLocalValue(name)) {
    *local = std::move(value);
    return;
  }
  if (!callFrames.empty()) {
    auto& frame = callFrames.top();
    const auto* previous = frame.find(name, slot);
    if (!previous || previous->kind != CallFrame::BindingKind::Global) {
      auto& binding = frame.prepare(name, slot);
      binding.value = std::move(value);
      binding.kind = CallFrame::BindingKind::Local;
      return;
    }
  }
  if (auto* previous = variables.find(name)) *previous = std::move(value);
  else variables.insert(name, std::move(value));
}

void Environment::assignExisting(const std::string& name, Value value, std::size_t slot) {
  if (!callFrames.empty() && !findLocalValue(name) && !callFrames.top().find(name, slot)) {
    throw std::invalid_argument("Ошибка выполнения: неизвестная локальная переменная: " + name);
  }
  lookupMutable(name, slot) = std::move(value);
}

// Проверяем именно видимое имя, учитывая затенение параметром или счётчиком
void Environment::requireMutable(const std::string& name, std::size_t slot) const {
  if (findLocalValue(name)) return;
  if (!callFrames.empty()) {
    const auto* binding = callFrames.top().find(name, slot);
    if (binding && binding->kind == CallFrame::BindingKind::Local) {
      if (!binding->constant) return;
    } else if (!constants.containsKey(name)) {
      return;
    }
  } else if (!constants.containsKey(name)) {
    return;
  }
  throw std::invalid_argument("Ошибка выполнения: нельзя изменить константу: " + name);
}

void Environment::bindGlobal(const std::string& name) {
  if (callFrames.empty()) throw std::invalid_argument("Ошибка выполнения: global вне функции");
  auto& frame = callFrames.top();
  const auto* binding = frame.find(name);
  if ((binding && binding->kind == CallFrame::BindingKind::Local) || findLocalValue(name)) {
    throw std::invalid_argument("Ошибка выполнения: global конфликтует с локальным именем: " + name);
  }
  if (!variables.containsKey(name)) {
    throw std::invalid_argument("Ошибка выполнения: неизвестная глобальная переменная: " + name);
  }
  frame.prepare(name).kind = CallFrame::BindingKind::Global;
}

void Environment::declareConstant(const std::string& name, Value value, std::size_t slot) {
  declare(name, std::move(value), slot, true);
}

void Environment::declareVariable(const std::string& name, Value value, std::size_t slot) {
  declare(name, std::move(value), slot, false);
}

void Environment::declare(const std::string& name, Value value, std::size_t slot, bool constant) {
  if (!callFrames.empty()) {
    auto& frame = callFrames.top();
    const auto* previous = frame.find(name, slot);
    if (previous && previous->kind == CallFrame::BindingKind::Global) {
      throw std::invalid_argument("Ошибка выполнения: имя уже связано через global: " + name);
    }
    if (findLocalValue(name) || previous) {
      throw std::invalid_argument("Ошибка выполнения: имя уже объявлено: " + name);
    }
    auto& binding = frame.prepare(name, slot);
    binding.value = std::move(value);
    binding.constant = constant;
    binding.kind = CallFrame::BindingKind::Local;
    return;
  }
  if (findLocalValue(name) || variables.containsKey(name)) {
    throw std::invalid_argument("Ошибка выполнения: имя уже объявлено: " + name);
  }
  variables.insert(name, std::move(value));
  if (constant) constants.insert(name, true);
}

Environment::Value* Environment::findLocalValue(const std::string& name) const {
  const std::size_t first = callFrames.empty() ? 0 : callFrames.top().firstLoopScope;
  for (std::size_t i = localScopes.size(); i > first; --i) {
    auto* scope = localScopes[i - 1];
    if (auto* value = scope->find(name)) return value;
  }
  return nullptr;
}

}
