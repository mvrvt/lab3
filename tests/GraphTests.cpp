#include <limits>
#include <stdexcept>
#include <utility>

#include <gtest/gtest.h>

#include "graph/WeightedGraph.hpp"

namespace w_graphs {
namespace {

TEST(WeightedGraph, StoresAnUndirectedEdgeInBothAdjacencyLists) {
    WeightedGraph<char, int> graph;
    const auto a = graph.AddVertex('A');
    const auto b = graph.AddVertex('B');
    const auto id = graph.AddEdge(a, b, 40);

    EXPECT_EQ(graph.GetVertexCount(), 2u);
    EXPECT_EQ(graph.GetEdgeCount(), 1u);
    EXPECT_EQ(graph.GetVertex(b), 'B');
    EXPECT_EQ(graph.GetEdge(id).first_v, a);
    EXPECT_EQ(graph.GetEdge(id).second_v, b);
    EXPECT_EQ(graph.GetEdge(id).weight, 40);
    ASSERT_EQ(graph.GetIncidentEdgeIds(a).GetCount(), 1u);
    ASSERT_EQ(graph.GetIncidentEdgeIds(b).GetCount(), 1u);
    EXPECT_EQ(graph.GetIncidentEdgeIds(a)[0], id);
    EXPECT_EQ(graph.GetIncidentEdgeIds(b)[0], id);
    EXPECT_EQ(graph.GetOtherEndpoint(id, a), b);
    EXPECT_EQ(graph.GetOtherEndpoint(id, b), a);
}

TEST(WeightedGraph, KeepsParallelEdgesDistinct) {
    WeightedGraph<int, int> graph;
    graph.AddVertex(0);
    graph.AddVertex(1);
    const auto first = graph.AddEdge(0, 1, 12);
    const auto second = graph.AddEdge(1, 0, 3);

    EXPECT_NE(first, second);
    EXPECT_EQ(graph.GetIncidentEdgeIds(0).GetCount(), 2u);
    EXPECT_EQ(graph.GetEdge(first).weight, 12);
    EXPECT_EQ(graph.GetEdge(second).weight, 3);
}

TEST(WeightedGraph, RejectsInvalidEdgesAndKeepsAdjacencyLists) {
    WeightedGraph<int, double> graph;
    graph.AddVertex(0);
    graph.AddVertex(1);
    graph.AddVertex(2);
    const auto edge = graph.AddEdge(0, 1, 8.5);

    EXPECT_THROW(graph.AddEdge(0, 0, 1.0), std::invalid_argument);
    EXPECT_THROW(graph.AddEdge(0, 3, 1.0), IndexOutOfRange);
    EXPECT_THROW(graph.AddEdge(0, 1, std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW(graph.GetOtherEndpoint(edge, 2), std::invalid_argument);
    EXPECT_EQ(graph.GetEdgeCount(), 1u);
    EXPECT_EQ(graph.GetIncidentEdgeIds(0).GetCount(), 1u);
    EXPECT_EQ(graph.GetIncidentEdgeIds(1).GetCount(), 1u);
    EXPECT_TRUE(graph.GetIncidentEdgeIds(2).IsEmpty());
}

TEST(WeightedGraph, CopiesVerticesAndAdjacencyListsIndependently) {
    WeightedGraph<char, int> original;
    original.AddVertex('A');
    original.AddVertex('B');
    WeightedGraph<char, int> copy;
    copy.AddVertex('X');
    copy = original;
    EXPECT_EQ(copy.GetVertexCount(), 2u);
    copy.AddEdge(0, 1, 4);

    EXPECT_EQ(original.GetEdgeCount(), 0u);
    EXPECT_TRUE(original.GetIncidentEdgeIds(0).IsEmpty());
    EXPECT_EQ(copy.GetOtherEndpoint(0, 0), 1u);
}

TEST(WeightedGraph, MoveAssignmentTransfersGraphAndAllowsSourceReuse) {
    WeightedGraph<char, int> source;
    source.AddVertex('A');
    source.AddVertex('B');
    source.AddEdge(0, 1, 4);
    WeightedGraph<char, int> target;
    target.AddVertex('X');

    EXPECT_EQ(&(target = std::move(source)), &target);
    EXPECT_EQ(target.GetVertexCount(), 2u);
    EXPECT_EQ(target.GetEdgeCount(), 1u);
    EXPECT_EQ(target.GetVertex(0), 'A');
    EXPECT_EQ(target.GetOtherEndpoint(0, 0), 1u);
    ASSERT_EQ(target.GetIncidentEdgeIds(1).GetCount(), 1u);
    EXPECT_EQ(target.GetIncidentEdgeIds(1)[0], 0u);
    EXPECT_EQ(source.GetVertexCount(), 0u);
    EXPECT_EQ(source.GetEdgeCount(), 0u);
    EXPECT_EQ(source.AddVertex('C'), 0u);
    EXPECT_EQ(target.GetVertex(0), 'A');
}

} // namespace
} // namespace w_graphs
