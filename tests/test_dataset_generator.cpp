#include "benchforge/dataset_generator.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Assertion failed: " + message);
    }
}

void expect_invalid(const benchforge::DatasetConfig& config, const std::string& label) {
    bool threw = false;
    try {
        (void)benchforge::generate_dataset(config);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, label + " should throw std::invalid_argument");
}

void test_random_dataset_and_seed_behavior() {
    benchforge::DatasetConfig config;
    config.size = 2000;
    config.seed = 42;
    config.min_value = -50;
    config.max_value = 75;
    const auto first = benchforge::generate_dataset(config);
    const auto repeated = benchforge::DatasetGenerator(config).generate();
    expect(first == repeated, "identical configuration and seed should reproduce values");
    expect(first.size() == config.size, "random dataset should match requested size");
    for (int value : first) {
        expect(value >= config.min_value && value <= config.max_value,
               "random value is outside configured bounds");
    }

    config.seed = 43;
    expect(first != benchforge::generate_dataset(config), "different seeds should vary output");
}

void test_ordered_dataset_types() {
    benchforge::DatasetConfig config;
    config.size = 100;
    config.type = benchforge::DatasetType::Sorted;
    const auto ascending = benchforge::generate_dataset(config);
    expect(std::is_sorted(ascending.begin(), ascending.end()), "sorted data should ascend");
    expect(ascending.front() == 0 && ascending.back() == 99,
           "sorted sequence should span 0 through size - 1");

    config.type = benchforge::DatasetType::ReverseSorted;
    const auto descending = benchforge::generate_dataset(config);
    expect(std::is_sorted(descending.rbegin(), descending.rend()),
           "reverse-sorted data should descend");
    expect(descending.front() == 99 && descending.back() == 0,
           "reverse-sorted sequence should span size - 1 through 0");
}

void test_nearly_sorted_dataset() {
    benchforge::DatasetConfig config;
    config.type = benchforge::DatasetType::NearlySorted;
    config.size = 1000;
    config.seed = 918;
    config.nearly_sorted_swap_percentage = 5.0;
    const auto first = benchforge::generate_dataset(config);
    const auto repeated = benchforge::generate_dataset(config);
    expect(first == repeated, "nearly-sorted values should be reproducible");
    expect(!std::is_sorted(first.begin(), first.end()), "positive swaps should perturb values");
    auto sorted_copy = first;
    std::sort(sorted_copy.begin(), sorted_copy.end());
    std::vector<int> expected(1000);
    for (std::size_t i = 0; i < expected.size(); ++i) {
        expected[i] = static_cast<int>(i);
    }
    expect(sorted_copy == expected, "nearly-sorted data should preserve all original values");

    config.nearly_sorted_swap_percentage = 0.0;
    const auto unmodified = benchforge::generate_dataset(config);
    expect(std::is_sorted(unmodified.begin(), unmodified.end()),
           "zero percent swaps should produce sorted data");
}

void test_duplicate_heavy_dataset() {
    benchforge::DatasetConfig config;
    config.type = benchforge::DatasetType::DuplicateHeavy;
    config.size = 5000;
    config.seed = 112;
    config.min_value = -20;
    config.max_value = 20;
    config.duplicate_cardinality = 6;
    const auto values = benchforge::generate_dataset(config);
    const std::set<int> unique_values(values.begin(), values.end());
    expect(values.size() == config.size, "duplicate-heavy size should match configuration");
    expect(!unique_values.empty() && unique_values.size() <= config.duplicate_cardinality,
           "duplicate-heavy values should come from a small pool");
    for (int value : values) {
        expect(value >= config.min_value && value <= config.max_value,
               "duplicate-heavy value is outside configured bounds");
    }
}

void test_empty_single_and_large_datasets() {
    benchforge::DatasetConfig config;
    config.size = 0;
    expect(benchforge::generate_dataset(config).empty(), "empty dataset should be supported");

    config.size = 1;
    config.min_value = -8;
    config.max_value = -8;
    expect(benchforge::generate_dataset(config) == std::vector<int>{-8},
           "one-element random dataset should honor its range");
    config.type = benchforge::DatasetType::NearlySorted;
    expect(benchforge::generate_dataset(config).size() == 1,
           "one-element nearly-sorted dataset should be supported");

    config.type = benchforge::DatasetType::Sorted;
    config.size = 100000;
    const auto large = benchforge::generate_dataset(config);
    expect(large.size() == config.size, "large dataset should match requested size");
    expect(std::is_sorted(large.begin(), large.end()), "large sorted data should be ordered");
}

void test_invalid_configurations() {
    benchforge::DatasetConfig config;
    config.min_value = 10;
    config.max_value = -10;
    expect_invalid(config, "invalid value range");

    config = {};
    config.type = benchforge::DatasetType::NearlySorted;
    config.nearly_sorted_swap_percentage = -0.1;
    expect_invalid(config, "negative swap percentage");
    config.nearly_sorted_swap_percentage = 100.1;
    expect_invalid(config, "swap percentage above 100");
    config.nearly_sorted_swap_percentage = std::numeric_limits<double>::infinity();
    expect_invalid(config, "non-finite swap percentage");

    config = {};
    config.type = benchforge::DatasetType::DuplicateHeavy;
    config.duplicate_cardinality = 0;
    expect_invalid(config, "empty duplicate pool");
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };
    const TestCase tests[] = {
        {"random_dataset_and_seed_behavior", test_random_dataset_and_seed_behavior},
        {"ordered_dataset_types", test_ordered_dataset_types},
        {"nearly_sorted_dataset", test_nearly_sorted_dataset},
        {"duplicate_heavy_dataset", test_duplicate_heavy_dataset},
        {"empty_single_and_large_datasets", test_empty_single_and_large_datasets},
        {"invalid_configurations", test_invalid_configurations},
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
