#include "ds/hash_table/HashTable.h"
#include "ds/trees/RedBlackTree.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <random>

namespace {
  constexpr int repetitions = 20;
  constexpr int operationCount = 7;

  struct Measurements {
    double milliseconds[operationCount]{};
  };

  // Измеряет только операции: подготовка данных и проверки выполняются снаружи
  template<typename Action>
  double measure(Action action) {
    const auto start = std::chrono::steady_clock::now();
    action();
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
  }

  template<typename Dictionary>
  void runSample(const Array<int>& keys, const Array<int>& queries, const Array<int>& mixedQueries,
                 Measurements& result) {
    Dictionary dictionary;
    const auto count = keys.size();
    result.milliseconds[0] = measure([&] {
      for (int key : keys) dictionary.insert(key, key);
    });
    ASSERT_EQ(dictionary.size(), count);
    for (int key : keys) ASSERT_EQ(dictionary.at(key), key);

    std::int64_t checksum = 0;
    result.milliseconds[1] = measure([&] {
      for (int key : queries) checksum += dictionary.at(key);
    });
    std::int64_t expected = 0;
    for (int key : keys) expected += key;
    ASSERT_EQ(checksum, expected);

    std::size_t found = 0;
    result.milliseconds[2] = measure([&] {
      for (int key : queries) found += dictionary.containsKey(key + 1);
    });
    ASSERT_EQ(found, 0u);

    result.milliseconds[5] = measure([&] {
      for (int key : queries) found += dictionary.containsKey(key);
    });
    ASSERT_EQ(found, count);

    found = 0;
    result.milliseconds[6] = measure([&] {
      for (int key : mixedQueries) found += dictionary.containsKey(key);
    });
    ASSERT_EQ(found, count / 2);

    result.milliseconds[3] = measure([&] {
      for (int key : queries) dictionary.replace(key, key + 1);
    });
    for (int key : keys) ASSERT_EQ(dictionary.at(key), key + 1);

    result.milliseconds[4] = measure([&] {
      for (int key : queries) dictionary.remove(key);
    });
    ASSERT_EQ(dictionary.size(), 0u);
    for (int key : keys) ASSERT_FALSE(dictionary.containsKey(key));
  }

  struct Statistics {
    double median;
    double lowerQuartile;
    double upperQuartile;
  };

  // Квартиль — медиана половины отсортированной выборки из 20 замеров
  Statistics summarize(const Measurements (&samples)[repetitions], int operation) {
    double values[repetitions];
    for (int i = 0; i < repetitions; ++i) values[i] = samples[i].milliseconds[operation];
    std::sort(std::begin(values), std::end(values));
    return {(values[9] + values[10]) / 2,
            (values[4] + values[5]) / 2, (values[14] + values[15]) / 2};
  }

  enum class Scenario { DenseRandom, SparseRandom, SparseAscending, SparseDescending };

  // Чётные уникальные ключи позволяют искать отсутствующий соседний нечётный ключ
  void prepare(int count, Scenario scenario, std::uint32_t seed,
               Array<int>& keys, Array<int>& queries, Array<int>& mixedQueries) {
    std::mt19937 random(seed);
    for (int i = 0; i < count; ++i) {
      const int key = scenario == Scenario::DenseRandom ? 2 * i - count
          : static_cast<int>(((static_cast<std::uint32_t>(i) * 2654435761u + seed)
                              & 0x3fffffffu) * 2u) - 1073741824;
      keys.push_back(key);
    }
    if (scenario == Scenario::SparseAscending || scenario == Scenario::SparseDescending) {
      std::ranges::sort(keys);
      if (scenario == Scenario::SparseDescending) std::ranges::reverse(keys);
    } else {
      std::ranges::shuffle(keys, random);
    }
    queries = keys;
    std::ranges::shuffle(queries, random);
    for (int i = 0; i < count; ++i) mixedQueries.push_back(queries[i] + (i % 2));
    std::ranges::shuffle(mixedQueries, random);
  }
}

TEST(DictionaryBenchmarks, StatisticsUseMiddlePairAndQuartiles) {
  Measurements samples[repetitions];
  for (int i = 0; i < repetitions; ++i) samples[i].milliseconds[0] = repetitions - i;
  const auto stats = summarize(samples, 0);
  EXPECT_DOUBLE_EQ(stats.median, 10.5);
  EXPECT_DOUBLE_EQ(stats.lowerQuartile, 5.5);
  EXPECT_DOUBLE_EQ(stats.upperQuartile, 15.5);
}

