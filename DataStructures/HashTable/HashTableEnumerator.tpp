#pragma once

#include <stdexcept>

template<typename Key, typename Value>
HashTableEnumerator<Key, Value>::HashTableEnumerator(const HashTable<Key, Value>& table, bool atEnd) noexcept
  : table(&table), nextBucket(atEnd ? table.buckets.size() : 0) {}

template<typename Key, typename Value>
HashTableEnumerator<Key, Value>::HashTableEnumerator(HashTable<Key, Value>& table, bool atEnd) noexcept
  : HashTableEnumerator(std::as_const(table), atEnd) {}

template<typename Key, typename Value>
bool HashTableEnumerator<Key, Value>::moveNext() noexcept {
  if (currentNode != nullptr) currentNode = currentNode->next;
  while (currentNode == nullptr && table != nullptr && nextBucket < table->buckets.size()) {
    currentNode = table->buckets[nextBucket++];
  }
  return currentNode != nullptr;
}

template<typename Key, typename Value>
HashTableEnumerator<Key, Value>::reference HashTableEnumerator<Key, Value>::current() {
  return **this;
}

template<typename Key, typename Value>
const HashTableEnumerator<Key, Value>::value_type& HashTableEnumerator<Key, Value>::current() const {
  return **this;
}

template<typename Key, typename Value>
HashTableEnumerator<Key, Value>::reference HashTableEnumerator<Key, Value>::operator*() const {
  if (currentNode == nullptr) throw std::out_of_range("Перечислитель не установлен на элемент");
  return currentNode->entry;
}

template<typename Key, typename Value>
HashTableEnumerator<Key, Value>::pointer HashTableEnumerator<Key, Value>::operator->() const {
  return &**this;
}

template<typename Key, typename Value>
HashTableEnumerator<Key, Value>& HashTableEnumerator<Key, Value>::operator++() noexcept {
  (void)moveNext();
  return *this;
}

template<typename Key, typename Value>
HashTableEnumerator<Key, Value> HashTableEnumerator<Key, Value>::operator++(int) noexcept {
  HashTableEnumerator previous = *this;
  ++*this;
  return previous;
}

template<typename Key, typename Value>
bool HashTableEnumerator<Key, Value>::operator==(const HashTableEnumerator& other) const noexcept {
  return table == other.table && currentNode == other.currentNode && nextBucket == other.nextBucket;
}
