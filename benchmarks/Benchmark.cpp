#include "Benchmark.hpp"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <locale>
#include <random>
#include <ratio>
#include <stdexcept>
#include <system_error>

#include "algorithms/Kruskal.hpp"
#include "algorithms/Prim.hpp"

namespace w_graphs {
namespace {

using ForestRunner = SpanningForestResult (*)(const NetworkGraph&);

NetworkGraph BuildBenchmarkGraph(const NetworkData& data, EdgeOrder order, std::uint32_t seed) {
    NetworkData orderedData = data;
    auto& cables = orderedData.cableOptions;
    if (cables.GetCount() > 1) {
        if (order == EdgeOrder::Shuffled) {
            std::mt19937 engine(seed);
            std::shuffle(cables.begin(), cables.end(), engine);
        } else {
            const bool ascending = order == EdgeOrder::Ascending;
            std::sort(cables.begin(), cables.end(), [ascending](const auto& left, const auto& right) {
                return ascending ? left.cost < right.cost : right.cost < left.cost;
            });
        }
    }
    return BuildNetworkGraph(orderedData);
}

double MeasureMicroseconds(const NetworkGraph& graph, ForestRunner run,
                           const SpanningForestResult& reference,
                           std::size_t calls) {
    const auto expectedComponents = reference.componentCount;
    const auto expectedEdges = reference.selectedEdgeIds.GetCount();
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < calls; ++i) {
        const auto result = run(graph);
        if (result.componentCount != expectedComponents ||
            result.selectedEdgeIds.GetCount() != expectedEdges) {
            throw std::logic_error("An algorithm returned a different forest size during timing");
        }
    }
    const auto finish = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double, std::micro>(finish - start).count();
    return elapsed / static_cast<double>(calls);
}

std::size_t ChooseBatchSize(const NetworkGraph& graph, ForestRunner run,
                            const SpanningForestResult& reference) {
    constexpr double minimumSampleMicroseconds = 10'000.0;
    constexpr std::size_t maximumCalls = 1u << 20;

    // Прогреваем алгоритм и подбираем число вызовов на одну серию замеров.
    std::size_t calls = 1;
    while (calls < maximumCalls &&
           MeasureMicroseconds(graph, run, reference, calls) * calls < minimumSampleMicroseconds) {
        calls *= 2;
    }
    return calls;
}

double Median(DynamicArray<double>& samples) {
    std::sort(samples.begin(), samples.end());
    const std::size_t count = samples.GetCount();
    const std::size_t middle = count / 2;
    if (count % 2 == 0) {
        return (samples[middle - 1] + samples[middle]) / 2.0;
    }
    return samples[middle];
}

const char* EdgeOrderName(EdgeOrder order) {
    switch (order) {
        case EdgeOrder::Ascending: return "ascending";
        case EdgeOrder::Descending: return "descending";
        case EdgeOrder::Shuffled: return "shuffled";
        default: throw std::invalid_argument("Unknown edge order");
    }
}

} // namespace

DynamicArray<BenchmarkRow> CompareForestAlgorithms(
    const NetworkData& data, const BenchmarkOptions& options) {
    if (options.repetitions == 0) {
        throw std::invalid_argument("Benchmark repetitions must be positive");
    }

    const EdgeOrder orders[] = {EdgeOrder::Ascending, EdgeOrder::Descending, EdgeOrder::Shuffled};
    const ForestRunner runPrim = FindMinimumSpanningForestPrim<Building, CableCost>;
    const ForestRunner runKruskal = FindMinimumSpanningForestKruskal<Building, CableCost>;
    DynamicArray<BenchmarkRow> rows;
    for (const EdgeOrder order : orders) {
        const NetworkGraph graph = BuildBenchmarkGraph(data, order, options.shuffleSeed);
        const auto prim = PlanNetwork(graph, ForestAlgorithm::Prim);
        const auto kruskal = PlanNetwork(graph, ForestAlgorithm::Kruskal);
        if (prim.totalCost != kruskal.totalCost ||
            prim.forest.componentCount != kruskal.forest.componentCount ||
            prim.forest.selectedEdgeIds.GetCount() != kruskal.forest.selectedEdgeIds.GetCount()) {
            throw std::logic_error("Prim and Kruskal produced different forest totals");
        }

        const auto primBatch = ChooseBatchSize(graph, runPrim, prim.forest);
        const auto kruskalBatch = ChooseBatchSize(graph, runKruskal, kruskal.forest);
        DynamicArray<double> primTimes(options.repetitions);
        DynamicArray<double> kruskalTimes(options.repetitions);
        for (std::size_t i = 0; i < options.repetitions; ++i) {
            if (i % 2 == 0) {
                primTimes[i] = MeasureMicroseconds(graph, runPrim, prim.forest, primBatch);
                kruskalTimes[i] = MeasureMicroseconds(graph, runKruskal, kruskal.forest, kruskalBatch);
            } else {
                kruskalTimes[i] = MeasureMicroseconds(graph, runKruskal, kruskal.forest, kruskalBatch);
                primTimes[i] = MeasureMicroseconds(graph, runPrim, prim.forest, primBatch);
            }
        }

        const auto vertices = graph.GetVertexCount();
        const auto edges = graph.GetEdgeCount();
        rows.Append({ForestAlgorithm::Prim, order, vertices, edges, options.repetitions,
                     Median(primTimes), prim.forest.componentCount, prim.totalCost});
        rows.Append({ForestAlgorithm::Kruskal, order, vertices, edges, options.repetitions,
                     Median(kruskalTimes), kruskal.forest.componentCount, kruskal.totalCost});
    }
    return rows;
}

void SaveBenchmarkCsv(const std::filesystem::path& path,
                      const DynamicArray<BenchmarkRow>& rows) {
    std::ofstream output(path);
    if (!output) {
        throw std::system_error(errno, std::generic_category(), "Cannot open the benchmark CSV file");
    }

    output.imbue(std::locale::classic());
    output << "algorithm,edge_order,vertices,edges,repetitions,median_us,components,total_cost_rub\n";
    output << std::fixed << std::setprecision(3);
    for (std::size_t i = 0; i < rows.GetCount(); ++i) {
        const auto& row = rows[i];
        const char* algorithm = row.algorithm == ForestAlgorithm::Prim ? "Prim" : "Kruskal";
        output << algorithm << ',' << EdgeOrderName(row.edgeOrder) << ','
               << row.vertexCount << ',' << row.edgeCount << ',' << row.repetitions << ','
               << row.medianMicroseconds << ',' << row.componentCount << ',' << row.totalCost << '\n';
    }

    output.close();
    if (!output) {
        throw std::runtime_error("Cannot write the benchmark CSV file");
    }
}

} // namespace w_graphs
