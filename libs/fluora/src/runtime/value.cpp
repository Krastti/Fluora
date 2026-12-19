#include "environment/value.h"
#include "runtime/runtimeError.h"

#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace fluora {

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

ScalarValue toScalar(const Value& value) {
  if (const auto* number = std::get_if<double>(&value)) return *number;
  if (const auto* integer = std::get_if<int>(&value)) return *integer;
  if (const auto* boolean = std::get_if<bool>(&value)) return *boolean;
  if (const auto* text = std::get_if<std::string>(&value)) return *text;
  throw EvaluationError("Ошибка выполнения: ожидался скалярный элемент");
}

Value fromScalar(const ScalarValue& value) {
  return std::visit([](const auto& scalar) -> Value { return scalar; }, value);
}

ArrayElement scalarElement(const Value& value) {
  return std::visit([](auto&& scalar) -> ArrayElement { return std::move(scalar); }, toScalar(value));
}

Value elementValue(const ArrayElement& element) {
  return std::visit([](const auto& item) -> Value { return item; }, element);
}

void rejectArray(const Value& value) {
  if (std::holds_alternative<ArrayValue>(value)) {
    throw EvaluationError("Ошибка выполнения: операция над целым массивом запрещена");
  }
}

// Верхняя граница исключается до cast, включая округлённый вверх максимум size_t
std::size_t arrayPosition(const Value& value) {
  if (const auto* integer = std::get_if<int>(&value); integer && std::in_range<std::size_t>(*integer)) {
    return static_cast<std::size_t>(*integer);
  }
  const auto* number = std::get_if<double>(&value);
  if (!number || !std::isfinite(*number) || *number < 0 || std::trunc(*number) != *number ||
      *number >= std::ldexp(1.0, std::numeric_limits<std::size_t>::digits)) {
    throw EvaluationError("Ошибка выполнения: неверный размер или индекс массива");
  }
  return static_cast<std::size_t>(*number);
}

static_assert(std::is_nothrow_move_assignable_v<ArrayElement>);

}
