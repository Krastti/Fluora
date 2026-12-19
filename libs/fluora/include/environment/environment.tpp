#pragma once

#include "runtime/runtimeError.h"
#include <stdexcept>
#include <utility>

namespace fluora {

// Run выводится из вызываемого объекта, например лямбды, которая выполняет цикл.
template<typename Run>
void Environment::withLoopVariable(const std::string& name, Run&& run) {
  if (!callFrames.empty()) {
    const auto* binding = callFrames.top().find(name);
    if (binding && binding->kind == CallFrame::BindingKind::Global) {
      throw EvaluationError("Ошибка выполнения: счётчик конфликтует с global: " + name);
    }
  }
  Variables local;
  local.insert(name, Value{0.0});

  // Счётчик цикла
  auto& counter = local.at(name);
  localScopes.push_back(&local);

  try {
    std::forward<Run>(run)(counter);
  } catch (...) {
    localScopes.pop_back();
    throw;
  }
  localScopes.pop_back();
}

template<typename Run>
Environment::Value Environment::withFunctionScope(
    const Array<std::string>& parameters, const Array<Value>& arguments, Run&& run) {
  return withFunctionScope(parameters, arguments, nullptr, std::forward<Run>(run));
}

template<typename Run>
auto Environment::withFunctionScope(
    const Array<std::string>& parameters, const Array<Value>& arguments,
    const Array<std::string>* slotNames, Run&& run) {
  if (parameters.size() != arguments.size()) {
    throw std::invalid_argument("Ошибка выполнения: число аргументов не совпадает с числом параметров");
  }
  return callFrames.withFrame(localScopes.size(), [&](CallFrame& frame) {
    frame.useSlots(slotNames);
    for (std::size_t i = 0; i < parameters.size(); ++i) {
      auto& binding = frame.prepare(parameters[i], i);
      if (binding.kind != CallFrame::BindingKind::Inactive) continue;
      binding.value = arguments[i];
      binding.kind = CallFrame::BindingKind::Local;
    }

    return std::forward<Run>(run)();
  });
}

}
