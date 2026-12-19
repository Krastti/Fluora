#ifndef DATASTRUCTURES_GRAPH_H
#define DATASTRUCTURES_GRAPH_H

#include "ds/graph/IGraph.h"
#include "ds/trees/RedBlackTree.h"

template<typename Vertex, typename Weight>
class Graph : public IGraph<Vertex, Weight> {
public:
  using Edge = IGraph<Vertex, Weight>::Edge;
  using NodeVicinity = IGraph<Vertex, Weight>::NodeVicinity;

protected:
  Map<Vertex, NodeVicinity> storage;
  size_t edgesCount = 0;

  // Вставка записи о ребре или обновление веса. Возвращает true при вставке.
  bool upsertEdge(const Vertex& from, const Vertex& to, const Weight& weight);

public:
  // Добавление вершины, если её ещё нет в графе
  void addVertex(const Vertex& vertex) override;

  // Проверка наличия вершины
  [[nodiscard]] bool containsVertex(const Vertex& vertex) const override;

  // Окрестность вершины по исходящим дугам
  [[nodiscard]] const NodeVicinity& neighbors(const Vertex& vertex) const override;

  // Список всех вершин
  [[nodiscard]] Array<Vertex> vertices() const override;

  // Количество вершин
  [[nodiscard]] size_t vertexCount() const override;

  // Количество рёбер графа
  [[nodiscard]] size_t edgeCount() const override;
};

template<typename Vertex, typename Weight>
class UndirectedGraph final : public Graph<Vertex, Weight> {
public:
  // Добавление ребра в обоих направлениях. Петля записывается один раз.
  void addEdge(const Vertex& from, const Vertex& to, const Weight& weight) override;
};

template<typename Vertex, typename Weight>
class DirectedGraph final : public Graph<Vertex, Weight> {
public:
  // Добавление ребра от from к to
  void addEdge(const Vertex& from, const Vertex& to, const Weight& weight) override;
};

#include "Graph.tpp"

#endif // DATASTRUCTURES_GRAPH_H
