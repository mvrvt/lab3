#include "app/NetworkData.hpp"

#include <cstddef>
#include <cstring>
#include <stdexcept>

namespace w_graphs {

Building MakeBuilding(const char* name, int x, int y) {
    if (name == nullptr || name[0] == '\0') {
        throw std::invalid_argument("A building must have a name");
    }
    return {DynamicArray<char>(name, std::strlen(name) + 1), x, y};
}

NetworkGraph BuildNetworkGraph(const NetworkData& data) {
    NetworkGraph graph;
    for (std::size_t i = 0; i < data.buildings.GetCount(); ++i) {
        const auto& building = data.buildings[i];
        if (building.name.GetCount() < 2 || building.name.GetFirst() == '\0' ||
            building.name.GetLast() != '\0') {
            throw std::invalid_argument("Invalid building name");
        }
        graph.AddVertex(building);
    }

    for (std::size_t i = 0; i < data.cableOptions.GetCount(); ++i) {
        const auto& cable = data.cableOptions[i];
        if (cable.cost < 0) {
            throw std::invalid_argument("A cable cost must be non-negative");
        }
        graph.AddEdge(cable.first_v, cable.second_v, cable.cost);
    }
    return graph;
}

NetworkData MakeDemoNetworkData() {
    NetworkData data;
    data.buildings.Append(MakeBuilding("A", 0, 0));
    data.buildings.Append(MakeBuilding("B", 160, 0));
    data.buildings.Append(MakeBuilding("C", 50, 120));
    data.buildings.Append(MakeBuilding("D", 220, 120));

    data.cableOptions.Append({0, 1, 40'000});
    data.cableOptions.Append({0, 2, 70'000});
    data.cableOptions.Append({1, 2, 20'000});
    data.cableOptions.Append({1, 3, 90'000});
    data.cableOptions.Append({2, 3, 60'000});
    return data;
}

} // namespace w_graphs
