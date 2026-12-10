#ifndef DATASTRUCTURES_HASHTABLE_H
#define DATASTRUCTURES_HASHTABLE_H

#include "ds/array/Array.h"
#include "ds/hash_table/HashTableEnumerator.h"

#include <cstddef>
#include <utility>

template<typename Key, typename Value>
class HashTable {
private:
  static constexpr std::size_t maxChainLength = 10;

  struct Node {
    std::pair<const Key, Value> entry;
    Node* next = nullptr;

    Node(Key key, Value data, Node* next = nullptr);
  };

  friend class HashTableEnumerator<Key, Value>;
  using HashTableEnumerator = ::HashTableEnumerator<Key, Value>;

  // Таблица владеет узлами цепочек. Пустая корзина содержит nullptr
  Array<Node*> buckets;
  std::size_t nodeCount = 0;

  // Число записей, путь пробирования которых проходит через корзину дальше
  Array<std::size_t> displaced;

  struct ProbeResult {
    const Node* node = nullptr;
    std::size_t index = 0;
  };

  // Ищет ключ и место вставки за один проход, используя уже вычисленный хеш
  ProbeResult probe(const Key& key, std::size_t hashCode, bool forInsertion = false) const;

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

  Value* find(const Key& key);
  const Value* find(const Key& key) const;

  [[nodiscard]] bool contains(const Key& key) const;
  [[nodiscard]] bool containsKey(const Key& key) const;
  [[nodiscard]] std::size_t size() const noexcept;

  // Порядок элементов не определён
  Array<std::pair<Key, Value>> entries() const;
  Array<Key> keys() const;

  ~HashTable();
};

#include "HashTable.tpp"

#endif //DATASTRUCTURES_HASHTABLE_H
