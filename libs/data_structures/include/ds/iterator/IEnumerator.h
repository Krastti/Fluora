#ifndef DATASTRUCTURES_IENUMERATOR_H
#define DATASTRUCTURES_IENUMERATOR_H

template<typename T>
class IEnumerator {
public:
  virtual ~IEnumerator() = default;

  [[nodiscard]] virtual bool moveNext() = 0;
  [[nodiscard]] virtual T& current() = 0;
  [[nodiscard]] virtual const T& current() const = 0;
};

#endif //DATASTRUCTURES_IENUMERATOR_H
