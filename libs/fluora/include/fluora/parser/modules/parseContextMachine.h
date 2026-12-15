#pragma once

#include "ds/stack/stack.h"
#include <stdexcept>

// Кадр стека контекста парсера.
// blocKind - хранит какой блок открыт.
// effectiveContext - какие управляющие инструкции сейчас разрешены.
struct ContextFrame {
  enum class BlockKind { Program, Function, Loop, Try, When };
  enum class EffectiveContext { Program, ProgramLoop, Function, FunctionLoop };

  BlockKind blockKind;
  EffectiveContext effectiveContext;
};

class ParseContextMachine {
private:
  // Стек кадров контекста парсера.
  Stack<ContextFrame> frames;

public:
  ParseContextMachine() {
    frames.push(ContextFrame{.blockKind = ContextFrame::BlockKind::Program, .effectiveContext = ContextFrame::EffectiveContext::Program});
  }

  ParseContextMachine(const ParseContextMachine&) = delete;
  ParseContextMachine& operator=(const ParseContextMachine&) = delete;
  ParseContextMachine(ParseContextMachine&&) = delete;
  ParseContextMachine& operator=(ParseContextMachine&&) = delete;

  // Методы canUse позволяют парсеру проверять допустимость ключевых слов в текущем контексте,
  // скрывая устройство стека блоков

  [[nodiscard]] bool canUseLoopControl() const {
    const auto context = frames.top().effectiveContext;
    return context == ContextFrame::EffectiveContext::ProgramLoop ||
           context == ContextFrame::EffectiveContext::FunctionLoop;
  }

  [[nodiscard]] bool inFunctionBody() const {
    return frames.top().blockKind == ContextFrame::BlockKind::Function;
  }

  [[nodiscard]] bool canUseFunctionControl() const {
    const auto context = frames.top().effectiveContext;
    return context == ContextFrame::EffectiveContext::Function ||
           context == ContextFrame::EffectiveContext::FunctionLoop;
  }

  // Разрешения вычисляются до push, поэтому ошибка входа сохраняет прежнюю вершину
  void enter(const ContextFrame::BlockKind blockKind) {
    auto effective = frames.top().effectiveContext;

    switch (blockKind) {

      case ContextFrame::BlockKind::Function:
        effective = ContextFrame::EffectiveContext::Function;
        break;

      case ContextFrame::BlockKind::Loop:
        if (canUseFunctionControl()) {
          effective = ContextFrame::EffectiveContext::FunctionLoop;
        } else {
          effective = ContextFrame::EffectiveContext::ProgramLoop;
        }
        break;

      case ContextFrame::BlockKind::Try:
      case ContextFrame::BlockKind::When:
        break;

      default:
        throw std::invalid_argument("Недопустимый вход в контекст парсера");
    }
    frames.push(ContextFrame{.blockKind = blockKind, .effectiveContext = effective});
  }

  void leave() {
    if (frames.top().blockKind == ContextFrame::BlockKind::Program) {
      throw std::logic_error("Нельзя снять корень контекста парсера");
    }
    frames.pop();
  }

  // Владелец должен жить дольше охранника; вложенные охранники снимаются в обратном порядке
  class Guard {
    private:

    ParseContextMachine& machine;

    public:
    Guard(ParseContextMachine& machine, const ContextFrame::BlockKind blockKind)
    : machine(machine) {
      machine.enter(blockKind);
    }

    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
    Guard(Guard&&) = delete;
    Guard& operator=(Guard&&) = delete;

    ~Guard() noexcept {
      machine.frames.pop();
    }
  };
};
