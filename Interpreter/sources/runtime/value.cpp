#include "runtime/value.h"

#include <stdexcept>
#include <utility>

namespace minilang {

StructValue::StructValue(UniquePtr<StructInstance> instance) : instance(std::move(instance)) {
  if (!this->instance) throw std::invalid_argument("Ожидался экземпляр структуры");
}

StructValue::StructValue(const StructValue& other)
    : instance(other.instance ? UniquePtr<StructInstance>(new StructInstance(*other.instance))
                              : UniquePtr<StructInstance>{}) {}

StructValue& StructValue::operator=(const StructValue& other) {
  if (this != &other) {
    StructValue copy(other);
    instance.swap(copy.instance);
  }
  return *this;
}

StructValue::StructValue(StructValue&& other) noexcept = default;
StructValue& StructValue::operator=(StructValue&& other) noexcept = default;
StructValue::~StructValue() = default;

StructInstance& StructValue::get() {
  if (!instance) throw std::logic_error("Экземпляр структуры был перемещён");
  return *instance;
}

const StructInstance& StructValue::get() const {
  if (!instance) throw std::logic_error("Экземпляр структуры был перемещён");
  return *instance;
}

}
