#pragma once

#include "algorithms/GraphResults.hpp"
#include "graph/WeightedGraph.hpp"

namespace w_graphs {

template <typename TVertex, typename TWeight>
SpanningForestResult FindMinimumSpanningForestPrim(
    const WeightedGraph<TVertex, TWeight>& graph);

} // namespace w_graphs

#include "Prim.tpp"
