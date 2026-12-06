#include "runtime/environment.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace minilang {

void Environment::reset() {
  variables = Variables{};
  constants = Dict<std::string, bool>{};
}

const Environment::Value& Environment::lookup(const std::string& name) const {
  if (const auto* local = findLocalScope(name)) return local->at(name);
  if (!callFrames.empty()) {
    const auto& locals = callFrames.top().locals;
    if (locals.containsKey(name)) return locals.at(name);
  }
  if (!variables.containsKey(name)) {
    throw std::invalid_argument("Ошибка выполнения: неизвестная переменная: " + name);
  }
  return variables.at(name);
}

Environment::Value& Environment::lookupMutable(const std::string& name) const {
  requireMutable(name);
  return const_cast<Value&>(lookup(name));
}

void Environment::assign(const std::string& name, Value value) {
  requireMutable(name);
  if (auto* local = findLocalScope(name)) {
    local->at(name) = std::move(value);
    return;
  }
  const bool global = !callFrames.empty() && callFrames.top().globals.containsKey(name);
  auto& target = callFrames.empty() || global ? variables : callFrames.top().locals;
  if (target.containsKey(name)) target.replace(name, std::move(value));
  else target.insert(name, std::move(value));
}

// Проверяем именно видимое имя, учитывая затенение параметром или счётчиком
void Environment::requireMutable(const std::string& name) const {
  if (findLocalScope(name)) return;
  if (!callFrames.empty() && callFrames.top().locals.containsKey(name)) {
    if (!callFrames.top().constants.containsKey(name)) return;
  } else if (!constants.containsKey(name)) {
    return;
  }
  throw std::invalid_argument("Ошибка выполнения: нельзя изменить константу: " + name);
}

void Environment::bindGlobal(const std::string& name) {
  if (callFrames.empty()) throw std::invalid_argument("Ошибка выполнения: global вне функции");
  auto& frame = callFrames.top();
  if (frame.locals.containsKey(name) || findLocalScope(name)) {
    throw std::invalid_argument("Ошибка выполнения: global конфликтует с локальным именем: " + name);
  }
  if (!variables.containsKey(name)) {
    throw std::invalid_argument("Ошибка выполнения: неизвестная глобальная переменная: " + name);
  }
  if (!frame.globals.containsKey(name)) frame.globals.insert(name, true);
}

void Environment::declareConstant(const std::string& name, Value value) {
  if (!callFrames.empty() && callFrames.top().globals.containsKey(name)) {
    throw std::invalid_argument("Ошибка выполнения: имя уже связано через global: " + name);
  }
  auto& target = callFrames.empty() ? variables : callFrames.top().locals;
  auto& marks = callFrames.empty() ? constants : callFrames.top().constants;
  if (findLocalScope(name) || target.containsKey(name)) {
    throw std::invalid_argument("Ошибка выполнения: имя уже объявлено: " + name);
  }
  target.insert(name, std::move(value));
  marks.insert(name, true);
}

Environment::Variables* Environment::findLocalScope(const std::string& name) const {
  const std::size_t first = callFrames.empty() ? 0 : callFrames.top().firstLoopScope;
  for (std::size_t i = localScopes.size(); i > first; --i) {
    auto* scope = localScopes[i - 1];
    if (scope->containsKey(name)) return scope;
  }
  return nullptr;
}

}
