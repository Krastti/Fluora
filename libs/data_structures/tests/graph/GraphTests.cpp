#include "ds/graph/Graph.h"

#include <gtest/gtest.h>

TEST(NodeVicinityTests, EmptyVicinityHasNoNeighbors) {
  const IGraph<int, double>::NodeVicinity vicinity;

  EXPECT_TRUE(vicinity.empty());
  EXPECT_EQ(vicinity.size(), 0);
  EXPECT_EQ(vicinity.begin(), vicinity.end());
  EXPECT_FALSE(vicinity.contains(7));
  EXPECT_EQ(vicinity.findWeight(7), nullptr);
}

TEST(NodeVicinityTests, PreservesInsertionOrderWhenGrowingAndUpdating) {
  IGraph<int, double>::NodeVicinity vicinity;
  for (int to = 5; to > 0; --to) {
    ASSERT_TRUE(vicinity.insertOrAssign(to, to));
  }
  EXPECT_FALSE(vicinity.insertOrAssign(3, 10));
  EXPECT_EQ(vicinity.size(), 5);
  EXPECT_TRUE(vicinity.contains(3));
  ASSERT_NE(vicinity.findWeight(3), nullptr);
  EXPECT_DOUBLE_EQ(*vicinity.findWeight(3), 10);

  int expectedTo = 5;
  for (const auto& [to, weight] : vicinity) {
    EXPECT_EQ(to, expectedTo--);
    EXPECT_DOUBLE_EQ(weight, to == 3 ? 10 : to);
  }
  EXPECT_EQ(expectedTo, 0);
}

TEST(GraphTests, ReplacingDirectedEdgeKeepsTheEdgeCount) {
  DirectedGraph<int, double> graph;
  graph.addEdge(1, 2, 1);
  graph.addEdge(1, 2, 2);

  EXPECT_EQ(graph.edgeCount(), 1);
  const auto* weight = graph.neighbors(1).findWeight(2);
  ASSERT_NE(weight, nullptr);
  EXPECT_DOUBLE_EQ(*weight, 2);
  EXPECT_TRUE(graph.neighbors(2).empty());
}

TEST(GraphTests, UndirectedEdgeUpdatesBothDirectionsAndStoresLoopOnce) {
  UndirectedGraph<int, double> graph;
  graph.addEdge(1, 2, 1);
  graph.addEdge(2, 1, 2);
  graph.addEdge(1, 1, 3);

  EXPECT_EQ(graph.edgeCount(), 2);
  EXPECT_EQ(graph.neighbors(1).size(), 2);
  EXPECT_EQ(graph.neighbors(2).size(), 1);
  const auto* forward = graph.neighbors(1).findWeight(2);
  const auto* backward = graph.neighbors(2).findWeight(1);
  ASSERT_NE(forward, nullptr);
  ASSERT_NE(backward, nullptr);
  EXPECT_DOUBLE_EQ(*forward, 2);
  EXPECT_DOUBLE_EQ(*backward, 2);
}
