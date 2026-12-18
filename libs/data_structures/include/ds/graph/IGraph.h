#ifndef DATASTRUCTURES_IGRAPH_H
#define DATASTRUCTURES_IGRAPH_H

#include "ds/array/Array.h"
#include <cstddef>

// TODO Переписать хранение ребер по-человечески.
// TODO Использовать вместо Pair структуру Edge

template<typename Vertex, typename Weight>
class IGraph {
public:

  struct Edge {
    Vertex vertex;
    Weight weight;
  };

  virtual void addVertex(const Vertex& vertex) = 0;
  virtual void addEdge(const Vertex& from, const Vertex& to, const Weight& weight) = 0;

  [[nodiscard]] virtual bool containsVertex(const Vertex& vertex) const = 0;
  [[nodiscard]] virtual const Array<Edge>& neighbors(const Vertex& vertex) const = 0;
  [[nodiscard]] virtual Array<Vertex> vertices() const = 0;

  [[nodiscard]] virtual size_t vertexCount() const = 0;
  [[nodiscard]] virtual size_t edgeCount() const = 0;

  virtual ~IGraph() = default;
};

#endif // DATASTRUCTURES_IGRAPH_H
