#ifndef DATASTRUCTURES_ENUMERATOR_TPP
#define DATASTRUCTURES_ENUMERATOR_TPP

#include <stdexcept>

template<typename T>
Enumerator<T>::Enumerator(T* items, const std::size_t count)
  : items(items), count(count), index(0), started(false) {
  if (count != 0 && items == nullptr) {
    throw std::invalid_argument("Перечислитель не может обходить пустой буфер с ненулевым размером");
  }
}

template<typename T>
bool Enumerator<T>::moveNext() {
  if (index >= count) return false;

  if (!started) {
    started = true;
    return count != 0;
  }

  ++index;
  return index < count;
}

template<typename T>
T& Enumerator<T>::current() {
  if (!started || index >= count) throw std::out_of_range("Перечислитель не установлен на элемент");
  return items[index];
}

template<typename T>
const T& Enumerator<T>::current() const {
  if (!started || index >= count) throw std::out_of_range("Перечислитель не установлен на элемент");
  return items[index];
}

#endif // DATASTRUCTURES_ENUMERATOR_TPP
