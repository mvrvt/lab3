#include "app/NetworkPlanner.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>

#include "algorithms/Kruskal.hpp"
#include "algorithms/Prim.hpp"

namespace w_graphs {

NetworkPlan PlanNetwork(const NetworkGraph& graph, ForestAlgorithm algorithm) {
    NetworkPlan result;
    switch (algorithm) {
        case ForestAlgorithm::Prim:
            result.forest = FindMinimumSpanningForestPrim(graph);
            break;
        case ForestAlgorithm::Kruskal:
            result.forest = FindMinimumSpanningForestKruskal(graph);
            break;
        default:
            throw std::invalid_argument("Unknown spanning forest algorithm");
    }

    for (std::size_t i = 0; i < result.forest.selectedEdgeIds.GetCount(); ++i) {
        const EdgeId edgeId = result.forest.selectedEdgeIds[i];
        const CableCost cost = graph.GetEdge(edgeId).weight;
        if (cost < 0) {
            throw std::invalid_argument("A cable cost must be non-negative");
        }
        if (cost > std::numeric_limits<CableCost>::max() - result.totalCost) {
            throw std::overflow_error("The total cable cost is too large");
        }
        result.totalCost += cost;
    }

    result.connectivity = FindConnectedComponents(graph);
    return result;
}

} // namespace w_graphs
