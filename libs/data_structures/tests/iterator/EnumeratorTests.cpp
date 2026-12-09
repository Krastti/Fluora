#include "ds/iterator/Enumerator.h"

#include <gtest/gtest.h>

#include <stdexcept>

TEST(EnumeratorTests, FirstMoveSelectsFirstElement) {
  int values[] = {7, 11};
  Enumerator<int> enumerator(values, 2);

  ASSERT_TRUE(enumerator.moveNext());
  EXPECT_EQ(enumerator.current(), 7);
}

TEST(EnumeratorTests, EmptyBufferHasNoCurrentElement) {
  Enumerator<int> enumerator(nullptr, 0);

  EXPECT_FALSE(enumerator.moveNext());
  EXPECT_THROW(static_cast<void>(enumerator.current()), std::out_of_range);
}

TEST(EnumeratorTests, RejectsNullBufferWithNonzeroSize) {
  EXPECT_THROW(Enumerator<int>(nullptr, 1), std::invalid_argument);
}

TEST(EnumeratorTests, CallsAfterEndKeepReturningFalseAndCurrentThrows) {
  int value = 5;
  Enumerator<int> enumerator(&value, 1);

  ASSERT_TRUE(enumerator.moveNext());
  ASSERT_EQ(enumerator.current(), 5);
  EXPECT_FALSE(enumerator.moveNext());
  EXPECT_FALSE(enumerator.moveNext());
  EXPECT_THROW(static_cast<void>(enumerator.current()), std::out_of_range);
}
