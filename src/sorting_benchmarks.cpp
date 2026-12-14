#include "benchforge/sorting_benchmarks.hpp"

#include "algorithms/bubble_sort.hpp"
#include "algorithms/heap_sort.hpp"
#include "algorithms/insertion_sort.hpp"
#include "algorithms/merge_sort.hpp"
#include "algorithms/quick_sort.hpp"
#include "algorithms/selection_sort.hpp"

#include <algorithm>
#include <stdexcept>

namespace benchforge {

std::string to_string(SortingAlgorithm algorithm) {
    switch (algorithm) {
    case SortingAlgorithm::Bubble:
        return "bubble";
    case SortingAlgorithm::Insertion:
        return "insertion";
    case SortingAlgorithm::Selection:
        return "selection";
    case SortingAlgorithm::Merge:
        return "merge";
    case SortingAlgorithm::Quick:
        return "quick";
    case SortingAlgorithm::Heap:
        return "heap";
    case SortingAlgorithm::StandardLibrary:
        return "std_sort";
    }
    return "unknown";
}

std::optional<SortingAlgorithm> parse_sorting_algorithm(const std::string& name) {
    for (const SortingAlgorithm algorithm : kAllSortingAlgorithms) {
        if (to_string(algorithm) == name) {
            return algorithm;
        }
    }
    return std::nullopt;
}

void run_sort(SortingAlgorithm algorithm, std::vector<int>& values) {
    switch (algorithm) {
    case SortingAlgorithm::Bubble:
        algorithms::bubble_sort(values);
        return;
    case SortingAlgorithm::Insertion:
        algorithms::insertion_sort(values);
        return;
    case SortingAlgorithm::Selection:
        algorithms::selection_sort(values);
        return;
    case SortingAlgorithm::Merge:
        algorithms::merge_sort(values);
        return;
    case SortingAlgorithm::Quick:
        algorithms::quick_sort(values);
        return;
    case SortingAlgorithm::Heap:
        algorithms::heap_sort(values);
        return;
    case SortingAlgorithm::StandardLibrary:
        std::sort(values.begin(), values.end());
        return;
    }
    throw std::invalid_argument("Sorting error: unsupported SortingAlgorithm.");
}

} // namespace benchforge
