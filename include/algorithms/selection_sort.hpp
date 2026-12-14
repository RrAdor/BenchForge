#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace benchforge::algorithms {

/// Selection sort: O(n^2) time in all cases and O(1) extra space.
inline void selection_sort(std::vector<int>& values) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        std::size_t minimum = i;
        for (std::size_t j = i + 1; j < values.size(); ++j) {
            if (values[j] < values[minimum]) {
                minimum = j;
            }
        }
        if (minimum != i) {
            std::swap(values[i], values[minimum]);
        }
    }
}

} // namespace benchforge::algorithms
