#pragma once

#include <cstddef>

#include "graph/WeightedGraph.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace graphs {

struct ConnectivityResult {
    std::size_t componentCount = 0;
    DynamicArray<std::size_t> componentByVertex;
    DynamicArray<VertexId> visitOrder;
};

template <typename TVertex, typename TWeight>
ConnectivityResult FindConnectedComponents(const WeightedGraph<TVertex, TWeight>& graph);

} // namespace graphs

#include "Connectivity.tpp"
