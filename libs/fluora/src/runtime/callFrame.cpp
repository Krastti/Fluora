#include "runtime/callFrame.h"

namespace fluora {

CallFrame::Binding* CallFrame::find(const std::string& name, std::size_t slot) {
  return const_cast<Binding*>(static_cast<const CallFrame&>(*this).find(name, slot));
}

const CallFrame::Binding* CallFrame::find(const std::string& name, std::size_t slot) const {
  const auto* binding = findBinding(name, slot);
  return binding && binding->kind != BindingKind::Inactive ? binding : nullptr;
}

CallFrame::Binding& CallFrame::prepare(const std::string& name, std::size_t slot) {
  if (const auto* binding = findBinding(name, slot)) return *const_cast<Binding*>(binding);
  bindings.insert(name, {});
  return bindings.at(name);
}

const CallFrame::Binding* CallFrame::findBinding(const std::string& name, std::size_t slot) const {
  if (slot < activeSlotCount && slots[slot].name == name) return slots[slot].binding;
  return bindings.find(name);
}

void CallFrame::useSlots(const Array<std::string>* names) {
  activeSlotCount = 0;
  if (!names) return;
  for (std::size_t i = 0; i < names->size(); ++i) {
    const auto& name = (*names)[i];
    if (i < slots.size() && slots[i].name == name) continue;

    auto* binding = &prepare(name);
    if (i == slots.size()) {
      slots.push_back(Slot{name, binding});
    } else {
      slots[i].name = name;
      slots[i].binding = binding;
    }
  }
  activeSlotCount = names->size();
}

void CallFrame::release() noexcept {
  activeSlotCount = 0;
  for (auto& [name, binding] : bindings) {
    binding.value = 0.0;
    binding.kind = BindingKind::Inactive;
    binding.constant = false;
  }
}

}
