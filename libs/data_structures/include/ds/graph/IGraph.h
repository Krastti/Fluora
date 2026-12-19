#ifndef DATASTRUCTURES_IGRAPH_H
#define DATASTRUCTURES_IGRAPH_H

#include "ds/array/Array.h"
#include "ds/trees/RedBlackTree.h"
#include <cstddef>
#include <stdexcept>

template<typename Vertex, typename Weight>
class IGraph {
public:
  struct Edge {
    Vertex from;
    Vertex to;
    Weight weight;
  };

  class NodeVicinity {
  private:
    Vertex center;
    Map<Vertex, Weight> adjacency;

  public:
    explicit NodeVicinity(const Vertex& center) : center(center) {}

    [[nodiscard]] auto begin() const noexcept {
      return adjacency.begin();
    }

    [[nodiscard]] auto end() const noexcept {
      return adjacency.end();
    }

    // Интерфейс множества
    [[nodiscard]] bool contains(const Vertex& vertex) const {
      return adjacency.containsKey(vertex);
    }

    [[nodiscard]] size_t size() const {
      return adjacency.size();
    }

    [[nodiscard]] bool empty() const {
      return size() == 0;
    }

    // Интерфейс словаря
    [[nodiscard]] const Weight& operator[](const Vertex& vertex) const {
      return adjacency.at(vertex);
    }

    void insert(const Vertex& vertex, const Weight& weight) {
      if (auto* current = adjacency.find(vertex)) {
        *current = weight;
      } else {
        adjacency.insert(vertex, weight);
      }
    }

    void insert(const Edge& edge) {
      if (edge.from != center) {
        throw std::invalid_argument("Дуга должна исходить из центра окрестности");
      }
      insert(edge.to, edge.weight);
    }

    void remove(const Vertex& vertex) {
      if (empty()) {
        throw std::out_of_range("Вершина отсутствует в окрестности");
      }
      adjacency.remove(vertex);
    }
  };

  virtual void addVertex(const Vertex& vertex) = 0;
  virtual void addEdge(const Vertex& from, const Vertex& to, const Weight& weight) = 0;

  [[nodiscard]] virtual bool containsVertex(const Vertex& vertex) const = 0;

  // Граф владеет окрестностью. Ссылка действительна до замены или уничтожения графа
  [[nodiscard]] virtual const NodeVicinity& neighbors(const Vertex& vertex) const = 0;
  [[nodiscard]] virtual Array<Vertex> vertices() const = 0;

  [[nodiscard]] virtual size_t vertexCount() const = 0;
  [[nodiscard]] virtual size_t edgeCount() const = 0;

  virtual ~IGraph() = default;
};

#endif // DATASTRUCTURES_IGRAPH_H
