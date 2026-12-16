#include "app/NetworkGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <stdexcept>

#include "lab2_files/DynamicArray.hpp"

namespace lab3 {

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

NetworkData GenerateNetworkData(const NetworkGenerationOptions& options) {
    const std::size_t buildingCount = options.buildingCount;
    const std::size_t maximumCableCount = GetMaximumCableCount(buildingCount);
    if (options.cableCount > maximumCableCount) {
        throw std::invalid_argument("Too many cables for this number of buildings");
    }
    if (options.requireConnected &&
        (buildingCount == 0 || options.cableCount < buildingCount - 1)) {
        throw std::invalid_argument("A connected network needs at least V - 1 cables and one building");
    }

    NetworkData data;
    data.buildings.Reserve(buildingCount);
    data.cableOptions.Reserve(options.cableCount);
    DynamicArray<VertexId> order(buildingCount);
    constexpr double fullTurn = 6.283185307179586;
    constexpr int center = 300;
    constexpr int radius = 250;
    for (VertexId vertex = 0; vertex < buildingCount; ++vertex) {
        const double angle = fullTurn * (static_cast<double>(vertex) / buildingCount);
        const int x = center + static_cast<int>(std::lround(radius * std::cos(angle)));
        const int y = center + static_cast<int>(std::lround(radius * std::sin(angle)));
        char name[64];
        std::snprintf(name, sizeof(name), "Корпус %zu", vertex + 1);
        data.buildings.Append(MakeBuilding(name, x, y));
        order[vertex] = vertex;
    }

    std::mt19937 engine(options.seed);
    std::uniform_int_distribution<CableCost> cost(1'000, 100'000);
    std::size_t chainCableCount = 0;
    if (options.requireConnected) {
        std::shuffle(order.begin(), order.end(), engine);
        chainCableCount = buildingCount - 1;
        for (std::size_t i = 0; i < chainCableCount; ++i) {
            data.cableOptions.Append({order[i], order[i + 1], cost(engine)});
        }
    }

    std::size_t remainingPairs = maximumCableCount - chainCableCount;
    std::size_t remainingCables = options.cableCount - chainCableCount;
    for (std::size_t first = 0; first < buildingCount && remainingCables > 0; ++first) {
        for (std::size_t second = first + 1; second < buildingCount && remainingCables > 0; ++second) {
            if (options.requireConnected && second == first + 1) {
                continue;
            }

            // Из оставшихся пар нужно выбрать ровно remainingCables.
            std::uniform_int_distribution<std::size_t> pick(0, remainingPairs - 1);
            if (pick(engine) < remainingCables) {
                data.cableOptions.Append({order[first], order[second], cost(engine)});
                --remainingCables;
            }
            --remainingPairs;
        }
    }

    return data;
}

} // namespace lab3
