#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

#include "app/NetworkGenerator.hpp"
#include "app/NetworkPlanner.hpp"

namespace w_graphs {
namespace {

TEST(NetworkPlanner, FindsTheSameDemoCostWithEitherAlgorithm) {
    const auto graph = BuildNetworkGraph(MakeDemoNetworkData());
    for (const auto algorithm : {ForestAlgorithm::Prim, ForestAlgorithm::Kruskal}) {
        const auto plan = PlanNetwork(graph, algorithm);
        EXPECT_EQ(plan.totalCost, 120'000);
        EXPECT_EQ(plan.connectivity.componentCount, 1u);
        EXPECT_EQ(plan.forest.selectedEdgeIds.GetCount(), 3u);
    }
}

TEST(NetworkPlanner, ReportsTheIsolatedBuildingInTheDemo) {
    auto data = MakeDemoNetworkData();
    data.cableOptions.RemoveLast();
    data.cableOptions.RemoveLast();

    const auto plan = PlanNetwork(BuildNetworkGraph(data), ForestAlgorithm::Kruskal);
    EXPECT_EQ(plan.totalCost, 60'000);
    EXPECT_EQ(plan.connectivity.componentCount, 2u);
    EXPECT_EQ(plan.forest.selectedEdgeIds.GetCount(), 2u);
    EXPECT_NE(plan.connectivity.componentByVertex[0], plan.connectivity.componentByVertex[3]);
}

TEST(NetworkData, RejectsNegativePricesAndUnknownBuildings) {
    auto data = MakeDemoNetworkData();
    data.cableOptions[0].cost = -1;
    EXPECT_THROW(BuildNetworkGraph(data), std::invalid_argument);
    data.cableOptions[0].cost = 40'000;
    data.cableOptions[0].second_v = data.buildings.GetCount();
    EXPECT_THROW(BuildNetworkGraph(data), IndexOutOfRange);
}

TEST(NetworkPlanner, RejectsAnOverflowingTotal) {
    auto data = MakeDemoNetworkData();
    data.cableOptions.Clear();
    data.cableOptions.Append({0, 1, std::numeric_limits<CableCost>::max()});
    data.cableOptions.Append({1, 2, 1});
    const auto graph = BuildNetworkGraph(data);
    EXPECT_THROW(PlanNetwork(graph, ForestAlgorithm::Prim), std::overflow_error);
    EXPECT_THROW(PlanNetwork(graph, ForestAlgorithm::Kruskal), std::overflow_error);
}

TEST(NetworkGenerator, RepeatsTheSameConnectedNetworkForTheSameSeed) {
    const NetworkGenerationOptions options{8, 13, 42, true};
    const auto first = GenerateNetworkData(options);
    const auto second = GenerateNetworkData(options);
    ASSERT_EQ(first.buildings.GetCount(), 8u);
    ASSERT_EQ(first.cableOptions.GetCount(), 13u);
    ASSERT_EQ(second.cableOptions.GetCount(), 13u);

    bool seen[8][8] = {};
    for (std::size_t i = 0; i < first.cableOptions.GetCount(); ++i) {
        const auto& a = first.cableOptions[i];
        const auto& b = second.cableOptions[i];
        ASSERT_LT(a.first_v, 8u);
        ASSERT_LT(a.second_v, 8u);
        EXPECT_NE(a.first_v, a.second_v);
        EXPECT_FALSE(seen[a.first_v][a.second_v]);
        seen[a.first_v][a.second_v] = true;
        seen[a.second_v][a.first_v] = true;
        EXPECT_EQ(a.first_v, b.first_v);
        EXPECT_EQ(a.second_v, b.second_v);
        EXPECT_EQ(a.cost, b.cost);
    }
    EXPECT_EQ(FindConnectedComponents(BuildNetworkGraph(first)).componentCount, 1u);
}

TEST(NetworkGenerator, RejectsImpossibleParameters) {
    EXPECT_EQ(GetMaximumCableCount(5), 10u);
    EXPECT_THROW(GenerateNetworkData({5, 11, 42, false}), std::invalid_argument);
    EXPECT_THROW(GenerateNetworkData({5, 3, 42, true}), std::invalid_argument);
}

TEST(NetworkGenerator, BuildsExactTopologyAtEverySupportedSmallSize) {
    for (const auto topology : {GraphTopology::Path, GraphTopology::Cycle,
                                GraphTopology::Star, GraphTopology::Complete}) {
        const std::size_t minimum = topology == GraphTopology::Cycle ? 3 : 1;
        for (std::size_t n = minimum; n <= 8; ++n) {
            const NetworkGenerationOptions options{n, 0, 42, false, topology};
            const auto data = GenerateNetworkData(options);
            ASSERT_EQ(data.buildings.GetCount(), n);
            bool seen[8][8] = {};
            for (std::size_t i = 0; i < data.cableOptions.GetCount(); ++i) {
                const auto& cable = data.cableOptions[i];
                ASSERT_LT(cable.first_v, n);
                ASSERT_LT(cable.second_v, n);
                ASSERT_NE(cable.first_v, cable.second_v);
                EXPECT_FALSE(seen[cable.first_v][cable.second_v]);
                seen[cable.first_v][cable.second_v] = true;
                seen[cable.second_v][cable.first_v] = true;
                EXPECT_GE(cable.cost, 1'000);
                EXPECT_LE(cable.cost, 100'000);
            }

            std::size_t expectedCount = 0;
            for (VertexId first = 0; first < n; ++first) {
                for (VertexId second = first + 1; second < n; ++second) {
                    bool expected = false;
                    switch (topology) {
                        case GraphTopology::Path:
                            expected = second == first + 1;
                            break;
                        case GraphTopology::Cycle:
                            expected = second == first + 1 || (first == 0 && second == n - 1);
                            break;
                        case GraphTopology::Star:
                            expected = first == 0;
                            break;
                        case GraphTopology::Complete:
                            expected = true;
                            break;
                        case GraphTopology::Random:
                            break;
                    }
                    EXPECT_EQ(seen[first][second], expected);
                    if (expected) {
                        ++expectedCount;
                    }
                }
            }
            EXPECT_EQ(data.cableOptions.GetCount(), expectedCount);
            EXPECT_EQ(GetGeneratedCableCount(options), expectedCount);
            EXPECT_EQ(FindConnectedComponents(BuildNetworkGraph(data)).componentCount, 1u);
        }
    }
}

TEST(NetworkGenerator, ValidatesSizesAndTopology) {
    for (const auto topology : {GraphTopology::Path, GraphTopology::Star, GraphTopology::Complete}) {
        EXPECT_THROW(GenerateNetworkData({0, 0, 42, false, topology}), std::invalid_argument);
    }
    for (std::size_t n = 0; n < 3; ++n) {
        EXPECT_THROW(GenerateNetworkData({n, 0, 42, false, GraphTopology::Cycle}), std::invalid_argument);
    }
    EXPECT_THROW(GenerateNetworkData({1, 0, 42, false, static_cast<GraphTopology>(99)}),
                 std::invalid_argument);
    EXPECT_THROW(GetGeneratedCableCount({std::numeric_limits<std::size_t>::max(), 0, 42, false,
                                        GraphTopology::Complete}), std::overflow_error);
    const auto empty = GenerateNetworkData({0, 0, 42, false});
    EXPECT_EQ(empty.buildings.GetCount(), 0u);
    EXPECT_EQ(empty.cableOptions.GetCount(), 0u);
}

TEST(NetworkGenerator, FixedTopologiesComputeCableCountAndRepeatWeights) {
    for (const auto topology : {GraphTopology::Path, GraphTopology::Cycle,
                                GraphTopology::Star, GraphTopology::Complete}) {
        const auto first = GenerateNetworkData({6, 0, 42, false, topology});
        const auto second = GenerateNetworkData({6, 999, 42, true, topology});
        ASSERT_EQ(first.cableOptions.GetCount(), second.cableOptions.GetCount());
        for (std::size_t i = 0; i < first.cableOptions.GetCount(); ++i) {
            const auto& a = first.cableOptions[i];
            const auto& b = second.cableOptions[i];
            EXPECT_EQ(a.first_v, b.first_v);
            EXPECT_EQ(a.second_v, b.second_v);
            EXPECT_EQ(a.cost, b.cost);
        }
    }
}

TEST(NetworkGenerator, GeneratedTopologiesWorkWithBothForestAlgorithms) {
    for (const auto topology : {GraphTopology::Path, GraphTopology::Cycle,
                                GraphTopology::Star, GraphTopology::Complete}) {
        const auto data = GenerateNetworkData({6, 0, 42, false, topology});
        const auto graph = BuildNetworkGraph(data);
        const auto prim = PlanNetwork(graph, ForestAlgorithm::Prim);
        const auto kruskal = PlanNetwork(graph, ForestAlgorithm::Kruskal);
        EXPECT_EQ(prim.forest.selectedEdgeIds.GetCount(), 5u);
        EXPECT_EQ(kruskal.forest.selectedEdgeIds.GetCount(), 5u);
        EXPECT_EQ(prim.forest.componentCount, 1u);
        EXPECT_EQ(kruskal.forest.componentCount, 1u);
        EXPECT_EQ(prim.totalCost, kruskal.totalCost);

        CableCost total = 0;
        CableCost maximum = 0;
        for (std::size_t i = 0; i < data.cableOptions.GetCount(); ++i) {
            const auto cost = data.cableOptions[i].cost;
            total += cost;
            if (cost > maximum) {
                maximum = cost;
            }
        }
        if (topology == GraphTopology::Path || topology == GraphTopology::Star) {
            EXPECT_EQ(prim.totalCost, total);
        } else if (topology == GraphTopology::Cycle) {
            EXPECT_EQ(prim.totalCost, total - maximum);
        }
    }
}

} // namespace
} // namespace w_graphs
