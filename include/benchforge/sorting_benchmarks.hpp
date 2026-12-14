#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace benchforge {

/// Sorting algorithms exposed through the benchmark-facing dispatcher.
enum class SortingAlgorithm {
    Bubble,
    Insertion,
    Selection,
    Merge,
    Quick,
    Heap,
    StandardLibrary,
};

inline constexpr std::array<SortingAlgorithm, 7> kAllSortingAlgorithms = {
    SortingAlgorithm::Bubble,
    SortingAlgorithm::Insertion,
    SortingAlgorithm::Selection,
    SortingAlgorithm::Merge,
    SortingAlgorithm::Quick,
    SortingAlgorithm::Heap,
    SortingAlgorithm::StandardLibrary,
};

/// Converts an algorithm enum to its stable identifier.
std::string to_string(SortingAlgorithm algorithm);

/// Parses an algorithm identifier such as "quick" or "std_sort".
std::optional<SortingAlgorithm> parse_sorting_algorithm(const std::string& name);

/// Sorts values in ascending order using the selected algorithm.
/// StandardLibrary uses std::sort, with O(n log n) comparison complexity.
/// Throws std::invalid_argument for an unsupported enum value.
void run_sort(SortingAlgorithm algorithm, std::vector<int>& values);

} // namespace benchforge
