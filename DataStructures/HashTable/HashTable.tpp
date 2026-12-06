#pragma once

#include <functional>
#include <limits>
#include <stdexcept>

template<typename Key, typename Value>
HashTable<Key, Value>::Node::Node(Key key, Value data, Node* next)
  : entry(std::move(key), std::move(data)), next(next) {}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator::HashTableEnumerator(const HashTable& table, bool atEnd) noexcept
  : table(&table), nextBucket(atEnd ? table.buckets.size() : 0) {}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator::HashTableEnumerator(HashTable& table, bool atEnd) noexcept
  : HashTableEnumerator(std::as_const(table), atEnd) {}

template<typename Key, typename Value>
bool HashTable<Key, Value>::HashTableEnumerator::moveNext() noexcept {
  if (currentNode != nullptr) currentNode = currentNode->next;
  while (currentNode == nullptr && table != nullptr && nextBucket < table->buckets.size()) {
    currentNode = table->buckets[nextBucket++];
  }
  return currentNode != nullptr;
}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator::reference HashTable<Key, Value>::HashTableEnumerator::current() {
  return **this;
}

template<typename Key, typename Value>
const HashTable<Key, Value>::HashTableEnumerator::value_type& HashTable<Key, Value>::HashTableEnumerator::current() const {
  return **this;
}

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
  : buckets(std::move(other.buckets)), nodeCount(std::exchange(other.nodeCount, 0)) {}

template<typename Key, typename Value>
HashTable<Key, Value>& HashTable<Key, Value>::operator=(HashTable&& other) noexcept {
  if (this == &other) return *this;
  clear();
  buckets = std::move(other.buckets);
  nodeCount = std::exchange(other.nodeCount, 0);
  return *this;
}

template<typename Key, typename Value>
std::size_t HashTable<Key, Value>::bucketIndex(const Key& key) const {
  return std::hash<Key>{}(key) % buckets.size();
}

template<typename Key, typename Value>
const HashTable<Key, Value>::Node* HashTable<Key, Value>::findNode(const Key& key) const {
  if (buckets.size() == 0) return nullptr;

  const Node* node = buckets[bucketIndex(key)];
  while (node != nullptr) {
    if (node->entry.first == key) return node;
    node = node->next;
  }

  return nullptr;
}

template<typename Key, typename Value>
HashTable<Key, Value>::Node* HashTable<Key, Value>::findNode(const Key& key) {
  // Поиск общий для обеих перегрузок; изменяемый доступ возвращается только для неконстантной таблицы
  return const_cast<Node*>(std::as_const(*this).findNode(key));
}

template<typename Key, typename Value>
void HashTable<Key, Value>::rehash(std::size_t bucketCount) {
  if (bucketCount == 0) throw std::invalid_argument("Bucket count is zero");

  Array<Node*> newBuckets;
  for (std::size_t i = 0; i < bucketCount; ++i) newBuckets.push_back(nullptr);

  // Сначала вычисляем индексы, чтобы ошибка хеширования не повредила цепочки
  Array<std::size_t> indices;
  for (const Node* head : buckets) {
    for (const Node* node = head; node != nullptr; node = node->next) {
      indices.push_back(std::hash<Key>{}(node->entry.first) % bucketCount);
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
}

template<typename Key, typename Value>
void HashTable<Key, Value>::insert(Key key, Value data) {
  if (findNode(key) != nullptr) return;

  if (buckets.size() == 0) {
    rehash(8);
  } else if (nodeCount >= buckets.size() - buckets.size() / 4) {
    if (buckets.size() > std::numeric_limits<std::size_t>::max() / 2) {
      throw std::length_error("HashTable capacity overflow");
    }
    rehash(buckets.size() * 2);
  }

  const std::size_t index = bucketIndex(key);
  Node* node = new Node(std::move(key), std::move(data), buckets[index]);

  buckets[index] = node;
  ++nodeCount;
}

template<typename Key, typename Value>
void HashTable<Key, Value>::remove(Key key) {
  if (nodeCount == 0) throw std::logic_error("Root is NULL");
  // Указатель на звено позволяет одинаково удалить начало и внутренний узел цепочки
  Node** slot = &buckets[bucketIndex(key)];
  while (*slot != nullptr) {
    if ((*slot)->entry.first == key) {
      Node* node = *slot;
      *slot = node->next;
      delete node;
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
bool HashTable<Key, Value>::containsKey(const Key& key) const {
  return findNode(key) != nullptr;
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
}

template<typename Key, typename Value>
HashTable<Key, Value>::~HashTable() {
  clear();
}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator::reference HashTable<Key, Value>::HashTableEnumerator::operator*() const {
  if (currentNode == nullptr) throw std::out_of_range("Перечислитель не установлен на элемент");
  return currentNode->entry;
}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator::pointer HashTable<Key, Value>::HashTableEnumerator::operator->() const {
  return &**this;
}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator& HashTable<Key, Value>::HashTableEnumerator::operator++() noexcept {
  (void)moveNext();
  return *this;
}

template<typename Key, typename Value>
HashTable<Key, Value>::HashTableEnumerator HashTable<Key, Value>::HashTableEnumerator::operator++(int) noexcept {
  HashTableEnumerator previous = *this;
  ++*this;
  return previous;
}

template<typename Key, typename Value>
bool HashTable<Key, Value>::HashTableEnumerator::operator==(const HashTableEnumerator& other) const noexcept {
  return table == other.table && currentNode == other.currentNode && nextBucket == other.nextBucket;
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
