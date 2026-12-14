#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace benchforge::algorithms {
namespace detail {

inline void merge_sort_range(std::vector<int>& values,
                             std::vector<int>& buffer,
                             std::size_t begin,
                             std::size_t end) {
    if (end - begin < 2) {
        return;
    }

    const std::size_t middle = begin + (end - begin) / 2;
    merge_sort_range(values, buffer, begin, middle);
    merge_sort_range(values, buffer, middle, end);
    if (values[middle - 1] <= values[middle]) {
        return;
    }

    std::size_t left = begin;
    std::size_t right = middle;
    std::size_t output = begin;
    while (left < middle && right < end) {
        if (values[left] <= values[right]) {
            buffer[output++] = values[left++];
        } else {
            buffer[output++] = values[right++];
        }
    }
    while (left < middle) {
        buffer[output++] = values[left++];
    }
    while (right < end) {
        buffer[output++] = values[right++];
    }
    std::copy(buffer.begin() + static_cast<std::ptrdiff_t>(begin),
              buffer.begin() + static_cast<std::ptrdiff_t>(end),
              values.begin() + static_cast<std::ptrdiff_t>(begin));
}

} // namespace detail

/// Merge sort: O(n log n) time in all cases and O(n) auxiliary space.
inline void merge_sort(std::vector<int>& values) {
    if (values.size() < 2) {
        return;
    }
    std::vector<int> buffer(values.size());
    detail::merge_sort_range(values, buffer, 0, values.size());
}

} // namespace benchforge::algorithms
