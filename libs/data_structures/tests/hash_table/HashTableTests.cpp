#include "ds/hash_table/HashTable.h"
#include "ds/trees/RedBlackTree.h"

#include <gtest/gtest.h>
#include <limits>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
  struct CollisionKey {
    int value = 0;
    std::size_t hashCode = 0;
    static inline std::size_t comparisons = 0;
    static inline std::size_t hashes = 0;
    bool operator==(const CollisionKey& other) const {
      ++comparisons;
      return value == other.value && hashCode == other.hashCode;
    }
  };
  struct ThrowingKey {
    int value = 0;
    static inline bool fail = false;
    bool operator==(const ThrowingKey&) const = default;
  };
}

namespace std {
  template<> struct hash<CollisionKey> {
    size_t operator()(const CollisionKey& key) const noexcept {
      ++CollisionKey::hashes;
      return key.hashCode;
    }
  };
  template<> struct hash<ThrowingKey> {
    size_t operator()(const ThrowingKey& key) const {
      if (ThrowingKey::fail && key.value == 0) throw runtime_error("hash failed");
      return hash<int>{}(key.value);
    }
  };
}

TEST(HashTable, EmptyTable) {
  HashTable<int, std::string> table;
  EXPECT_EQ(table.size(), 0u);
  EXPECT_EQ(table.keys().size(), 0u);
  EXPECT_EQ(table.entries().size(), 0u);
  EXPECT_THROW(table.remove(1), std::logic_error);
  EXPECT_THROW(table.replace(1, "x"), std::logic_error);
}

TEST(HashTable, EmptyAndMissingKeysMatchMap) {
  HashTable<int, std::string> table;
  Map<int, std::string> tree;
  EXPECT_EQ(table.size(), tree.size());
  EXPECT_FALSE(table.containsKey(1));
  EXPECT_EQ(table.keys().size(), 0u);
  EXPECT_EQ(table.entries().size(), 0u);
  EXPECT_THROW(table.at(1), std::out_of_range);
  EXPECT_THROW(std::as_const(table).at(1), std::out_of_range);
  EXPECT_THROW(table.remove(1), std::logic_error);
  EXPECT_THROW(table.replace(1, "x"), std::logic_error);
  table.insert(1, "first");
  table.insert(1, "second");
  tree.insert(1, "first");
  tree.insert(1, "second");
  EXPECT_EQ(table.at(1), tree.at(1));
  EXPECT_EQ(table.size(), 1u);
  EXPECT_THROW(table.remove(2), std::out_of_range);
  EXPECT_THROW(table.replace(2, "x"), std::out_of_range);
  table.replace(1, "third");
  EXPECT_EQ(std::as_const(table).at(1), "third");
  table.at(1) = "fourth";
  EXPECT_EQ(table.at(1), "fourth");
  table.remove(1);
  EXPECT_EQ(table.size(), 0u);
  EXPECT_THROW(table.remove(1), std::logic_error);
  table.insert(2, "reused");
  EXPECT_EQ(table.at(2), "reused");
}

TEST(HashTable, CollisionsAndGrowthPreserveRecordsAndReferences) {
  HashTable<CollisionKey, int> table;
  table.insert({0}, 0);
  int* first = &table.at({0});
  for (int i = 1; i < 200; ++i) table.insert({i}, i * 2);
  EXPECT_EQ(&table.at({0}), first);
  for (int i = 0; i < 200; ++i) EXPECT_EQ(table.at({i}), i * 2);
  for (int i : {199, 100, 0}) {
    table.remove({i});
    EXPECT_FALSE(table.containsKey({i}));
  }
  EXPECT_EQ(table.size(), 197u);
  EXPECT_EQ(table.keys().size(), 197u);
  for (const auto& entry : table.entries()) EXPECT_EQ(entry.second, entry.first.value * 2);
}

