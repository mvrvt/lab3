#pragma once

#include <cstddef>
#include <cstdint>

#include "app/NetworkData.hpp"

namespace lab3 {

struct NetworkGenerationOptions {
    std::size_t buildingCount = 0;
    std::size_t cableCount = 0;
    std::uint32_t seed = 0;
    bool requireConnected = false;
};

std::size_t GetMaximumCableCount(std::size_t buildingCount);
NetworkData GenerateNetworkData(const NetworkGenerationOptions& options);

} // namespace lab3
