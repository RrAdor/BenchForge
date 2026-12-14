#pragma once

#include <cstddef>
#include <vector>

namespace benchforge::algorithms {

/// Insertion sort: O(n^2) average/worst time, O(n) best time, O(1) extra space.
inline void insertion_sort(std::vector<int>& values) {
    for (std::size_t i = 1; i < values.size(); ++i) {
        const int value = values[i];
        std::size_t position = i;
        while (position > 0 && values[position - 1] > value) {
            values[position] = values[position - 1];
            --position;
        }
        values[position] = value;
    }
}

} // namespace benchforge::algorithms
