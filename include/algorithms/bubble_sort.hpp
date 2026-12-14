#pragma once

#include <cstddef>
#include <vector>

namespace benchforge::algorithms {

/// Bubble sort: O(n^2) average/worst time, O(n) best time, O(1) extra space.
inline void bubble_sort(std::vector<int>& values) {
    for (std::size_t end = values.size(); end > 1; --end) {
        bool swapped = false;
        for (std::size_t i = 1; i < end; ++i) {
            if (values[i - 1] > values[i]) {
                const int temporary = values[i - 1];
                values[i - 1] = values[i];
                values[i] = temporary;
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

} // namespace benchforge::algorithms
