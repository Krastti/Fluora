#pragma once

template<typename Vertex, typename Weight>
void Graph<Vertex, Weight>::addVertex(const Vertex& vertex) {
  if (!storage.containsKey(vertex)) storage.insert(vertex, NodeVicinity(vertex));
}

template<typename Vertex, typename Weight>
bool Graph<Vertex, Weight>::upsertEdge(const Vertex& from, const Vertex& to, const Weight& weight) {
  auto& vicinity = storage.at(from);
  const size_t previousSize = vicinity.size();
  vicinity.insert(to, weight);
  return vicinity.size() != previousSize;
}

template<typename Vertex, typename Weight>
void UndirectedGraph<Vertex, Weight>::addEdge(const Vertex& from, const Vertex& to, const Weight& weight) {
  this->addVertex(from);
  this->addVertex(to);
  if (this->upsertEdge(from, to, weight)) ++this->edgesCount;
  if (from != to) this->upsertEdge(to, from, weight);
}

template<typename Vertex, typename Weight>
void DirectedGraph<Vertex, Weight>::addEdge(const Vertex& from, const Vertex& to, const Weight& weight) {
  this->addVertex(from);
  this->addVertex(to);
  if (this->upsertEdge(from, to, weight)) ++this->edgesCount;
}

template<typename Vertex, typename Weight>
bool Graph<Vertex, Weight>::containsVertex(const Vertex& vertex) const {
  return storage.containsKey(vertex);
}

template<typename Vertex, typename Weight>
const typename Graph<Vertex, Weight>::NodeVicinity&
Graph<Vertex, Weight>::neighbors(const Vertex& vertex) const {
  return storage.at(vertex);
}

template<typename Vertex, typename Weight>
Array<Vertex> Graph<Vertex, Weight>::vertices() const {
  return storage.keys();
}

template<typename Vertex, typename Weight>
size_t Graph<Vertex, Weight>::vertexCount() const {
  return storage.size();
}

template<typename Vertex, typename Weight>
size_t Graph<Vertex, Weight>::edgeCount() const {
  return edgesCount;
}
