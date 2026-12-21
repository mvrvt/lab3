#pragma once

#include "algorithms/Connectivity.hpp"
#include "algorithms/GraphResults.hpp"
#include "app/NetworkData.hpp"

namespace w_graphs {

enum class ForestAlgorithm {
    Prim,
    Kruskal
};

struct NetworkPlan {
    ConnectivityResult connectivity;
    SpanningForestResult forest;
    CableCost totalCost = 0;
};

NetworkPlan PlanNetwork(const NetworkGraph& graph, ForestAlgorithm algorithm);

} // namespace w_graphs
