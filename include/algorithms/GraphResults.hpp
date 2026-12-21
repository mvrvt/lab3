#pragma once

#include <cstddef>

#include "graph/WeightedGraph.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace w_graphs {

struct SpanningForestResult {
    std::size_t componentCount = 0;
    DynamicArray<EdgeId> selectedEdgeIds;
};

} // namespace w_graphs
