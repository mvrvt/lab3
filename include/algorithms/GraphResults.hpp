#pragma once

#include <cstddef>

#include "graph/WeightedGraph.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace graphs { //TODO: Мы типа дополняем namespace graphs?

struct SpanningForestResult {
    std::size_t componentCount = 0;
    DynamicArray<EdgeId> selectedEdgeIds;
};

} // namespace graphs
