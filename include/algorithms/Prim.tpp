#include <cstddef>

#include "lab2_files/DynamicArray.hpp"

namespace graphs {

template <typename TVertex, typename TWeight>
SpanningForestResult FindMinimumSpanningForestPrim(
    const WeightedGraph<TVertex, TWeight>& graph) {
    const std::size_t vertexCount = graph.GetVertexCount();
    const VertexId noVertex = vertexCount;
    const EdgeId noEdge = graph.GetEdgeCount();

    SpanningForestResult result;
    if (vertexCount == 0) {
        return result;
    }
    result.selectedEdgeIds.Reserve(vertexCount - 1);
    DynamicArray<bool> inForest(vertexCount, false);
    DynamicArray<EdgeId> bestEdge(vertexCount, noEdge);

    for (VertexId start = 0; start < vertexCount; ++start) {
        if (inForest[start]) {
            continue;
        }

        ++result.componentCount;
        VertexId current = start;
        while (current != noVertex) {
            inForest[current] = true;
            if (bestEdge[current] != noEdge) {
                result.selectedEdgeIds.Append(bestEdge[current]);
            }

            const auto& incident_edges = graph.GetIncidentEdgeIds(current);
            for (std::size_t i = 0; i < incident_edges.GetCount(); ++i) {
                const EdgeId edgeId = incident_edges[i];
                const VertexId neighbor = graph.GetOtherEndpoint(edgeId, current);
                if (inForest[neighbor]) {
                    continue;
                }

                const EdgeId previousEdge = bestEdge[neighbor];
                if (previousEdge == noEdge ||
                    graph.GetEdge(edgeId).weight < graph.GetEdge(previousEdge).weight) {
                    bestEdge[neighbor] = edgeId;
                }
            }

            VertexId next = noVertex;
            for (VertexId candidate = 0; candidate < vertexCount; ++candidate) {
                const EdgeId candidateEdge = bestEdge[candidate];
                if (inForest[candidate] || candidateEdge == noEdge) {
                    continue;
                }
                if (next == noVertex ||
                    graph.GetEdge(candidateEdge).weight < graph.GetEdge(bestEdge[next]).weight) {
                    next = candidate;
                }
            }
            current = next;
        }
    }

    return result;
}

} // namespace graphs
