#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace benchforge::algorithms {
namespace detail {

inline void sift_down(std::vector<int>& values, std::size_t root, std::size_t count) {
    while (root < count / 2) {
        const std::size_t left = root * 2 + 1;
        const std::size_t right = left + 1;
        std::size_t largest = root;
        if (values[left] > values[largest]) {
            largest = left;
        }
        if (right < count && values[right] > values[largest]) {
            largest = right;
        }
        if (largest == root) {
            return;
        }
        std::swap(values[root], values[largest]);
        root = largest;
    }
}

} // namespace detail

/// Heap sort: O(n log n) time in all cases and O(1) extra space.
inline void heap_sort(std::vector<int>& values) {
    for (std::size_t start = values.size() / 2; start > 0; --start) {
        detail::sift_down(values, start - 1, values.size());
    }
    for (std::size_t count = values.size(); count > 1; --count) {
        std::swap(values[0], values[count - 1]);
        detail::sift_down(values, 0, count - 1);
    }
}

} // namespace benchforge::algorithms
