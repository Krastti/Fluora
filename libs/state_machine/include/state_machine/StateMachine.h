#ifndef DATASTRUCTURES_STATEMACHINE_H
#define DATASTRUCTURES_STATEMACHINE_H

#include "ds/array/Array.h"
#include "ds/graph/Graph.h"

template<typename State, typename Event>
class StateMachine {
private:
  DirectedGraph<State, Array<Event>> transitions;
  State initialState;
  State currentState;

  [[nodiscard]] bool stepFrom(State& state, const Event& event) const;
  [[nodiscard]] static bool containsEvent(const Array<Event>& events, const Event& event);
public:
  // Хранит своё состояние и заимствует таблицу переходов автомата.
  class Cursor {
    friend class StateMachine;
    const StateMachine& machine;
    State currentState;

    explicit Cursor(const StateMachine& machine) : machine(machine), currentState(machine.initialState) {}
  public:
    [[nodiscard]] bool step(const Event& event) { return machine.stepFrom(currentState, event); }
    [[nodiscard]] State getCurrentState() const { return currentState; }
    void reset() { currentState = machine.initialState; }
  };

  [[nodiscard]] Cursor makeCursor() const & { return Cursor(*this); }
  Cursor makeCursor() const && = delete;

  // Регистрация начального состояния и установка его как текущего
  explicit StateMachine(const State& initialState);

  // Регистрация перехода из from в to по event. Другое назначение для того же события вызывает ошибку.
  void addTransition(const State& from, const State& to, const Event& event);

  // Выполнение перехода. Возвращает false, если перехода нет.
  [[nodiscard]] bool step(const Event& event);

  // Текущее состояние автомата
  [[nodiscard]] State getCurrentState() const;

  // Возврат в начальное состояние
  void reset();
};

#ifndef DATASTRUCTURES_STATEMACHINE_TPP
#include "StateMachine.tpp"
#endif

#endif //DATASTRUCTURES_STATEMACHINE_H