TEST(HashTable, CopyMoveAndSelfAssignmentPreserveOwnership) {
  HashTable<int, std::string> original;
  for (int i = 0; i < 40; ++i) original.insert(i, std::to_string(i));
  auto copy(original);
  copy.replace(0, "changed");
  copy.remove(1);
  EXPECT_EQ(original.at(0), "0");
  EXPECT_TRUE(original.containsKey(1));
  HashTable<int, std::string> assigned;
  assigned.insert(-1, "old");
  assigned = original;
  assigned = assigned;
  EXPECT_EQ(assigned.size(), 40u);
  EXPECT_FALSE(assigned.containsKey(-1));
  HashTable<int, std::string> moved(std::move(copy));
  EXPECT_EQ(moved.at(0), "changed");
  EXPECT_EQ(copy.size(), 0u);
  copy.insert(9, "reused");
  assigned = std::move(moved);
  assigned = std::move(assigned);
  EXPECT_EQ(assigned.size(), 39u);
  EXPECT_EQ(moved.size(), 0u);
  moved.insert(5, "reused");
  EXPECT_EQ(moved.at(5), "reused");
}

TEST(HashTable, FailedRehashPreservesAllRecords) {
  HashTable<ThrowingKey, int> table;
  for (int i = 0; i < 6; ++i) table.insert({i}, i);
  ThrowingKey::fail = true;
  EXPECT_THROW(table.insert({99}, 99), std::runtime_error);
  ThrowingKey::fail = false;
  EXPECT_EQ(table.size(), 6u);
  for (int i = 0; i < 6; ++i) EXPECT_EQ(table.at({i}), i);
  table.insert({99}, 99);
  EXPECT_EQ(table.at({99}), 99);
}

TEST(HashTable, RandomOperationsMatchTreeDictionary) {
  HashTable<int, int> table;
  Map<int, int> tree;
  std::mt19937 random(17);
  for (int step = 0; step < 2000; ++step) {
    const int key = static_cast<int>(random() % 80);
    const int value = static_cast<int>(random() % 1000);
    switch (random() % 3) {
      case 0:
        table.insert(key, value);
        tree.insert(key, value);
        break;
      case 1:
        if (tree.containsKey(key)) {
          table.replace(key, value);
          tree.replace(key, value);
        }
        break;
      case 2:
        if (tree.containsKey(key)) {
          table.remove(key);
          tree.remove(key);
        }
        break;
    }
    ASSERT_EQ(table.size(), tree.size());
    for (const auto& entry : tree.entries()) ASSERT_EQ(table.at(entry.first), entry.second);
  }
  std::map<int, int> actual;
  for (const auto& entry : table.entries()) EXPECT_TRUE(actual.emplace(entry).second);
  for (const auto& key : table.keys()) EXPECT_EQ(actual.count(key), 1u);
  EXPECT_EQ(actual.size(), tree.size());
}

struct ThrowingValue {
  int value = 0;
  static inline int copiesBeforeThrow = -1;
  ThrowingValue() = default;
  explicit ThrowingValue(int value) : value(value) {}
  ThrowingValue(const ThrowingValue& other) : value(other.value) {
    if (copiesBeforeThrow == 0) throw std::runtime_error("copy failed");
    if (copiesBeforeThrow > 0) --copiesBeforeThrow;
  }
  ThrowingValue(ThrowingValue&&) noexcept = default;
  ThrowingValue& operator=(const ThrowingValue&) = default;
};

TEST(HashTable, FailedCopyPreservesSourceAndAssignmentTarget) {
  HashTable<int, ThrowingValue> source;
  for (int i = 0; i < 10; ++i) source.insert(i, ThrowingValue(i));
  HashTable<int, ThrowingValue> target;
  target.insert(-1, ThrowingValue(42));
  ThrowingValue::copiesBeforeThrow = 2;
  EXPECT_THROW(target = source, std::runtime_error);
  ThrowingValue::copiesBeforeThrow = -1;
  EXPECT_EQ(target.size(), 1u);
  EXPECT_EQ(target.at(-1).value, 42);
  EXPECT_EQ(source.size(), 10u);
  for (int i = 0; i < 10; ++i) EXPECT_EQ(source.at(i).value, i);
}

