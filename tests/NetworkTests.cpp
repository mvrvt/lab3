#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

#include "app/NetworkGenerator.hpp"
#include "app/NetworkPlanner.hpp"

namespace lab3 {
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

} // namespace
} // namespace lab3
