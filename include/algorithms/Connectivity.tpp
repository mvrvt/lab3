#include "lab2_files/LinkedList.hpp"

namespace w_graphs {

template <typename TVertex, typename TWeight>
ConnectivityResult FindConnectedComponents(const WeightedGraph<TVertex, TWeight>& graph) {
    const std::size_t vertexCount = graph.GetVertexCount();
    const std::size_t unassigned = vertexCount;

    ConnectivityResult result;
    result.componentByVertex = DynamicArray<std::size_t>(vertexCount, unassigned);
    result.visitOrder.Reserve(vertexCount);

    LinkedList<VertexId> queue;
    for (VertexId start = 0; start < vertexCount; ++start) {
        if (result.componentByVertex[start] != unassigned) {
            continue;
        }

        const std::size_t componentId = result.componentCount;
        ++result.componentCount;
        result.componentByVertex[start] = componentId;
        queue.Append(start);

        while (!queue.IsEmpty()) {
            const VertexId current_vertex = queue.GetFirst();
            queue.RemoveFirst();
            result.visitOrder.Append(current_vertex);

            const auto& incident_edges = graph.GetIncidentEdgeIds(current_vertex);
            for (std::size_t i = 0; i < incident_edges.GetCount(); ++i) {
                const EdgeId edgeId = incident_edges[i];
                const VertexId neighbor = graph.GetOtherEndpoint(edgeId, current_vertex);
                if (result.componentByVertex[neighbor] == unassigned) {
                    result.componentByVertex[neighbor] = componentId;
                    queue.Append(neighbor);
                }
            }
        }
    }

    return result;
}

} // namespace w_graphs
