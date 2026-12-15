#ifndef DATASTRUCTURES_EXECUTION_CONTROL_H
#define DATASTRUCTURES_EXECUTION_CONTROL_H

#include "ds/optional/Optional.h"
#include "fluora/runtime/value.h"

#include <stdexcept>
#include <utility>
#include <variant>

namespace fluora {

class ExecutionControl {
public:
  enum class Kind { Normal, Break, Continue, Return };

  [[nodiscard]] Kind kind() const {
    switch (signal.index()) {
      case 0: return Kind::Normal;
      case 1: return Kind::Break;
      case 2: return Kind::Continue;
      case 3: return Kind::Return;
      default: throw std::logic_error("Ошибка управления: сигнал не содержит значения");
    }
  }

  void signalBreak() {
    requireNormal();
    signal.emplace<Break>();
  }

  void signalContinue() {
    requireNormal();
    signal.emplace<Continue>();
  }

  void signalReturn() {
    requireNormal();
    signal.emplace<Return>();
  }

  void signalReturn(Value value) {
    requireNormal();
    signal.emplace<Return>(std::move(value));
  }

  // Возвращает исходный сигнал, поглощая только управление ближайшим циклом
  Kind consumeLoopSignal() {
    const Kind previous = kind();
    if (previous == Kind::Break || previous == Kind::Continue) signal.emplace<Normal>();
    return previous;
  }

  // Значение извлекается на границе функции; ошибка перемещения прерывает выполнение кадра
  Optional<Value> takeReturn() {
    if (kind() != Kind::Return) throw std::logic_error("Ошибка управления: отсутствует return");
    auto result = std::move(std::get<Return>(signal).value);
    signal.emplace<Normal>();
    return result;
  }

private:
  struct Normal {};
  struct Break {};
  struct Continue {};
  struct Return {
    Optional<Value> value;
    Return() = default;
    explicit Return(Value value) : value(std::move(value)) {}
  };

  std::variant<Normal, Break, Continue, Return> signal{Normal{}};

  // Новый сигнал допустим только после поглощения предыдущего
  void requireNormal() const {
    if (kind() != Kind::Normal) throw std::logic_error("Ошибка управления: сигнал уже установлен");
  }
};

}

#endif //DATASTRUCTURES_EXECUTION_CONTROL_H
