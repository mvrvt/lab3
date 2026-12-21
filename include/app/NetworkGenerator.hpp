#pragma once

#include <cstddef>
#include <cstdint>

#include "app/NetworkData.hpp"

namespace w_graphs {
    
enum class GraphTopology { Random, Path, Cycle, Star, Complete };

struct NetworkGenerationOptions {
    std::size_t buildingCount = 0;
    std::size_t cableCount = 0;
    std::uint32_t seed = 0;
    bool requireConnected = false;
    GraphTopology topology = GraphTopology::Random;
};

std::size_t GetMaximumCableCount(std::size_t buildingCount);
std::size_t GetGeneratedCableCount(const NetworkGenerationOptions& options);
NetworkData GenerateNetworkData(const NetworkGenerationOptions& options);

} // namespace w_graphs
