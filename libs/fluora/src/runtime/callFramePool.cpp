#include "runtime/callFramePool.h"
#include "runtime/runtimeError.h"

#include <stdexcept>

namespace fluora {

CallFrame& CallFramePool::acquire(std::size_t firstLoopScope) {
  constexpr std::size_t maxDepth = 128;
  if (activeCount == maxDepth) {
    throw EvaluationError("Ошибка выполнения: превышена глубина вызовов функций");
  }
  if (activeCount == frames.size()) frames.push_back(UniquePtr<CallFrame>(new CallFrame));
  auto& frame = *frames[activeCount];
  frame.firstLoopScope = firstLoopScope;
  ++activeCount;
  return frame;
}

bool CallFramePool::empty() const noexcept {
  return activeCount == 0;
}

CallFrame& CallFramePool::top() {
  return *frames[activeCount - 1];
}

const CallFrame& CallFramePool::top() const {
  return *frames[activeCount - 1];
}

void CallFramePool::release() noexcept {
  frames[--activeCount]->release();
}

void CallFramePool::reset() {
  if (!empty()) throw std::logic_error("Нельзя сбросить окружение во время вызова функции");
  frames = Array<UniquePtr<CallFrame>>{};
}

}
