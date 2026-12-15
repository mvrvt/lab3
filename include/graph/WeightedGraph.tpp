#include <cmath>
#include <stdexcept> //TODO: расписать что зачем
#include <utility>

namespace lab3 {

template <typename TVertex, class TWeight> //TODO: понять этот концепт copy-and-swap
WeightedGraph<TVertex, TWeight>& WeightedGraph<TVertex, TWeight>::operator=(WeightedGraph other) noexcept {
    vertices_.Swap(other.vertices_);
    edges_.Swap(other.edges_);
    return *this;
}

template <class TVertex, class TWeight>
VertexId WeightedGraph<TVertex, TWeight>::AddVertex(TVertex value) {
    const VertexId id = GetVertexCount();
    vertices_.Append(Vertex{std::move(value), {}}); //TODO: что значат все эти фигурные скобки и зачем они нужны? Они меня путают
    return id;
}

template <class TVertex, class TWeight>
EdgeId WeightedGraph<TVertex, TWeight>::AddEdge(VertexId first, VertexId second, TWeight weight) {
    auto& firstEdges = vertices_[first].incidentEdges;
    auto& secondEdges = vertices_[second].incidentEdges;
    if (first == second) 
        throw std::invalid_argument("A link must connect two distinct vertices"); //TODO: может быть тут использовать std::expected
    if constexpr(std::is_floating_point_v<TWeight>) {
        if (!std::isfinite(weight))
            throw std::invalid_argument("An edge weight must be finite");
    }
    
    const EdgeId id = GetEdgeCount();
    const std::size_t secondCount = secondEdges.GetCount();
    firstEdges.Append(id);
    try {
        secondEdges.Append(id);
        edges_.Append(Edge{first, second, std::move(weight)});
    } catch (...) {
        // Восстанавливаем списки смежности, если ребро не сохранилось.
        firstEdges.RemoveLast();
        if (secondEdges.GetCount() != secondCount) {
            secondEdges.RemoveLast();
        }
        throw;
    }
    return id;  
}

template <class TVertex, class TWeight>
std::size_t WeightedGraph<TVertex, TWeight>::GetVertexCount() const {
    return vertices_.GetCount();
}

template <class TVertex, class TWeight>
std::size_t WeightedGraph<TVertex, TWeight>::GetEdgeCount() const {
    return edges_.GetCount();
}

template <class TVertex, class TWeight>
const TVertex& WeightedGraph<TVertex, TWeight>::GetVertex(VertexId id) const {
    return vertices_[id].value;
}

template <class TVertex, class TWeight>
const typename WeightedGraph<TVertex, TWeight>::Edge&
WeightedGraph<TVertex, TWeight>::GetEdge(EdgeId id) const {
    return edges_[id];
}

template <class TVertex, class TWeight>
const DynamicArray<EdgeId>& WeightedGraph<TVertex, TWeight>::GetIncidentEdgeIds(VertexId id) const {
    return vertices_[id].incidentEdges;
}

template <class TVertex, class TWeight>
VertexId WeightedGraph<TVertex, TWeight>::GetOtherEndpoint(EdgeId edgeId, VertexId vertexId) const {
    const auto& edge = GetEdge(edgeId);
    if (edge.first_v == vertexId) {
        return edge.second_v;
    }
    if (edge.second_v == vertexId) {
        return edge.first_v;
    }
    throw std::invalid_argument("The vertex is not an endpoint of this edge");
}

} // namespace lab3
