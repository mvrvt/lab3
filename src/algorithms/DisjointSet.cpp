#include "algorithms/DisjointSet.hpp"

#include <utility>

namespace w_graphs {

DisjointSet::DisjointSet(std::size_t count)
    : parent_(count), setSize_(count, 1) {
    for (std::size_t element = 0; element < count; ++element) {
        parent_[element] = element;
    }
}

std::size_t DisjointSet::Find(std::size_t element) {
    std::size_t root = element;
    while (parent_[root] != root) {
        root = parent_[root];
    }

    // Направляем элементы пройденного пути сразу к корню.
    while (element != root) {
        const std::size_t previousParent = parent_[element];
        parent_[element] = root;
        element = previousParent;
    }
    return root;
}

bool DisjointSet::Union(std::size_t first, std::size_t second) {
    std::size_t firstRoot = Find(first);
    std::size_t secondRoot = Find(second);
    if (firstRoot == secondRoot) {
        return false;
    }

    if (setSize_[firstRoot] < setSize_[secondRoot]) {
        std::swap(firstRoot, secondRoot);
    }
    parent_[secondRoot] = firstRoot;
    setSize_[firstRoot] += setSize_[secondRoot];
    return true;
}

} // namespace w_graphs
