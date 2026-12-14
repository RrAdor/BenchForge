#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace benchforge::algorithms {
namespace detail {

inline int median_of_three(int first, int middle, int last) {
    if (first < middle) {
        if (middle < last) {
            return middle;
        }
        return first < last ? last : first;
    }
    if (first < last) {
        return first;
    }
    return middle < last ? last : middle;
}

inline void quick_sort_range(std::vector<int>& values, std::size_t begin, std::size_t end) {
    while (end - begin > 1) {
        const std::size_t middle = begin + (end - begin) / 2;
        const int pivot = median_of_three(values[begin], values[middle], values[end - 1]);
        std::size_t lower = begin;
        std::size_t current = begin;
        std::size_t upper = end;

        while (current < upper) {
            if (values[current] < pivot) {
                std::swap(values[lower++], values[current++]);
            } else if (values[current] > pivot) {
                std::swap(values[current], values[--upper]);
            } else {
                ++current;
            }
        }

        if (lower - begin < end - upper) {
            quick_sort_range(values, begin, lower);
            begin = upper;
        } else {
            quick_sort_range(values, upper, end);
            end = lower;
        }
    }
}

} // namespace detail

/// Three-way quicksort: O(n log n) average, O(n^2) worst time; O(log n) stack space.
/// Recursing only into the smaller partition bounds recursion depth even for bad pivots.
inline void quick_sort(std::vector<int>& values) {
    if (values.size() > 1) {
        detail::quick_sort_range(values, 0, values.size());
    }
}

} // namespace benchforge::algorithms
