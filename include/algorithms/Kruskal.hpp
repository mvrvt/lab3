#pragma once

#include "algorithms/GraphResults.hpp"
#include "graph/WeightedGraph.hpp"

namespace w_graphs {

template <typename TVertex, typename TWeight>
SpanningForestResult FindMinimumSpanningForestKruskal(
    const WeightedGraph<TVertex, TWeight>& graph);

} // namespace w_graphs

#include "Kruskal.tpp"
