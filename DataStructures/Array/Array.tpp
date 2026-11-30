#pragma once

template<typename T>
Array<T>::ArrayEnumerator::ArrayEnumerator(Array& array)
  : Enumerator<T>(array.storage, array.count) {}

template<typename T>
template<typename Callable>
void Array<T>::forEach(Callable&& callable) {
  ArrayEnumerator enumerator(*this);
  while (enumerator.moveNext()) {
    callable(enumerator.current());
  }
}

template<typename T>
template<typename Callable>
void Array<T>::forEach(Callable&& callable) const {
  for (size_t i = 0; i < count; ++i) {
    callable(static_cast<const T&>(storage[i]));
  }
}

template<typename T>
Array<T>::Array(const Array& other) {
  if (other.allocated == 0) return;

  storage = new T[other.allocated];
  allocated = other.allocated;

  try {
    for (; count < other.count; ++count) storage[count] = other.storage[count];
  } catch (...) {
    delete[] storage;
    storage = nullptr;
    allocated = 0;
    throw;
  }
}

template<typename T>
Array<T>::Array(Array&& other) noexcept : storage(other.storage), count(other.count), allocated(other.allocated) {
  other.storage = nullptr;
  other.count = 0;
  other.allocated = 0;
}

template<typename T>
Array<T>& Array<T>::operator=(const Array& other) {
  if (this == &other) return *this;

  Array copy(other);
  *this = static_cast<Array&&>(copy);
  return *this;
}

template<typename T>
Array<T>& Array<T>::operator=(Array&& other) noexcept {
  if (this == &other) return *this;

  delete[] storage;
  storage = other.storage;
  count = other.count;
  allocated = other.allocated;
  other.storage = nullptr;
  other.count = 0;
  other.allocated = 0;
  return *this;
}

template<typename T>
size_t Array<T>::size() const noexcept {
  return count;
}

template<typename T>
T& Array<T>::operator[](size_t index) noexcept {
  return storage[index];
}

template<typename T>
const T& Array<T>::operator[](size_t index) const noexcept {
  return storage[index];
}

template<typename T>
T* Array<T>::begin() noexcept {
  return storage;
}

template<typename T>
const T* Array<T>::begin() const noexcept {
  return storage;
}

template<typename T>
T* Array<T>::end() noexcept {
  return count == 0 ? storage : storage + count;
}

template<typename T>
const T* Array<T>::end() const noexcept {
  return count == 0 ? storage : storage + count;
}

template<typename T>
const T* Array<T>::cbegin() const noexcept {
  return begin();
}

template<typename T>
const T* Array<T>::cend() const noexcept {
  return end();
}

template<typename T>
void Array<T>::push_back(T value) {
  if (allocated != 0 && count < allocated - allocated / 4) {
    if constexpr (std::is_copy_assignable_v<T>) storage[count] = value;
    else storage[count] = std::move(value);
    ++count;
    return;
  }

  constexpr size_t maxSize = static_cast<size_t>(-1);
  if (allocated > maxSize / 2) throw std::length_error("Array capacity overflow");

  const size_t newCapacity = allocated == 0 ? 4 : allocated * 2;
  if (newCapacity > maxSize / sizeof(T)) throw std::length_error("Array capacity overflow");

  T* newStorage = new T[newCapacity];
  try {
    if constexpr (std::is_copy_assignable_v<T>) {
      for (size_t i = 0; i < count; ++i) newStorage[i] = storage[i];
      newStorage[count] = value;
    } else {
      // Безопасное перемещение сохраняет владельцев при расширении массива.
      static_assert(std::is_nothrow_move_assignable_v<T>);
      for (size_t i = 0; i < count; ++i) newStorage[i] = std::move(storage[i]);
      newStorage[count] = std::move(value);
    }
  } catch (...) {
    delete[] newStorage;
    throw;
  }

  delete[] storage;
  storage = newStorage;
  allocated = newCapacity;
  ++count;
}

template<typename T>
void Array<T>::pop_back() {
  if (count == 0) throw std::out_of_range("Array is empty");

  // Буфер хранит уже сконструированные элементы, поэтому сбрасываем последний слот.
  T empty{};
  if constexpr (std::is_move_assignable_v<T>) storage[count - 1] = std::move(empty);
  else storage[count - 1] = empty;
  --count;
}

template<typename T>
Array<T>::~Array() {
  delete[] storage;
}
