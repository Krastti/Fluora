#ifndef DATASTRUCTURES_IGRAPH_H
#define DATASTRUCTURES_IGRAPH_H

#include "ds/array/Array.h"
#include <cstddef>

template<typename Vertex, typename Weight>
class IGraph {
public:
  struct Edge {
    Vertex from;
    Vertex to;
    Weight weight;
  };

  class NodeVicinity {
  public:
    struct Neighbor {
      Vertex to;
      Weight weight;
    };

    class ConstIterator {
    public:
      explicit ConstIterator(const Neighbor* current) noexcept;

      [[nodiscard]] const Neighbor& operator*() const noexcept;
      ConstIterator& operator++() noexcept;
      bool operator==(const ConstIterator&) const noexcept = default;

    private:
      const Neighbor* current;
    };

    [[nodiscard]] ConstIterator begin() const noexcept;
    [[nodiscard]] ConstIterator end() const noexcept;

    [[nodiscard]] std::size_t size() const noexcept;

    [[nodiscard]] bool empty() const noexcept;

    [[nodiscard]] bool contains(const Vertex& to) const;

    // Возвращает указатель на вес или nullptr. Указатель заимствует память массива
    [[nodiscard]] const Weight* findWeight(const Vertex& to) const;

    // Возвращает true для новой дуги, false при обновлении веса
    bool insertOrAssign(const Vertex& to, const Weight& weight);

  private:
    Array<Neighbor> entries;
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

#include "NodeVicinity.tpp"

#endif // DATASTRUCTURES_IGRAPH_H
