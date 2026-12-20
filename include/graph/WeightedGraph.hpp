#pragma once

#include <cstddef> // std::size_t.
#include <type_traits> // std::is_nothrow_move_assignable_v<>.

#include "lab2_files/DynamicArray.hpp"

namespace graphs { //TODO: заменить на w-graphs или что-то такое.
    
using VertexId = std::size_t; 
using EdgeId = std::size_t;

template <typename TVertex, typename TWeight> 
class WeightedGraph {
    static_assert(std::is_nothrow_move_assignable_v<TVertex>, 
                  "Vertex data must support non-throwing move assignment"); //TODO: уметь хорошо объяснять этот момент с проверкой DynamicArray
                  
    static_assert(std::is_nothrow_move_assignable_v<TWeight>,
                  "Edge weights must support non-throwing move assignment");
                  
public:
        struct Edge { 
            VertexId first_v{};
            VertexId second_v{}; 
            TWeight weight{};
        };
        
        WeightedGraph() = default;
        WeightedGraph(const WeightedGraph&) = default;
        WeightedGraph(WeightedGraph&&) noexcept = default;
        WeightedGraph& operator=(const WeightedGraph& other);
        WeightedGraph& operator=(WeightedGraph&& other) noexcept; 
        ~WeightedGraph() = default;
        
        VertexId AddVertex(TVertex value);
        EdgeId AddEdge(VertexId first, VertexId second, TWeight weight);
        
        std::size_t GetVertexCount() const;
        std::size_t GetEdgeCount() const; 
        
        const TVertex& GetVertex(VertexId id) const;
        const Edge& GetEdge(EdgeId id) const;
        const DynamicArray<EdgeId>& GetIncidentEdgeIds(VertexId id) const;
        VertexId GetOtherEndpoint(EdgeId edgeId, VertexId vertexId) const;
        
        
private:
    struct Vertex {
        TVertex value{};
        DynamicArray<EdgeId> incident_edges;
    };
    
    DynamicArray<Vertex> vertices_;
    DynamicArray<Edge> edges_;
};
    
} // namespace graphs

#include "WeightedGraph.tpp"