TEST(HashTable, EnumerationSkipsEmptyBucketsAndHandlesRemovedRecords) {
  HashTable<int, int> table;
  for (int i = 0; i < 80; ++i) table.insert(i, i * 3);
  for (int i = 0; i < 80; ++i) {
    if (i != 17 && i != 63) table.remove(i);
  }
  const auto entries = std::as_const(table).entries();
  std::map<int, int> actual;
  for (const auto& entry : entries) EXPECT_TRUE(actual.emplace(entry).second);
  const std::map<int, int> expected{{17, 51}, {63, 189}};
  EXPECT_EQ(actual, expected);
  const auto keys = std::as_const(table).keys();
  ASSERT_EQ(keys.size(), 2u);
  EXPECT_NE(keys[0], keys[1]);
  for (int key : keys) EXPECT_EQ(expected.count(key), 1u);
  table.remove(17);
  table.remove(63);
  EXPECT_EQ(table.entries().size(), 0u);
  EXPECT_EQ(table.keys().size(), 0u);
}

TEST(HashTable, IteratorsSupportMutableTraversal) {
  HashTable<int, int> table;
  EXPECT_EQ(table.begin(), table.end());
  for (int i = 0; i < 80; ++i) table.insert(i, i);
  for (auto& [key, value] : table) value = key * 4;
  std::map<int, int> actual;
  for (const auto& entry : table) EXPECT_TRUE(actual.emplace(entry.first, entry.second).second);
  ASSERT_EQ(actual.size(), 80u);
  for (int i = 0; i < 80; ++i) EXPECT_EQ(actual.at(i), i * 4);
  auto it = table.begin();
  auto copy = it;
  EXPECT_EQ(it, copy);
  EXPECT_EQ(it->second, it->first * 4);
  it->second = -1;
  EXPECT_EQ(copy->second, -1);
  auto saved = it++;
  EXPECT_NE(it, saved);
  EXPECT_EQ(saved, copy);
  EXPECT_EQ(std::distance(table.begin(), table.end()), 80);
  static_assert(std::is_const_v<std::remove_reference_t<decltype((it->first))>>);
  static_assert(!std::is_const_v<std::remove_reference_t<decltype((it->second))>>);
}

TEST(HashTable, IteratorsVisitCollisionsAndSkipEmptyBuckets) {
  HashTable<CollisionKey, int> table;
  for (int i = 0; i < 30; ++i) table.insert({i}, i);
  std::map<int, int> actual;
  for (auto it = table.begin(); it != table.end(); ++it) {
    EXPECT_TRUE(actual.emplace(it->first.value, it->second).second);
  }
  EXPECT_EQ(actual.size(), 30u);
  for (int i = 0; i < 30; ++i) table.remove({i});
  EXPECT_EQ(table.begin(), table.end());
  table.insert({9}, 42);
  auto it = table.begin();
  EXPECT_EQ(it->second, 42);
  EXPECT_EQ(++it, table.end());
  EXPECT_EQ(++it, table.end());
  HashTable<CollisionKey, int> moved(std::move(table));
  EXPECT_EQ(table.begin(), table.end());
  EXPECT_EQ(moved.begin()->second, 42);
}

static_assert(std::forward_iterator<HashTable<int, int>::Iterator>);

TEST(HashTable, HybridPreservesSearchAndUniquenessAfterDeletion) {
  HashTable<CollisionKey, int> table;
  for (int i = 0; i < 11; ++i) table.insert({i}, i);
  table.remove({1});
  EXPECT_EQ(table.at({10}), 10);
  table.insert({10}, 99);
  EXPECT_EQ(table.size(), 10u);
  EXPECT_EQ(table.at({10}), 10);
  // Опустошаем исходную цепочку, оставляя смещённую запись в следующей корзине
  for (int i = 0; i < 10; ++i) {
    if (i != 1) table.remove({i});
  }
  EXPECT_EQ(table.at({10}), 10);
  table.insert({10}, 99);
  EXPECT_EQ(table.size(), 1u);
  table.insert({11}, 11);
  EXPECT_EQ(table.at({11}), 11);
  EXPECT_EQ(table.size(), 2u);
  EXPECT_FALSE(table.containsKey({99}));
  EXPECT_THROW(table.remove({99}), std::out_of_range);
  EXPECT_THROW(table.at({99}), std::out_of_range);
  for (auto& [key, value] : table) value = key.value * 2;
  EXPECT_EQ(table.entries().size(), table.size());
  for (const auto& entry : table.entries()) EXPECT_EQ(entry.second, entry.first.value * 2);
}

