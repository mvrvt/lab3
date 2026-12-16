#pragma once

#include <cstddef>

#include "graph/WeightedGraph.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace lab3 { //TODO: Мы типа дополняем namespace lab3? 

struct SpanningForestResult {
    std::size_t componentCount = 0;
    DynamicArray<EdgeId> selectedEdgeIds;
};

} // namespace lab3
