#include "Dict/Dict.h"

#include <gtest/gtest.h>
#include <string>

template<typename Dictionary>
class DictTest : public testing::Test {};

using Dictionaries = testing::Types<Dict<int, std::string>,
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
