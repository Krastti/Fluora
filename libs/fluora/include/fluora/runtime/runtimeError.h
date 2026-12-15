#ifndef DATASTRUCTURES_RUNTIME_ERROR_H
#define DATASTRUCTURES_RUNTIME_ERROR_H

#include "fluora/runtime/runtimeDiagnostic.h"

#include <stdexcept>

namespace fluora {

// Только ошибки языка доступны except. Сохраняем типы исключений прежнего C++ API
struct RuntimeError : RuntimeDiagnostic {
  virtual ~RuntimeError() = default;
  [[nodiscard]] virtual const char* what() const noexcept = 0;
};

struct EvaluationError : std::invalid_argument, RuntimeError {
  using std::invalid_argument::invalid_argument;
  const char* what() const noexcept override { return std::invalid_argument::what(); }
};

struct InputOutputError : std::runtime_error, RuntimeError {
  using std::runtime_error::runtime_error;
  const char* what() const noexcept override { return std::runtime_error::what(); }
};

}

#endif //DATASTRUCTURES_RUNTIME_ERROR_H
