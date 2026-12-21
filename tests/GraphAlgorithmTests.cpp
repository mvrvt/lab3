#include <gtest/gtest.h>

#include "algorithms/Connectivity.hpp"
#include "algorithms/DisjointSet.hpp"
#include "algorithms/Kruskal.hpp"
#include "algorithms/Prim.hpp"

namespace w_graphs {
namespace {

TEST(Connectivity, VisitsEachVertexOnceIncludingIsolatedVertices) {
    WeightedGraph<int, int> graph;
    for (int i = 0; i < 4; ++i) {
        graph.AddVertex(i);
    }
    graph.AddEdge(0, 2, 8);
    graph.AddEdge(0, 1, 4);
    graph.AddEdge(1, 2, 2);

    const auto result = FindConnectedComponents(graph);
    EXPECT_EQ(result.componentCount, 2u);
    ASSERT_EQ(result.visitOrder.GetCount(), 4u);
    EXPECT_EQ(result.visitOrder[0], 0u);
    EXPECT_EQ(result.visitOrder[1], 2u);
    EXPECT_EQ(result.visitOrder[2], 1u);
    EXPECT_EQ(result.visitOrder[3], 3u);
    EXPECT_EQ(result.componentByVertex[0], result.componentByVertex[2]);
    EXPECT_NE(result.componentByVertex[0], result.componentByVertex[3]);
}

TEST(DisjointSet, UnitesGroupsOnlyOnce) {
    DisjointSet sets(5);
    EXPECT_TRUE(sets.Union(0, 1));
    EXPECT_TRUE(sets.Union(2, 3));
    EXPECT_TRUE(sets.Union(1, 3));
    EXPECT_FALSE(sets.Union(0, 2));
    EXPECT_EQ(sets.Find(0), sets.Find(3));
    EXPECT_NE(sets.Find(3), sets.Find(4));
}

WeightedGraph<int, int> MakeForestExample() {
    WeightedGraph<int, int> graph;
    for (int i = 0; i < 6; ++i) {
        graph.AddVertex(i);
    }
    graph.AddEdge(0, 1, 9);
    graph.AddEdge(1, 0, -4);
    graph.AddEdge(1, 2, 3);
    graph.AddEdge(0, 2, 3);
    graph.AddEdge(3, 4, 2);
    return graph;
}

void CheckMinimumForest(const WeightedGraph<int, int>& graph, const SpanningForestResult& forest) {
    EXPECT_EQ(forest.componentCount, 3u);
    ASSERT_EQ(forest.selectedEdgeIds.GetCount(), 3u);
    DisjointSet sets(graph.GetVertexCount());
    int cost = 0;
    for (const auto edgeId : forest.selectedEdgeIds) {
        ASSERT_LT(edgeId, graph.GetEdgeCount());
        const auto& edge = graph.GetEdge(edgeId);
        EXPECT_TRUE(sets.Union(edge.first_v, edge.second_v));
        cost += edge.weight;
    }
    EXPECT_EQ(cost, 1);
    EXPECT_EQ(sets.Find(0), sets.Find(2));
    EXPECT_EQ(sets.Find(3), sets.Find(4));
    EXPECT_NE(sets.Find(4), sets.Find(5));
}

TEST(Prim, FindsAMinimumForestWithNegativeAndParallelWeights) {
    const auto graph = MakeForestExample();
    CheckMinimumForest(graph, FindMinimumSpanningForestPrim(graph));
}

TEST(Kruskal, FindsAMinimumForestWithNegativeAndParallelWeights) {
    const auto graph = MakeForestExample();
    CheckMinimumForest(graph, FindMinimumSpanningForestKruskal(graph));
}

TEST(GraphAlgorithms, AcceptAnEmptyGraph) {
    const WeightedGraph<int, int> graph;
    EXPECT_EQ(FindConnectedComponents(graph).componentCount, 0u);
    EXPECT_EQ(FindMinimumSpanningForestPrim(graph).componentCount, 0u);
    EXPECT_EQ(FindMinimumSpanningForestKruskal(graph).componentCount, 0u);
    EXPECT_TRUE(FindMinimumSpanningForestPrim(graph).selectedEdgeIds.IsEmpty());
    EXPECT_TRUE(FindMinimumSpanningForestKruskal(graph).selectedEdgeIds.IsEmpty());
}

} // namespace
} // namespace w_graphs
