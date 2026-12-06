#ifndef DATASTRUCTURES_HASHTABLE_H
#define DATASTRUCTURES_HASHTABLE_H

#include "../Array/Array.h"
#include "../Iterator/IEnumerator.h"

#include <cstddef>
#include <iterator>
#include <utility>

// Не трогать мои TODO!
// TODO Сделать хэш-таблицу через цепочки и через смещение

template<typename Key, typename Value>
class HashTable {
private:
  struct Node {
    std::pair<const Key, Value> entry;
    Node* next = nullptr;

    Node(Key key, Value data, Node* next = nullptr);
  };

  class HashTableEnumerator : public IEnumerator<std::pair<const Key, Value>> {
  private:
    friend class HashTable;
    const HashTable* table = nullptr;
    std::size_t nextBucket = 0;
    Node* currentNode = nullptr;

    explicit HashTableEnumerator(const HashTable& table, bool atEnd = false) noexcept;

  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = std::pair<const Key, Value>;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using pointer = value_type*;

    HashTableEnumerator() noexcept = default;
    explicit HashTableEnumerator(HashTable& table, bool atEnd = false) noexcept;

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

  // Таблица владеет узлами цепочек; пустая корзина содержит nullptr
  Array<Node*> buckets;
  std::size_t nodeCount = 0;

  std::size_t bucketIndex(const Key& key) const;

  Node* findNode(const Key& key);
  const Node* findNode(const Key& key) const;

  // Перераспределяет цепочки, сохраняя адреса записей и делая итераторы недействительными
  void rehash(std::size_t bucketCount);
  void clear() noexcept;

public:
  using Iterator = HashTableEnumerator;

  Iterator begin() noexcept;
  Iterator end() noexcept;

  HashTable();

  HashTable(const HashTable& other);
  HashTable& operator=(const HashTable& other);

  HashTable(HashTable&& other) noexcept;
  HashTable& operator=(HashTable&& other) noexcept;

  void insert(Key key, Value data);
  void remove(Key key);
  void replace(Key key, Value data);

  Value& at(const Key& key);
  const Value& at(const Key& key) const;

  [[nodiscard]] bool containsKey(const Key& key) const;
  [[nodiscard]] std::size_t size() const noexcept;

  // Порядок элементов не определён
  Array<std::pair<Key, Value>> entries() const;
  Array<Key> keys() const;

  ~HashTable();
};

#include "HashTable.tpp"

#endif //DATASTRUCTURES_HASHTABLE_H
