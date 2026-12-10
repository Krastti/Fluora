#pragma once

#include <functional>
#include <limits>
#include <stdexcept>

template<typename Key, typename Value>
HashTable<Key, Value>::Node::Node(Key key, Value data, Node* next)
  : entry(std::move(key), std::move(data)), next(next) {}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTable() = default;

template<typename Key, typename Value>
HashTable<Key, Value>::HashTable(const HashTable& other) {
  try {
    for (const Node* head : other.buckets) {
      for (const Node* node = head; node != nullptr; node = node->next) {
        insert(node->entry.first, node->entry.second);
      }
    }
  } catch (...) {
    clear();
    throw;
  }
}

template<typename Key, typename Value>
HashTable<Key, Value>& HashTable<Key, Value>::operator=(const HashTable& other) {
  if (this == &other) return *this;
  HashTable copy(other);
  *this = std::move(copy);
  return *this;
}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTable(HashTable&& other) noexcept
  : buckets(std::move(other.buckets)), nodeCount(std::exchange(other.nodeCount, 0)),
    displaced(std::move(other.displaced)) {}

template<typename Key, typename Value>
HashTable<Key, Value>& HashTable<Key, Value>::operator=(HashTable&& other) noexcept {
  if (this == &other) return *this;
  clear();
  buckets = std::move(other.buckets);
  displaced = std::move(other.displaced);
  nodeCount = std::exchange(other.nodeCount, 0);
  return *this;
}

template<typename Key, typename Value>
std::size_t HashTable<Key, Value>::bucketIndex(const Key& key) const {
  return std::hash<Key>{}(key) % buckets.size();
}

template<typename Key, typename Value>
auto HashTable<Key, Value>::probe(const Key& key, const std::size_t hashCode, const bool forInsertion) const -> ProbeResult {
  const std::size_t count = buckets.size();
  if (count == 0) return {};
  std::size_t firstAvailable = count;
  std::size_t index = hashCode % count;
  for (std::size_t visited = 0; visited < count; ++visited) {
    std::size_t length = 0;
    for (const Node* node = buckets[index]; node != nullptr; node = node->next) {
      if (node->entry.first == key) return {.node = node, .index = index};
      ++length;
    }
    if (length < maxChainLength && firstAvailable == count) firstAvailable = index;
    // Без проходящих дальше записей поиск завершён; вставке ещё может понадобиться место
    if (displaced[index] == 0 && (!forInsertion || firstAvailable != count)) return {nullptr, firstAvailable};
    index = (index + 1) % count;
  }
  return {nullptr, firstAvailable};
}

template<typename Key, typename Value>
const HashTable<Key, Value>::Node* HashTable<Key, Value>::findNode(const Key& key) const {
  if (buckets.size() == 0) return nullptr;
  return probe(key, std::hash<Key>{}(key)).node;
}

template<typename Key, typename Value>
HashTable<Key, Value>::Node* HashTable<Key, Value>::findNode(const Key& key) {
  return const_cast<Node*>(std::as_const(*this).findNode(key));
}

template<typename Key, typename Value>
void HashTable<Key, Value>::rehash(std::size_t bucketCount) {
  if (bucketCount == 0) throw std::invalid_argument("Bucket count is zero");

  Array<Node*> newBuckets;
  for (std::size_t i = 0; i < bucketCount; ++i) newBuckets.push_back(nullptr);

  Array<std::size_t> newDisplaced;
  Array<std::size_t> lengths;
  for (std::size_t i = 0; i < bucketCount; ++i) {
    newDisplaced.push_back(0);
    lengths.push_back(0);
  }

  // Рассчитываем размещение с ограничением цепочек до изменения связей между узлами
  Array<std::size_t> indices;
  for (const Node* head : buckets) {
    for (const Node* node = head; node != nullptr; node = node->next) {
      std::size_t index = std::hash<Key>{}(node->entry.first) % bucketCount;
      while (lengths[index] == maxChainLength) {
        ++newDisplaced[index];
        index = (index + 1) % bucketCount;
      }
      indices.push_back(index);
      ++lengths[index];
    }
  }

  std::size_t position = 0;
  for (Node* head : buckets) {
    while (head != nullptr) {
      Node* next = head->next;
      const std::size_t index = indices[position++];
      head->next = newBuckets[index];
      newBuckets[index] = head;
      head = next;
    }
  }
  buckets = std::move(newBuckets);
  displaced = std::move(newDisplaced);
}

