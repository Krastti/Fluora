#ifndef DATASTRUCTURES_MINILANG_VALUE_H
#define DATASTRUCTURES_MINILANG_VALUE_H

#include "UniquePtr.h"
#include "RedBlackTree.h"

#include <string>
#include <variant>

namespace minilang {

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

  using Value = std::variant<double, bool, std::string, StructValue, UninitializedField>;

  struct StructInstance {
    std::string typeName;
    Map<std::string, Value> fields;
  };


}

#endif // DATASTRUCTURES_MINILANG_VALUE_H
