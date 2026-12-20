#pragma once

#include <cstddef>

#include "lab2_files/DynamicArray.hpp"

namespace graphs {

class DisjointSet {
public:
    explicit DisjointSet(std::size_t count);

    std::size_t Find(std::size_t element);
    bool Union(std::size_t first, std::size_t second);

private:
    DynamicArray<std::size_t> parent_;
    DynamicArray<std::size_t> setSize_; 
};

} // namespace graphs //TODO: А где конкретно хранятся эти множества? 