template<typename Key, typename Value>
void HashTable<Key, Value>::insert(Key key, Value data) {
  const std::size_t hashCode = std::hash<Key>{}(key);
  auto result = probe(key, hashCode, true);
  if (result.node != nullptr) return;

  if (buckets.size() == 0) {
    rehash(8);
    result = probe(key, hashCode, true);
  } else if (nodeCount >= buckets.size() - buckets.size() / 4) {
    if (buckets.size() > std::numeric_limits<std::size_t>::max() / 2) {
      throw std::length_error("HashTable capacity overflow");
    }
    rehash(buckets.size() * 2);
    result = probe(key, hashCode, true);
  }

  const std::size_t index = result.index;
  const std::size_t home = hashCode % buckets.size();
  Node* node = new Node(std::move(key), std::move(data), buckets[index]);

  buckets[index] = node;
  for (std::size_t crossed = home; crossed != index; crossed = (crossed + 1) % buckets.size()) {
    ++displaced[crossed];
  }
  ++nodeCount;
}

template<typename Key, typename Value>
void HashTable<Key, Value>::remove(Key key) {
  if (nodeCount == 0) throw std::logic_error("Root is NULL");
  const std::size_t index = probe(key, std::hash<Key>{}(key)).index;
  if (index == buckets.size()) throw std::out_of_range("Key does not exist");
  // Указатель на звено позволяет одинаково удалить начало и внутренний узел цепочки
  Node** slot = &buckets[index];
  while (*slot != nullptr) {
    if ((*slot)->entry.first == key) {
      // Хеш вычисляется до изменения таблицы, поскольку пользовательский хеш может бросить исключение
      const std::size_t home = bucketIndex(key);
      Node* node = *slot;
      *slot = node->next;
      delete node;
      for (std::size_t crossed = home; crossed != index; crossed = (crossed + 1) % buckets.size()) {
        --displaced[crossed];
      }
      --nodeCount;
      return;
    }
    slot = &(*slot)->next;
  }
  throw std::out_of_range("Key does not exist");
}

template<typename Key, typename Value>
void HashTable<Key, Value>::replace(Key key, Value data) {
  if (nodeCount == 0) throw std::logic_error("Root is NULL");
  at(key) = data;
}

template<typename Key, typename Value>
Value& HashTable<Key, Value>::at(const Key& key) {
  Node* node = findNode(key);
  if (node == nullptr) throw std::out_of_range("Key does not exist");
  return node->entry.second;
}

template<typename Key, typename Value>
const Value& HashTable<Key, Value>::at(const Key& key) const {
  const Node* node = findNode(key);
  if (node == nullptr) throw std::out_of_range("Key does not exist");
  return node->entry.second;
}

template<typename Key, typename Value>
Value* HashTable<Key, Value>::find(const Key& key) {
  Node* node = findNode(key);
  return node == nullptr ? nullptr : &node->entry.second;
}

template<typename Key, typename Value>
const Value* HashTable<Key, Value>::find(const Key& key) const {
  const Node* node = findNode(key);
  return node == nullptr ? nullptr : &node->entry.second;
}

template<typename Key, typename Value>
bool HashTable<Key, Value>::contains(const Key& key) const {
  return findNode(key) != nullptr;
}

template<typename Key, typename Value>
bool HashTable<Key, Value>::containsKey(const Key& key) const {
  return contains(key);
}

template<typename Key, typename Value>
std::size_t HashTable<Key, Value>::size() const noexcept {
  return nodeCount;
}

template<typename Key, typename Value>
Array<std::pair<Key, Value>> HashTable<Key, Value>::entries() const {
  Array<std::pair<Key, Value>> result;
  HashTableEnumerator enumerator(*this);
  while (enumerator.moveNext()) {
    const auto& entry = enumerator.current();
    result.push_back({entry.first, entry.second});
  }
  return result;
}

template<typename Key, typename Value>
Array<Key> HashTable<Key, Value>::keys() const {
  Array<Key> result;
  HashTableEnumerator enumerator(*this);
  while (enumerator.moveNext()) {
    result.push_back(enumerator.current().first);
  }
  return result;
}

template<typename Key, typename Value>
void HashTable<Key, Value>::clear() noexcept {
  for (Node*& head : buckets) {
    while (head != nullptr) {
      Node* next = head->next;
      delete head;
      head = next;
    }
  }
  nodeCount = 0;
  for (std::size_t i = 0; i < displaced.size(); ++i) displaced[i] = 0;
}

template<typename Key, typename Value>
HashTable<Key, Value>::~HashTable() {
  clear();
}

template<typename Key, typename Value>
HashTable<Key, Value>::Iterator HashTable<Key, Value>::begin() noexcept {
  Iterator iterator(*this);
  (void)iterator.moveNext();
  return iterator;
}

template<typename Key, typename Value>
HashTable<Key, Value>::Iterator HashTable<Key, Value>::end() noexcept {
  return Iterator(*this, true);
}
