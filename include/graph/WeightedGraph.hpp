#pragma once

#include <cstddef>
#include <type_traits>

#include "lab2_files/DynamicArray.hpp"

namespace lab3 { //TODO: всё-таки не понимаю зачем нам namespace, когда мы пишем свой класс-библиотеку
    
using VertexId = std::size_t;
using EdgeId = std::size_t;

template <typename TVertex, typename TWeight>
class WeightedGraph {
    static_assert(std::is_nothrow_move_assignable_v<TVertex>, 
                  "Vertex data must support non-throwing move assignment"); //TODO: уметь хорошо объяснять этот момент с проверкой DynamicArray
                  
    static_assert(std::is_nothrow_move_assignable_v<TWeight>,
                  "Edge weights must support non-throwing move assignment");
                  
public:
        struct Edge { //TODO: Почему ребро в паблике, а вершина в прайвате?
            VertexId first_v{}; //TODO: Если это value initialization, то почему он {}, а не ()?
            VertexId second_v{}; 
            TWeight weight{};
        };
        
        WeightedGraph() = default;
        WeightedGraph(const WeightedGraph&) = default;
        WeightedGraph(WeightedGraph&&) noexcept = default;
        WeightedGraph& operator=(WeightedGraph other) noexcept; //TODO: уметь объяснить почему тут одновременно задаётся и оператор присвавания копированием и о.п. перемещением.
        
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
        DynamicArray<EdgeId> incidentEdges;
    };
    
    DynamicArray<Vertex> vertices_;
    DynamicArray<Edge> edges_;
};
    
} // namespace lab3
//TODO: Зачем делать namespace? Для чего вообще обычно делают namespace? И какой цели используя его здесь мы придерживаемся?

#include "WeightedGraph.tpp"
