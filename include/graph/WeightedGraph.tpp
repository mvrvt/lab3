#include <cmath>
#include <stdexcept> //TODO: расписать что зачем
#include <utility>

namespace graphs {

template <typename TVertex, class TWeight> //TODO: понять этот концепт copy-and-swap
WeightedGraph<TVertex, TWeight>& WeightedGraph<TVertex, TWeight>::operator=(const WeightedGraph& other) {
    if (this != &other) {
        WeightedGraph copy(other);
        vertices_.Swap(copy.vertices_);
        edges_.Swap(copy.edges_);
    }
    return *this;
}

template <typename TVertex, class TWeight>
WeightedGraph<TVertex, TWeight>& WeightedGraph<TVertex, TWeight>::operator=(WeightedGraph&& other) noexcept {
    if (this != &other) {
        vertices_ = std::move(other.vertices_);
        edges_ = std::move(other.edges_);
    }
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
    auto& firstEdges = vertices_[first].incident_edges;
    auto& secondEdges = vertices_[second].incident_edges;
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
    return vertices_[id].incident_edges;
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

} // namespace graphs
