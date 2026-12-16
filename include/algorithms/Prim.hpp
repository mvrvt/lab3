#pragma once

#include "algorithms/GraphResults.hpp"
#include "graph/WeightedGraph.hpp"

namespace lab3 {

template <typename TVertex, typename TWeight>
SpanningForestResult FindMinimumSpanningForestPrim(
    const WeightedGraph<TVertex, TWeight>& graph);

} // namespace lab3

#include "Prim.tpp"
