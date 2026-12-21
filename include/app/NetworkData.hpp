#pragma once

#include <cstdint>

#include "graph/WeightedGraph.hpp"
#include "lab2_files/DynamicArray.hpp"

namespace w_graphs {

using CableCost = std::int64_t;

struct Building {
    DynamicArray<char> name;
    int x = 0;
    int y = 0;
};

struct CableOption {
    VertexId first_v{};
    VertexId second_v{};
    CableCost cost{};
};

struct NetworkData {
    DynamicArray<Building> buildings;
    DynamicArray<CableOption> cableOptions;
};

using NetworkGraph = WeightedGraph<Building, CableCost>;

Building MakeBuilding(const char* name, int x, int y);
NetworkGraph BuildNetworkGraph(const NetworkData& data);
NetworkData MakeDemoNetworkData();

} // namespace w_graphs
