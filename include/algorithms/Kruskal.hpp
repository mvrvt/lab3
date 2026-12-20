#pragma once

#include "algorithms/GraphResults.hpp"
#include "graph/WeightedGraph.hpp"

namespace graphs {

template <typename TVertex, typename TWeight>
SpanningForestResult FindMinimumSpanningForestKruskal(
    const WeightedGraph<TVertex, TWeight>& graph);

} // namespace graphs

#include "Kruskal.tpp"
