#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>

#include "app/NetworkPlanner.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace w_graphs {

enum class EdgeOrder {
    Ascending,
    Descending,
    Shuffled
};

struct BenchmarkOptions {
    std::size_t repetitions = 5; // Число серий измерений.
    std::uint32_t shuffleSeed = 42;
};

struct BenchmarkRow {
    ForestAlgorithm algorithm = ForestAlgorithm::Prim;
    EdgeOrder edgeOrder = EdgeOrder::Ascending;
    std::size_t vertexCount = 0;
    std::size_t edgeCount = 0;
    std::size_t repetitions = 0;
    double medianMicroseconds = 0.0;
    std::size_t componentCount = 0;
    CableCost totalCost = 0;
};

DynamicArray<BenchmarkRow> CompareForestAlgorithms(
    const NetworkData& data, const BenchmarkOptions& options = {});

void SaveBenchmarkCsv(const std::filesystem::path& path,
                      const DynamicArray<BenchmarkRow>& rows);

} // namespace w_graphs
