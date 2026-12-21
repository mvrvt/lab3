#include <algorithm>
#include <cstddef>

#include "algorithms/DisjointSet.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace w_graphs {

template <typename TVertex, typename TWeight>
SpanningForestResult FindMinimumSpanningForestKruskal(
    const WeightedGraph<TVertex, TWeight>& graph) {
    const std::size_t vertexCount = graph.GetVertexCount();
    const std::size_t edgeCount = graph.GetEdgeCount();

    SpanningForestResult result;
    result.componentCount = vertexCount;
    if (edgeCount == 0) {
        return result;
    }

    DynamicArray<EdgeId> sortedEdgeIds(edgeCount);
    for (EdgeId edgeId = 0; edgeId < edgeCount; ++edgeId) {
        sortedEdgeIds[edgeId] = edgeId;
    }
    std::sort(sortedEdgeIds.begin(), sortedEdgeIds.end(),
              [&graph](EdgeId left, EdgeId right) {
                  return graph.GetEdge(left).weight < graph.GetEdge(right).weight;
              });

    DisjointSet groups(vertexCount);
    result.selectedEdgeIds.Reserve(std::min(vertexCount - 1, edgeCount));
    for (const EdgeId edgeId : sortedEdgeIds) {
        const auto& [firstVertex, secondVertex, weight] = graph.GetEdge(edgeId);
        if (groups.Union(firstVertex, secondVertex)) {
            result.selectedEdgeIds.Append(edgeId);
            --result.componentCount;
            if (result.componentCount == 1) {
                break;
            }
        }
    }

    return result;
}

} // namespace w_graphs
