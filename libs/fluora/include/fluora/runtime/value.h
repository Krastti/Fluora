#ifndef DATASTRUCTURES_MINILANG_VALUE_H
#define DATASTRUCTURES_MINILANG_VALUE_H

#include "ds/array/Array.h"
#include "ds/dict/Dict.h"
#include "smart_pointers/UniquePtr.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>

namespace fluora {

struct StructInstance;

class StructValue {
public:
  explicit StructValue(UniquePtr<StructInstance> instance);

  StructValue(const StructValue& other);
  StructValue& operator=(const StructValue& other);
  StructValue(StructValue&& other) noexcept;
  StructValue& operator=(StructValue&& other) noexcept;

  ~StructValue();

  StructInstance& get();
  [[nodiscard]] const StructInstance& get() const;

private:
  UniquePtr<StructInstance> instance;
};

// Служебное состояние поля до первого присваивания
struct UninitializedField {};

using ScalarValue = std::variant<double, bool, std::string>;

struct ArrayValue;
// Array владеет отдельным буфером элементов и при копировании копирует каждый уровень
using ArrayElement = std::variant<double, bool, std::string, ArrayValue>;

struct ArrayValue {
  Array<ArrayElement> elements;
};

struct ResourceValue {
  std::uint64_t sessionId;
  std::uint64_t resourceId;
};
using Value = std::variant<double, bool, std::string, StructValue, UninitializedField, ArrayValue, ResourceValue>;

ScalarValue toScalar(const Value& value);
Value fromScalar(const ScalarValue& value);
ArrayElement scalarElement(const Value& value);
Value elementValue(const ArrayElement& element);
std::size_t arrayPosition(const Value& value);
void rejectArray(const Value& value);

struct StructInstance {
  std::string typeName;
  Dict<std::string, Value> fields;
};

}

#endif // DATASTRUCTURES_MINILANG_VALUE_H