TEST(HashTable, HybridTerminatesWithOnlyDeletedEmptySlots) {
  using Table = HashTable<int, int>;
  Table table;
  table.insert(7, 7);
  table.insert(15, 15);
  table.remove(7);
  EXPECT_EQ(table.at(15), 15);
  table.remove(15);
  // Последовательно оставляем отметку в каждой корзине без роста числа живых записей
  for (int i = 0; i < 8; ++i) {
    table.insert(i, i);
    table.remove(i);
  }
  EXPECT_FALSE(table.containsKey(99));
  table.insert(99, 99);
  EXPECT_EQ(table.at(99), 99);
  table.replace(99, 42);
  EXPECT_EQ(std::as_const(table).at(99), 42);
}

TEST(HashTable, HybridGrowthCopyAndMovePreserveRecords) {
  using Table = HashTable<CollisionKey, int>;
  Table table;
  table.insert({0}, 0);
  int* first = &table.at({0});
  for (int i = 1; i < 100; ++i) table.insert({i}, i);
  EXPECT_EQ(&table.at({0}), first);
  table.remove({1});
  Table copy(table);
  copy.replace({0}, 42);
  EXPECT_EQ(table.at({0}), 0);
  Table assigned;
  assigned = copy;
  Table moved(std::move(assigned));
  EXPECT_EQ(moved.at({0}), 42);
  EXPECT_EQ(assigned.size(), 0u);
  assigned.insert({3}, 3);
  copy = std::move(moved);
  moved.insert({4}, 4);
  EXPECT_EQ(moved.at({4}), 4);
  EXPECT_EQ(copy.keys().size(), 99u);
  for (int i = 2; i < 100; ++i) EXPECT_EQ(copy.at({i}), i);
}

TEST(HashTable, HybridFailedRehashPreservesRecords) {
  using Table = HashTable<ThrowingKey, int>;
  Table table;
  for (int i = 0; i < 6; ++i) table.insert({i}, i);
  ThrowingKey::fail = true;
  EXPECT_THROW(table.insert({99}, 99), std::runtime_error);
  ThrowingKey::fail = false;
  EXPECT_EQ(table.size(), 6u);
  for (int i = 0; i < 6; ++i) EXPECT_EQ(table.at({i}), i);
  table.insert({99}, 99);
  EXPECT_EQ(table.at({99}), 99);
}

TEST(HashTable, HybridLimitsChainsToTenNodesAndWrapsToFirstBucket) {
  HashTable<CollisionKey, int> table;
  const std::size_t lastBucketHash = std::numeric_limits<std::size_t>::max();
  for (int i = 0; i < 10; ++i) table.insert({i, lastBucketHash}, i);
  table.insert({-1, 0}, -1);
  table.insert({10, lastBucketHash}, 10);

  // Первые десять записей остаются в последней корзине, одиннадцатая переходит в нулевую
  auto it = table.begin();
  ASSERT_NE(it, table.end());
  EXPECT_EQ(it->first.value, 10);
  ++it;
  ASSERT_NE(it, table.end());
  EXPECT_EQ(it->first.value, -1);
  std::size_t remaining = 0;
  while (++it != table.end()) ++remaining;
  EXPECT_EQ(remaining, 10u);
  for (int i = 0; i < 11; ++i) EXPECT_EQ(table.at({i, lastBucketHash}), i);

  // Рост и повторное размещение также должны сохранить ограничение цепочек
  table.insert({11, lastBucketHash}, 11);
  for (int i = 0; i < 12; ++i) EXPECT_EQ(table.at({i, lastBucketHash}), i);
  remaining = 0;
  for (const auto& entry : table) {
    if (entry.first.value == -1) break;
    ++remaining;
  }
  EXPECT_EQ(remaining, 2u);
}

TEST(HashTable, MissingKeyStopsBeforeUnrelatedOccupiedBuckets) {
  HashTable<CollisionKey, int> table;
  for (int i = 0; i < 10000; ++i) table.insert({i, static_cast<std::size_t>(i)}, i);
  CollisionKey::comparisons = 0;
  for (int i = 16384; i < 20000; ++i) {
    EXPECT_FALSE(table.containsKey({i, static_cast<std::size_t>(i)}));
  }
  EXPECT_LE(CollisionKey::comparisons, 2u * 3616u);
}

