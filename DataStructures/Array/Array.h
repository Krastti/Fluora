#ifndef DATASTRUCTURES_ARRAY_H
#define DATASTRUCTURES_ARRAY_H

#include "../Iterator/Enumerator.h"

#include <stddef.h>
#include <stdexcept>
#include <type_traits>
#include <utility>

template<typename T>
class Array {
private:
  T* storage = nullptr;
  size_t count = 0;
  size_t allocated = 0;

  class ArrayEnumerator : public Enumerator<T> {
  public:
    explicit ArrayEnumerator(Array& array);
  };

public:
  Array() noexcept = default;

  Array(const Array& other);
  Array(Array&& other) noexcept;

  Array& operator=(const Array& other);
  Array& operator=(Array&& other) noexcept;

  [[nodiscard]] size_t size() const noexcept;
  T& operator[](size_t index) noexcept;
  const T& operator[](size_t index) const noexcept;

  [[nodiscard]] T* begin() noexcept;
  [[nodiscard]] const T* begin() const noexcept;

  [[nodiscard]] T* end() noexcept;
  [[nodiscard]] const T* end() const noexcept;

  [[nodiscard]] const T* cbegin() const noexcept;
  [[nodiscard]] const T* cend() const noexcept;

  void push_back(T value);

  template<typename Callable>
  void forEach(Callable&& callable);
  template<typename Callable>
  void forEach(Callable&& callable) const;

  // Удаляет последний элемент. Для пустого массива выбрасывает std::out_of_range.
  void pop_back();

  ~Array();
};

#include "Array.tpp"

#endif // DATASTRUCTURES_ARRAY_H
