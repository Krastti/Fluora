#include "ds/dict/Dict.h"

#include <gtest/gtest.h>
#include <string>
#include <type_traits>
#include <utility>

template<typename Dictionary>
class DictTest : public testing::Test {};

using Dictionaries = testing::Types<BinaryTree<int, std::string>,
                                  Dict<int, std::string>,
                                  RedBlackTree<int, std::string>,
                                  HashTable<int, std::string>>;
TYPED_TEST_SUITE(DictTest, Dictionaries);

TYPED_TEST(DictTest, SupportsCommonDictionaryOperations) {
  TypeParam dict;
  EXPECT_EQ(dict.size(), 0u);
  EXPECT_FALSE(dict.containsKey(1));
  dict.insert(1, "first");
  dict.insert(2, "second");
  dict.replace(1, "updated");
  const auto& view = dict;
  EXPECT_EQ(view.at(1), "updated");
  EXPECT_EQ(view.keys().size(), 2u);
  EXPECT_EQ(view.entries().size(), 2u);
  dict.at(2) = "changed";
  EXPECT_EQ(view.at(2), "changed");
  dict.remove(1);
  EXPECT_FALSE(dict.containsKey(1));
  EXPECT_EQ(dict.size(), 1u);
}

TYPED_TEST(DictTest, FindReturnsStoredValueAndNullForMissingKey) {
  TypeParam dict;
  const auto& view = dict;
  static_assert(std::is_same_v<decltype(dict.find(1)), std::string*>);
  static_assert(std::is_same_v<decltype(view.find(1)), const std::string*>);
  EXPECT_EQ(dict.find(1), nullptr);
  EXPECT_EQ(view.find(1), nullptr);

  dict.insert(1, "first");
  dict.insert(2, "second");
  auto* value = dict.find(1);
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value, &dict.at(1));
  EXPECT_EQ(view.find(1), value);
  *value = "changed";
  EXPECT_EQ(view.at(1), "changed");
  EXPECT_EQ(dict.find(3), nullptr);
  EXPECT_EQ(view.find(3), nullptr);
  dict.remove(1);
  EXPECT_EQ(dict.find(1), nullptr);
  EXPECT_EQ(view.find(1), nullptr);
}

TYPED_TEST(DictTest, ContainsSupportsConstLookupAndMatchesContainsKey) {
  TypeParam dict;
  const auto& view = dict;
  EXPECT_FALSE(view.contains(1));
  dict.insert(1, "first");
  dict.insert(1, "second");
  EXPECT_TRUE(view.contains(1));
  EXPECT_FALSE(view.contains(2));
  EXPECT_EQ(view.contains(1), view.containsKey(1));
  EXPECT_EQ(view.at(1), "first");
  dict.remove(1);
  EXPECT_FALSE(view.contains(1));
}