TEST(HashTable, RemovingDisplacedRecordsRestoresEarlySearchTermination) {
  HashTable<CollisionKey, int> table;
  const auto hashCode = std::numeric_limits<std::size_t>::max();
  for (int i = 0; i < 31; ++i) table.insert({i, hashCode}, i);
  // После опустошения промежуточной корзины поиск должен проходить через неё
  for (int i = 10; i < 20; ++i) table.remove({i, hashCode});
  EXPECT_EQ(table.at({30, hashCode}), 30);
  table.insert({30, hashCode}, -1);
  EXPECT_EQ(table.size(), 21u);
  table.insert({31, hashCode}, 31);
  EXPECT_EQ(table.at({31, hashCode}), 31);
  for (int i = 20; i < 32; ++i) table.remove({i, hashCode});
  // За исходной полной цепочкой больше нет вытесненных записей
  CollisionKey::comparisons = 0;
  EXPECT_FALSE(table.containsKey({99, hashCode}));
  EXPECT_LE(CollisionKey::comparisons, 20u);
  for (int i = 0; i < 10; ++i) EXPECT_EQ(table.at({i, hashCode}), i);
}

TEST(HashTable, FindReachesDisplacedKeysAndPreservesAddressAcrossGrowth) {
  HashTable<CollisionKey, int> table;
  table.insert({0}, 0);
  auto* first = table.find({0});
  ASSERT_NE(first, nullptr);
  for (int i = 1; i < 100; ++i) table.insert({i}, i);
  EXPECT_EQ(table.find({0}), first);
  for (int i = 0; i < 10; ++i) table.remove({i});
  const auto& view = table;
  for (int i = 10; i < 100; ++i) {
    ASSERT_NE(table.find({i}), nullptr);
    EXPECT_EQ(*table.find({i}), i);
    EXPECT_EQ(view.find({i}), table.find({i}));
  }
  EXPECT_EQ(table.find({0}), nullptr);
  EXPECT_EQ(view.find({100}), nullptr);
}

TEST(HashTable, InsertHashesOnceAndScansCollisionChainOnceWithoutGrowth) {
  HashTable<CollisionKey, int> table;
  CollisionKey::hashes = 0;
  table.insert({0}, 10);
  EXPECT_EQ(CollisionKey::hashes, 1u);

  CollisionKey::hashes = 0;
  CollisionKey::comparisons = 0;
  table.insert({1}, 20);
  EXPECT_EQ(CollisionKey::hashes, 1u);
  EXPECT_EQ(CollisionKey::comparisons, 1u);

  CollisionKey::hashes = 0;
  CollisionKey::comparisons = 0;
  table.insert({0}, 99);
  EXPECT_EQ(CollisionKey::hashes, 1u);
  EXPECT_EQ(CollisionKey::comparisons, 2u);
  EXPECT_EQ(table.size(), 2u);
  EXPECT_EQ(table.at({0}), 10);
}

TEST(HashTable, DuplicateAtGrowthThresholdDoesNotRehashAndGrowthReusesHash) {
  HashTable<CollisionKey, int> table;
  for (int i = 0; i < 6; ++i) table.insert({i}, i);
  auto* first = table.find({0});

  CollisionKey::hashes = 0;
  table.insert({0}, 99);
  EXPECT_EQ(CollisionKey::hashes, 1u);
  EXPECT_EQ(table.size(), 6u);
  EXPECT_EQ(table.find({0}), first);
  EXPECT_EQ(*first, 0);

  CollisionKey::hashes = 0;
  table.insert({6}, 6);
  // Один хеш нового ключа и по одному для шести перераспределяемых записей
  EXPECT_EQ(CollisionKey::hashes, 7u);
  EXPECT_EQ(table.size(), 7u);
  EXPECT_EQ(table.find({0}), first);
  for (int i = 0; i < 7; ++i) EXPECT_EQ(table.at({i}), i);
}
