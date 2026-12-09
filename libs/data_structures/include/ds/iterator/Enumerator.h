#ifndef DATASTRUCTURES_ENUMERATOR_H
#define DATASTRUCTURES_ENUMERATOR_H

#include "ds/iterator/IEnumerator.h"

#include <cstddef>

template<typename T>
class Enumerator : public IEnumerator<T> {
private:
  T* items;
  std::size_t count;
  std::size_t index;
  bool started;

public:
  Enumerator(T* items, std::size_t count);

  [[nodiscard]] bool moveNext() override;
  [[nodiscard]] T& current() override;
  [[nodiscard]] const T& current() const override;
};

#include "Enumerator.tpp"

#endif // DATASTRUCTURES_ENUMERATOR_H
