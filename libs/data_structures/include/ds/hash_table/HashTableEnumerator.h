#ifndef DATASTRUCTURES_HASHTABLEENUMERATOR_H
#define DATASTRUCTURES_HASHTABLEENUMERATOR_H

#include "ds/iterator/IEnumerator.h"

#include <cstddef>
#include <iterator>
#include <utility>

template<typename Key, typename Value>
class HashTable;

template<typename Key, typename Value>
class HashTableEnumerator : public IEnumerator<std::pair<const Key, Value>> {
private:
  friend class HashTable<Key, Value>;
  using Node = typename HashTable<Key, Value>::Node;
  const HashTable<Key, Value>* table = nullptr;
  std::size_t nextBucket = 0;
  Node* currentNode = nullptr;

  explicit HashTableEnumerator(const HashTable<Key, Value>& table, bool atEnd = false) noexcept;

public:
  using iterator_category = std::forward_iterator_tag;
  using value_type = std::pair<const Key, Value>;
  using difference_type = std::ptrdiff_t;
  using reference = value_type&;
  using pointer = value_type*;

  HashTableEnumerator() noexcept = default;
  explicit HashTableEnumerator(HashTable<Key, Value>& table, bool atEnd = false) noexcept;

  // Продолжает текущую цепочку, затем переходит к следующей непустой корзине
  [[nodiscard]] bool moveNext() noexcept override;
  [[nodiscard]] reference current() override;
  [[nodiscard]] const value_type& current() const override;

  reference operator*() const;
  pointer operator->() const;
  HashTableEnumerator& operator++() noexcept;
  HashTableEnumerator operator++(int) noexcept;
  bool operator==(const HashTableEnumerator& other) const noexcept;
};

#include "HashTableEnumerator.tpp"

#endif //DATASTRUCTURES_HASHTABLEENUMERATOR_H
