#include "app/NetworkGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <stdexcept>

#include "lab2_files/DynamicArray.hpp"

namespace w_graphs {

std::size_t GetMaximumCableCount(std::size_t buildingCount) {
    if (buildingCount < 2) {
        return 0;
    }

    std::size_t firstFactor = buildingCount;
    std::size_t secondFactor = buildingCount - 1;
    if (firstFactor % 2 == 0) {
        firstFactor /= 2;
    } else {
        secondFactor /= 2;
    }
    if (firstFactor > std::numeric_limits<std::size_t>::max() / secondFactor) {
        throw std::overflow_error("Too many possible cable pairs");
    }
    return firstFactor * secondFactor;
}

std::size_t GetGeneratedCableCount(const NetworkGenerationOptions& options) {
    const std::size_t buildingCount = options.buildingCount;
    switch (options.topology) {
        case GraphTopology::Random:
            if (options.cableCount > GetMaximumCableCount(buildingCount)) {
                throw std::invalid_argument("Too many cables for this number of buildings");
            }
            if (options.requireConnected &&
                (buildingCount == 0 || options.cableCount < buildingCount - 1)) {
                throw std::invalid_argument("A connected network needs at least V - 1 cables and one building");
            }
            return options.cableCount;
        case GraphTopology::Path:
        case GraphTopology::Star:
        case GraphTopology::Complete:
            if (buildingCount == 0) {
                throw std::invalid_argument("The selected topology needs at least one building");
            }
            return options.topology == GraphTopology::Complete
                ? GetMaximumCableCount(buildingCount) : buildingCount - 1;
        case GraphTopology::Cycle:
            if (buildingCount < 3) {
                throw std::invalid_argument("A cycle needs at least three buildings");
            }
            return buildingCount;
    }
    throw std::invalid_argument("Unknown graph topology");
}

NetworkData GenerateNetworkData(const NetworkGenerationOptions& options) {
    const std::size_t buildingCount = options.buildingCount;
    const std::size_t cableCount = GetGeneratedCableCount(options);
    NetworkData data;
    data.buildings.Reserve(buildingCount);
    data.cableOptions.Reserve(cableCount);
    constexpr double fullTurn = 6.283185307179586;
    constexpr int center = 300;
    constexpr int radius = 250;
    for (VertexId vertex = 0; vertex < buildingCount; ++vertex) {
        int x = center;
        int y = center;
        if (options.topology == GraphTopology::Path) {
            if (buildingCount > 1) {
                x = center - radius + static_cast<int>(std::lround(
                    2.0 * radius * (static_cast<double>(vertex) / (buildingCount - 1))));
            }
        } else if (options.topology != GraphTopology::Star || vertex != 0) {
            const bool star = options.topology == GraphTopology::Star;
            const VertexId index = star ? vertex - 1 : vertex;
            const std::size_t count = star ? buildingCount - 1 : buildingCount;
            const double angle = fullTurn * (static_cast<double>(index) / count);
            x += static_cast<int>(std::lround(radius * std::cos(angle)));
            y += static_cast<int>(std::lround(radius * std::sin(angle)));
        }
        char name[64];
        std::snprintf(name, sizeof(name), "Корпус %zu", vertex + 1);
        data.buildings.Append(MakeBuilding(name, x, y));
    }

    std::mt19937 engine(options.seed);
    std::uniform_int_distribution<CableCost> cost(1'000, 100'000);
    const auto addCable = [&](VertexId first, VertexId second) {
        data.cableOptions.Append({first, second, cost(engine)});
    };

    switch (options.topology) {
        case GraphTopology::Path:
        case GraphTopology::Cycle:
            for (VertexId vertex = 1; vertex < buildingCount; ++vertex) {
                addCable(vertex - 1, vertex);
            }
            if (options.topology == GraphTopology::Cycle) {
                addCable(0, buildingCount - 1);
            }
            return data;
        case GraphTopology::Star:
            for (VertexId vertex = 1; vertex < buildingCount; ++vertex) {
                addCable(0, vertex);
            }
            return data;
        case GraphTopology::Complete:
            for (VertexId first = 0; first < buildingCount; ++first) {
                for (VertexId second = first + 1; second < buildingCount; ++second) {
                    addCable(first, second);
                }
            }
            return data;
        case GraphTopology::Random:
            break;
    }

    DynamicArray<VertexId> order(buildingCount);
    for (VertexId vertex = 0; vertex < buildingCount; ++vertex) {
        order[vertex] = vertex;
    }
    std::size_t chainCableCount = 0;
    if (options.requireConnected) {
        std::shuffle(order.begin(), order.end(), engine);
        chainCableCount = buildingCount - 1;
        for (std::size_t i = 0; i < chainCableCount; ++i) {
            addCable(order[i], order[i + 1]);
        }
    }

    std::size_t remainingPairs = GetMaximumCableCount(buildingCount) - chainCableCount;
    std::size_t remainingCables = cableCount - chainCableCount;
    for (std::size_t first = 0; first < buildingCount && remainingCables > 0; ++first) {
        for (std::size_t second = first + 1; second < buildingCount && remainingCables > 0; ++second) {
            if (options.requireConnected && second == first + 1) {
                continue;
            }

            // Из оставшихся пар нужно выбрать ровно remainingCables.
            std::uniform_int_distribution<std::size_t> pick(0, remainingPairs - 1);
            if (pick(engine) < remainingCables) {
                addCable(order[first], order[second]);
                --remainingCables;
            }
            --remainingPairs;
        }
    }

    return data;
}

} // namespace w_graphs
