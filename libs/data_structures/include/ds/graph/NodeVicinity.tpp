#pragma once

#include "IGraph.h"

template<typename Vertex, typename Weight>
IGraph<Vertex, Weight>::NodeVicinity::ConstIterator::ConstIterator(const Neighbor* current) noexcept
    : current(current) {}

template<typename Vertex, typename Weight>
auto IGraph<Vertex, Weight>::NodeVicinity::ConstIterator::operator*() const noexcept -> const Neighbor& {
  return *current;
}

template<typename Vertex, typename Weight>
auto IGraph<Vertex, Weight>::NodeVicinity::ConstIterator::operator++() noexcept -> ConstIterator& {
  ++current;
  return *this;
}

template<typename Vertex, typename Weight>
auto IGraph<Vertex, Weight>::NodeVicinity::begin() const noexcept -> ConstIterator {
  return ConstIterator(entries.begin());
}

template<typename Vertex, typename Weight>
auto IGraph<Vertex, Weight>::NodeVicinity::end() const noexcept -> ConstIterator {
  return ConstIterator(entries.end());
}

template<typename Vertex, typename Weight>
std::size_t IGraph<Vertex, Weight>::NodeVicinity::size() const noexcept {
  return entries.size();
}

template<typename Vertex, typename Weight>
bool IGraph<Vertex, Weight>::NodeVicinity::empty() const noexcept {
  return size() == 0;
}

template<typename Vertex, typename Weight>
bool IGraph<Vertex, Weight>::NodeVicinity::contains(const Vertex& to) const {
  return findWeight(to) != nullptr;
}

template<typename Vertex, typename Weight>
const Weight* IGraph<Vertex, Weight>::NodeVicinity::findWeight(const Vertex& to) const {
  for (const auto& entry : entries) {
    if (entry.to == to) return &entry.weight;
  }
  return nullptr;
}

template<typename Vertex, typename Weight>
bool IGraph<Vertex, Weight>::NodeVicinity::insertOrAssign(const Vertex& to, const Weight& weight) {
  for (auto& entry : entries) {
    if (entry.to == to) {
      entry.weight = weight;
      return false;
    }
  }
  entries.push_back({to, weight});
  return true;
}
