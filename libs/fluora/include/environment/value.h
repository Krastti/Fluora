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
struct ResourceValue;
struct ArrayValue;

// Служебное состояние поля до первого присваивания
struct UninitializedField {};

// Единолично владеет экземпляром. При копировании создаёт независимую копию всех полей, включая вложенные
class StructValue {
private:
  UniquePtr<StructInstance> instance;
public:
  explicit StructValue(UniquePtr<StructInstance> instance);

  StructValue(const StructValue& other);
  StructValue& operator=(const StructValue& other);

  StructValue(StructValue&& other) noexcept;
  StructValue& operator=(StructValue&& other) noexcept;

  // Ссылка действует, пока жив экземпляр. После передачи владения вызов get у источника вызывает ошибку
  StructInstance& get();
  [[nodiscard]] const StructInstance& get() const;

  ~StructValue();
};

using ScalarValue = std::variant<double, int, bool, std::string>;

// На каждой позиции массива может быть скаляр или вложенный массив
using ArrayElement = std::variant<double, int, bool, std::string, ArrayValue>;

// Общее представление значений переменных, полей и результатов выражений
using Value = std::variant<double, int, bool, std::string, StructValue, UninitializedField, ArrayValue, ResourceValue>;

struct ArrayValue {
    Array<ArrayElement> elements;
};

// Ресурсом управляет хранилище. Все копии ссылки обозначают один ресурс в пределах запуска
struct ResourceValue {
    std::uint64_t sessionId;
    std::uint64_t resourceId;
};

// Объявленное поле без значения хранит UninitializedField, а неизвестного поля в словаре нет
struct StructInstance {
  std::string typeName;
  Dict<std::string, Value> fields;
};

// Сохраняет тип скаляра, в том числе различие между int и double
ScalarValue toScalar(const Value& value);

Value fromScalar(const ScalarValue& value);

// Для записи по индексу проверяет значение через toScalar и отклоняет вложенный массив
ArrayElement scalarElement(const Value& value);

// При чтении сохраняет вид элемента, в том числе вложенный массив
Value elementValue(const ArrayElement& element);

// Принимает int или double с конечным неотрицательным целым значением в диапазоне size_t
// Индекс с длиной конкретного массива сравнивает исполнитель
std::size_t arrayPosition(const Value& value);

// Вызывает ошибку, если в операцию передали массив целиком
void rejectArray(const Value& value);

}

#endif // DATASTRUCTURES_MINILANG_VALUE_H
