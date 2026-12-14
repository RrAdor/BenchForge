#include "benchforge/dataset_generator.hpp"
#include "benchforge/sorting_benchmarks.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct AlgorithmCase {
    benchforge::SortingAlgorithm algorithm;
    const char* name;
};

constexpr AlgorithmCase kAlgorithms[] = {
    {benchforge::SortingAlgorithm::Bubble, "bubble"},
    {benchforge::SortingAlgorithm::Insertion, "insertion"},
    {benchforge::SortingAlgorithm::Selection, "selection"},
    {benchforge::SortingAlgorithm::Merge, "merge"},
    {benchforge::SortingAlgorithm::Quick, "quick"},
    {benchforge::SortingAlgorithm::Heap, "heap"},
    {benchforge::SortingAlgorithm::StandardLibrary, "std_sort"},
};

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Assertion failed: " + message);
    }
}

void verify_all_sorts(const std::vector<int>& input, const std::string& label) {
    std::vector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    for (const AlgorithmCase& test : kAlgorithms) {
        std::vector<int> actual = input;
        benchforge::run_sort(test.algorithm, actual);
        expect(actual == expected, label + " failed for " + test.name);
    }
}

void test_edge_cases() {
    verify_all_sorts({}, "empty input");
    verify_all_sorts({7}, "single element");
    verify_all_sorts({2, -1}, "two elements");
    verify_all_sorts({-5, -2, 0, 3, 9}, "already sorted");
    verify_all_sorts({9, 3, 0, -2, -5}, "reverse sorted");
    verify_all_sorts({4, 1, 4, 1, 4, 1}, "duplicate values");
    verify_all_sorts({-100, 8, 0, -3, 17, -1000, 2}, "negative and positive values");
    verify_all_sorts(std::vector<int>(100, 42), "all identical values");
}

void test_phase_two_dataset_types() {
    for (const benchforge::DatasetType type : benchforge::kAllDatasetTypes) {
        benchforge::DatasetConfig config;
        config.type = type;
        config.size = 128;
        config.seed = 2026;
        config.min_value = -100;
        config.max_value = 100;
        verify_all_sorts(benchforge::generate_dataset(config),
                         "Phase 2 dataset " + benchforge::to_string(type));
    }
}

void test_large_random_input() {
    benchforge::DatasetConfig config;
    config.type = benchforge::DatasetType::Random;
    config.size = 2048;
    config.seed = 73;
    const std::vector<int> input = benchforge::generate_dataset(config);
    verify_all_sorts(input, "large random input");
}

void test_large_input_for_n_log_n_algorithms() {
    benchforge::DatasetConfig config;
    config.type = benchforge::DatasetType::Random;
    config.size = 100000;
    config.seed = 912;
    const std::vector<int> input = benchforge::generate_dataset(config);
    std::vector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    const benchforge::SortingAlgorithm efficient_algorithms[] = {
        benchforge::SortingAlgorithm::Merge,
        benchforge::SortingAlgorithm::Quick,
        benchforge::SortingAlgorithm::Heap,
        benchforge::SortingAlgorithm::StandardLibrary,
    };
    for (const benchforge::SortingAlgorithm algorithm : efficient_algorithms) {
        std::vector<int> actual = input;
        benchforge::run_sort(algorithm, actual);
        expect(actual == expected,
               "large random input failed for " + benchforge::to_string(algorithm));
    }
}

void test_registry_and_invalid_algorithm() {
    expect(benchforge::kAllSortingAlgorithms.size() == 7,
           "registry should contain all seven sorting algorithms");
    for (const benchforge::SortingAlgorithm algorithm : benchforge::kAllSortingAlgorithms) {
        const std::string name = benchforge::to_string(algorithm);
        const auto parsed = benchforge::parse_sorting_algorithm(name);
        expect(parsed.has_value() && *parsed == algorithm,
               "algorithm name should round-trip through registry");
    }
    expect(!benchforge::parse_sorting_algorithm("unknown").has_value(),
           "unknown algorithm name should not parse");

    bool threw = false;
    try {
        std::vector<int> values{2, 1};
        benchforge::run_sort(static_cast<benchforge::SortingAlgorithm>(999), values);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, "invalid algorithm enum should throw std::invalid_argument");
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };
    const TestCase tests[] = {
        {"edge_cases", test_edge_cases},
        {"phase_two_dataset_types", test_phase_two_dataset_types},
        {"large_random_input", test_large_random_input},
        {"large_input_for_n_log_n_algorithms", test_large_input_for_n_log_n_algorithms},
        {"registry_and_invalid_algorithm", test_registry_and_invalid_algorithm},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        try {
            test.run();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
        }
    }
    std::cout << "Ran " << (sizeof(tests) / sizeof(tests[0])) << " test(s), " << failures
              << " failure(s).\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
