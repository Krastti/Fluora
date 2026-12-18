#ifndef DATASTRUCTURES_STATEMACHINE_TPP
#define DATASTRUCTURES_STATEMACHINE_TPP

#include "state_machine/StateMachine.h"

#include <cstddef>
#include <stdexcept>

template<typename State, typename Event>
bool StateMachine<State, Event>::containsEvent(const Array<Event>& events, const Event& event) {
  for (std::size_t i = 0; i < events.size(); ++i) {
    if (events[i] == event) return true;
  }
  return false;
}

template<typename State, typename Event>
StateMachine<State, Event>::StateMachine(const State& initialState)
      : transitions{}, initialState(initialState), currentState(initialState) {
  transitions.addVertex(initialState);
}

template<typename State, typename Event>
StateMachine<State, Event>::Cursor::Cursor(const StateMachine& machine)
    : machine(machine), currentState(machine.initialState) {}

template<typename State, typename Event>
bool StateMachine<State, Event>::Cursor::step(const Event& event) {
  return machine.stepFrom(currentState, event);
}

template<typename State, typename Event>
State StateMachine<State, Event>::Cursor::getCurrentState() const {
  return currentState;
}

template<typename State, typename Event>
void StateMachine<State, Event>::Cursor::reset() {
  currentState = machine.initialState;
}

template<typename State, typename Event>
auto StateMachine<State, Event>::makeCursor() const & -> Cursor {
  return Cursor(*this);
}

template<typename State, typename Event>
void StateMachine<State, Event>::addTransition(const State& from, const State& to, const Event& event) {
  Array<Event> events;

  if (transitions.containsVertex(from)) {
    const auto& edges = transitions.neighbors(from);

    for (std::size_t i = 0; i < edges.size(); ++i) {
      const auto& edge = edges[i];
      const bool sameDestination = edge.vertex == to;

      if (containsEvent(edge.weight, event)) {
        if (sameDestination) return;
        throw std::invalid_argument("Для этого состояния и события уже задан другой переход");
      }

      if (sameDestination) {
        events = edge.weight;
      }
    }
  }

  events.push_back(event);
  transitions.addEdge(from, to, events);
}

template<typename State, typename Event>
bool StateMachine<State, Event>::step(const Event& event) {
  return stepFrom(currentState, event);
}

template<typename State, typename Event>
bool StateMachine<State, Event>::stepFrom(State& state, const Event& event) const {
  const auto& edges = transitions.neighbors(state);

  for (std::size_t i = 0; i < edges.size(); ++i) {
    const auto& edge = edges[i];

    if (containsEvent(edge.weight, event)) {
      state = edge.vertex;
      return true;
    }
  }
  return false;
}

template<typename State, typename Event>
State StateMachine<State, Event>::getCurrentState() const {
  return currentState;
}

template<typename State, typename Event>
void StateMachine<State, Event>::reset() {
  currentState = initialState;
}

#endif // DATASTRUCTURES_STATEMACHINE_TPP
