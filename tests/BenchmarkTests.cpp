#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#include <gtest/gtest.h>

#include "Benchmark.hpp"

namespace w_graphs {
namespace {

TEST(Benchmark, ComparesBothAlgorithmsInAllThreeOrders) {
    const auto data = MakeDemoNetworkData();
    const auto rows = CompareForestAlgorithms(data, {2, 42});
    ASSERT_EQ(rows.GetCount(), 6u);
    const EdgeOrder orders[] = {EdgeOrder::Ascending, EdgeOrder::Descending, EdgeOrder::Shuffled};
    for (std::size_t i = 0; i < rows.GetCount(); ++i) {
        const auto& row = rows[i];
        EXPECT_EQ(row.algorithm, i % 2 == 0 ? ForestAlgorithm::Prim : ForestAlgorithm::Kruskal);
        EXPECT_EQ(row.edgeOrder, orders[i / 2]);
        EXPECT_EQ(row.vertexCount, 4u);
        EXPECT_EQ(row.edgeCount, 5u);
        EXPECT_EQ(row.repetitions, 2u);
        EXPECT_EQ(row.componentCount, 1u);
        EXPECT_EQ(row.totalCost, 120'000);
        EXPECT_TRUE(std::isfinite(row.medianMicroseconds));
        EXPECT_GE(row.medianMicroseconds, 0.0);
    }
}

TEST(Benchmark, RejectsZeroRepetitions) {
    EXPECT_THROW(CompareForestAlgorithms(MakeDemoNetworkData(), {0, 42}), std::invalid_argument);
}

TEST(Benchmark, MeasuresEmptyGraphWithBatchedTiming) {
    const auto rows = CompareForestAlgorithms(NetworkData{}, {1, 42});
    ASSERT_EQ(rows.GetCount(), 6u);
    for (const auto& row : rows) {
        EXPECT_EQ(row.vertexCount, 0u);
        EXPECT_EQ(row.edgeCount, 0u);
        EXPECT_EQ(row.componentCount, 0u);
        EXPECT_EQ(row.totalCost, 0);
        EXPECT_TRUE(std::isfinite(row.medianMicroseconds));
        EXPECT_GE(row.medianMicroseconds, 0.0);
    }
}

TEST(Benchmark, PreservesTheIsolatedBuildingInAllOrders) {
    auto data = MakeDemoNetworkData();
    data.cableOptions.RemoveLast();
    data.cableOptions.RemoveLast();
    const auto rows = CompareForestAlgorithms(data, {1, 42});
    ASSERT_EQ(rows.GetCount(), 6u);
    for (const auto& row : rows) {
        EXPECT_EQ(row.vertexCount, 4u);
        EXPECT_EQ(row.edgeCount, 3u);
        EXPECT_EQ(row.componentCount, 2u);
        EXPECT_EQ(row.totalCost, 60'000);
    }
}

TEST(Benchmark, ExportsHeadersAndDecimalMicroseconds) {
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    char filename[80];
    std::snprintf(filename, sizeof(filename), "lab3-test-benchmark-%lld.csv", static_cast<long long>(ticks));
    const auto path = std::filesystem::temp_directory_path() / filename;
    DynamicArray<BenchmarkRow> rows;
    rows.Append({ForestAlgorithm::Prim, EdgeOrder::Ascending, 4, 5, 2, 12.5, 1, 120'000});
    SaveBenchmarkCsv(path, rows);

    std::ifstream csv(path);
    char line[256]{};
    csv.getline(line, sizeof(line));
    EXPECT_STREQ(line, "algorithm,edge_order,vertices,edges,repetitions,median_us,components,total_cost_rub");
    csv.getline(line, sizeof(line));
    EXPECT_STREQ(line, "Prim,ascending,4,5,2,12.500,1,120000");
    csv.close();
    std::filesystem::remove(path);
}

} // namespace
} // namespace w_graphs
