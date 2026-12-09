#include "fluora/runtime/callFramePool.h"

#include <stdexcept>

namespace minilang {

CallFrame::Binding* CallFrame::find(const std::string& name) {
  return const_cast<Binding*>(static_cast<const CallFrame&>(*this).find(name));
}

const CallFrame::Binding* CallFrame::find(const std::string& name) const {
  const auto* index = indices.find(name);
  if (!index) return nullptr;
  const auto& binding = *bindings[*index];
  return binding.kind == BindingKind::Inactive ? nullptr : &binding;
}

CallFrame::Binding& CallFrame::prepare(const std::string& name) {
  if (const auto* index = indices.find(name)) return *bindings[*index];
  const auto index = bindings.size();
  bindings.push_back(UniquePtr<Binding>(new Binding));
  try {
    indices.insert(name, index);
  } catch (...) {
    bindings.pop_back();
    throw;
  }
  return *bindings[index];
}

void CallFrame::release() noexcept {
  for (auto& binding : bindings) {
    binding->value = 0.0;
    binding->kind = BindingKind::Inactive;
    binding->constant = false;
  }
}

CallFramePool::Lease::Lease(CallFramePool& pool, CallFrame& frame) noexcept
  : pool(pool), borrowedFrame(frame) {}

CallFramePool::Lease::~Lease() {
  pool.release();
}

CallFrame& CallFramePool::Lease::frame() noexcept {
  return borrowedFrame;
}

CallFramePool::Lease CallFramePool::acquire(std::size_t firstLoopScope) {
  constexpr std::size_t maxDepth = 128;
  if (activeCount == maxDepth) {
    throw std::invalid_argument("Ошибка выполнения: превышена глубина вызовов функций");
  }
  if (activeCount == frames.size()) frames.push_back(UniquePtr<CallFrame>(new CallFrame));
  auto& frame = *frames[activeCount];
  frame.firstLoopScope = firstLoopScope;
  ++activeCount;
  return Lease(*this, frame);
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
