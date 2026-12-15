#include "fluora/runtime/callFramePool.h"
#include "fluora/runtime/runtimeError.h"

#include <stdexcept>
#include <utility>

namespace fluora {

CallFrame::Binding* CallFrame::find(const std::string& name, std::size_t slot) {
  return const_cast<Binding*>(static_cast<const CallFrame&>(*this).find(name, slot));
}

const CallFrame::Binding* CallFrame::find(const std::string& name, std::size_t slot) const {
  const auto* index = findIndex(name, slot);
  if (!index) return nullptr;
  const auto& binding = *bindings[*index];
  return binding.kind == BindingKind::Inactive ? nullptr : &binding;
}

CallFrame::Binding& CallFrame::prepare(const std::string& name, std::size_t slot) {
  if (const auto* index = findIndex(name, slot)) return *bindings[*index];
  return *bindings[prepareIndex(name)];
}

const std::size_t* CallFrame::findIndex(const std::string& name, std::size_t slot) const {
  if (slot < activeSlotCount && slots[slot].name == name) return &slots[slot].bindingIndex;
  return indices.find(name);
}

void CallFrame::useSlots(const Array<std::string>* names) {
  activeSlotCount = 0;
  if (!names) return;
  for (std::size_t i = 0; i < names->size(); ++i) {
    const auto& name = (*names)[i];
    if (i < slots.size() && slots[i].name == name) continue;

    Slot slot{name, prepareIndex(name)};
    if (i == slots.size()) slots.push_back(std::move(slot));
    else slots[i] = std::move(slot);
  }
  activeSlotCount = names->size();
}

std::size_t CallFrame::prepareIndex(const std::string& name) {
  if (const auto* index = indices.find(name)) return *index;
  const auto index = bindings.size();
  bindings.push_back(UniquePtr<Binding>(new Binding));
  try {
    indices.insert(name, index);
  } catch (...) {
    bindings.pop_back();
    throw;
  }
  return index;
}

void CallFrame::release() noexcept {
  activeSlotCount = 0;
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
    throw EvaluationError("Ошибка выполнения: превышена глубина вызовов функций");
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