TEST(DictionaryBenchmarks, WorkloadsHaveUniqueKeysAndHalfMixedHits) {
  for (const auto scenario : {Scenario::DenseRandom, Scenario::SparseRandom,
                              Scenario::SparseAscending, Scenario::SparseDescending}) {
    Array<int> keys;
    Array<int> queries;
    Array<int> mixedQueries;
    prepare(100, scenario, 1729, keys, queries, mixedQueries);
    ASSERT_EQ(keys.size(), 100u);
    ASSERT_EQ(queries.size(), keys.size());
    ASSERT_EQ(mixedQueries.size(), keys.size());
    if (scenario == Scenario::SparseAscending) EXPECT_TRUE(std::ranges::is_sorted(keys));
    if (scenario == Scenario::SparseDescending) {
      std::ranges::reverse(keys);
      EXPECT_TRUE(std::ranges::is_sorted(keys));
    }
    std::ranges::sort(keys);
    std::ranges::sort(queries);
    std::size_t hits = 0;
    for (std::size_t i = 0; i < keys.size(); ++i) {
      EXPECT_EQ(keys[i] % 2, 0);
      EXPECT_EQ(keys[i], queries[i]);
      if (i > 0) EXPECT_LT(keys[i - 1], keys[i]);
      hits += std::ranges::binary_search(keys, mixedQueries[i]);
    }
    EXPECT_EQ(hits, keys.size() / 2);
  }
}

TEST(DictionaryBenchmarks, CompareTreeAndHashTable) {
  std::cout << "\nint -> int; seed=1730+trial (прогрев: 1729); прогрев + 20 повторов на разных наборах\n"
               "Вставка включает рост; подготовка, проверки и уничтожение исключены\n"
               "Время: медиана в ms; порядок контейнеров чередуется\n"
               "Замеры последовательных фаз на прогретых данных; память не измеряется\n";
  const char* names[] = {"dense/random", "sparse/random", "sparse/ascending", "sparse/descending"};
  for (const auto scenario : {Scenario::DenseRandom, Scenario::SparseRandom,
                              Scenario::SparseAscending, Scenario::SparseDescending}) {
    std::cout << "\nScenario: " << names[static_cast<int>(scenario)] << '\n';
    std::cout << std::left << std::setw(8) << "N" << std::setw(18) << "Operation"
              << std::right << std::setw(12) << "Map, ms" << std::setw(16) << "HashTable, ms"
              << "  " << std::left << std::setw(12) << "Faster"
              << std::right << std::setw(10) << "Speedup" << '\n'
              << "----------------------------------------------------------------------------\n";
    for (const int count : {1000, 10000, 50000}) {
      Measurements tree[repetitions];
      Measurements table[repetitions];

      // Первый проход прогревает код, остальные используют новые воспроизводимые наборы
      for (int trial = -1; trial < repetitions; ++trial) {
        Array<int> keys;
        Array<int> queries;
        Array<int> mixedQueries;
        prepare(count, scenario, static_cast<std::uint32_t>(1730 + trial),
                keys, queries, mixedQueries);
        Measurements treeSample;
        Measurements tableSample;
        if (trial % 2 == 0) {
          runSample<Map<int, int>>(keys, queries, mixedQueries, treeSample);
          ASSERT_FALSE(HasFatalFailure());
          runSample<HashTable<int, int>>(keys, queries, mixedQueries, tableSample);
        } else {
          runSample<HashTable<int, int>>(keys, queries, mixedQueries, tableSample);
          ASSERT_FALSE(HasFatalFailure());
          runSample<Map<int, int>>(keys, queries, mixedQueries, treeSample);
        }
        ASSERT_FALSE(HasFatalFailure());
        if (trial >= 0) {
          tree[trial] = treeSample;
          table[trial] = tableSample;
        }
      }

      for (int operation = 0; operation < operationCount; ++operation) {
        const char* operations[] = {"insert", "at (hit)", "contains (miss)", "replace",
                                    "remove", "contains (hit)", "contains (50%)"};
        const double treeTime = summarize(tree, operation).median;
        const double tableTime = summarize(table, operation).median;
        const double fastest = std::min(treeTime, tableTime);
        std::cout << std::left << std::setw(8) << count << std::setw(18) << operations[operation]
                  << std::right << std::fixed << std::setprecision(3)
                  << std::setw(12) << treeTime << std::setw(16) << tableTime
                  << "  " << std::left << std::setw(12)
                  << (treeTime < tableTime ? "Map" : treeTime > tableTime ? "HashTable" : "equal")
                  << std::right << std::setw(10);
        if (fastest > 0) std::cout << std::max(treeTime, tableTime) / fastest;
        else std::cout << "n/a";
        std::cout << '\n';
      }
      std::cout << '\n';
    }
  }
}
