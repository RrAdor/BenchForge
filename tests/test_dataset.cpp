#include "benchforge/dataset.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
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

void test_dataset_type_conversions() {
    expect(benchforge::kAllDatasetTypes.size() == 5, "expected 5 canonical dataset types");
    for (const benchforge::DatasetType type : benchforge::kAllDatasetTypes) {
        const std::string name = benchforge::to_string(type);
        expect(!name.empty() && name != "unknown", "to_string should return valid name");
        const auto parsed = benchforge::parse_dataset_type(name);
        expect(parsed.has_value() && *parsed == type,
               "parse_dataset_type should round-trip '" + name + "'");
    }

    expect(!benchforge::parse_dataset_type("").has_value(), "empty string should fail to parse");
    expect(!benchforge::parse_dataset_type("gaussian").has_value(),
           "unknown dataset type should fail to parse");
}

void test_empty_datasets_all_types() {
    for (const benchforge::DatasetType type : benchforge::kAllDatasetTypes) {
        const std::vector<int> data = benchforge::generate_dataset(type, 0, 42);
        expect(data.empty(),
               "empty dataset should have size 0 for type " + benchforge::to_string(type));
    }
}

void test_single_element_datasets_all_types() {
    for (const benchforge::DatasetType type : benchforge::kAllDatasetTypes) {
        const benchforge::DatasetSpec default_spec = {type, 1, 42};
        const std::vector<int> data = benchforge::generate_dataset(default_spec);
        expect(data.size() == 1,
               "size-1 dataset should have 1 element for type " + benchforge::to_string(type));
        expect(std::is_sorted(data.begin(), data.end()), "size-1 dataset is trivially sorted");

        if (type == benchforge::DatasetType::Random ||
            type == benchforge::DatasetType::DuplicateHeavy) {
            expect(data[0] >= default_spec.min_value && data[0] <= default_spec.max_value,
                   "size-1 random/duplicate value should lie within bounds");
        } else {
            expect(data[0] == 0, "size-1 sequential dataset should contain {0}");
        }
    }
}

void test_random_reproducibility_and_bounds() {
    const std::vector<int> run1 =
        benchforge::generate_dataset(benchforge::DatasetType::Random, 1000, 12345);
    const std::vector<int> run2 =
        benchforge::generate_dataset(benchforge::DatasetType::Random, 1000, 12345);
    const std::vector<int> other_seed =
        benchforge::generate_dataset(benchforge::DatasetType::Random, 1000, 54321);

    expect(run1.size() == 1000, "random dataset should match requested size");
    expect(run1 == run2, "same seed must generate identical random datasets");
    expect(run1 != other_seed, "different seeds should produce different random datasets");

    benchforge::DatasetSpec bounded;
    bounded.type = benchforge::DatasetType::Random;
    bounded.size = 500;
    bounded.seed = 77;
    bounded.min_value = -25;
    bounded.max_value = 25;
    const std::vector<int> bounded_data = benchforge::generate_dataset(bounded);
    bool has_negative = false;
    bool has_positive = false;
    for (int value : bounded_data) {
        expect(value >= -25 && value <= 25, "bounded random element out of range");
        has_negative = has_negative || (value < 0);
        has_positive = has_positive || (value > 0);
    }
    expect(has_negative && has_positive,
           "symmetric bounded random dataset should contain negative and positive numbers");

    benchforge::DatasetSpec collapsed = bounded;
    collapsed.size = 20;
    collapsed.min_value = -7;
    collapsed.max_value = -7;
    const std::vector<int> collapsed_data = benchforge::generate_dataset(collapsed);
    expect(collapsed_data == std::vector<int>(20, -7),
           "single-value range should produce constant vector");
}

void test_sorted_and_reverse_sorted() {
    const std::vector<int> sorted =
        benchforge::generate_dataset(benchforge::DatasetType::Sorted, 500, 1);
    const std::vector<int> reversed =
        benchforge::generate_dataset(benchforge::DatasetType::ReverseSorted, 500, 1);

    expect(sorted.size() == 500, "sorted dataset should match requested size");
    expect(reversed.size() == 500, "reverse dataset should match requested size");
    expect(std::is_sorted(sorted.begin(), sorted.end()), "sorted dataset must be non-decreasing");
    expect(sorted.front() == 0 && sorted.back() == 499, "sorted endpoints should be 0..499");

    expect(std::is_sorted(reversed.rbegin(), reversed.rend()),
           "reverse dataset must be non-increasing");
    expect(reversed.front() == 499 && reversed.back() == 0,
           "reverse endpoints should be 499..0");

    std::vector<int> reversed_copy = reversed;
    std::reverse(reversed_copy.begin(), reversed_copy.end());
    expect(reversed_copy == sorted, "reverse dataset must be the exact reverse of sorted");
}

void test_nearly_sorted_properties() {
    const std::size_t size = 1000;
    const std::vector<int> nearly1 =
        benchforge::generate_dataset(benchforge::DatasetType::NearlySorted, size, 99);
    const std::vector<int> nearly2 =
        benchforge::generate_dataset(benchforge::DatasetType::NearlySorted, size, 99);
    const std::vector<int> nearly_other =
        benchforge::generate_dataset(benchforge::DatasetType::NearlySorted, size, 100);

    expect(nearly1.size() == size, "nearly_sorted size mismatch");
    expect(nearly1 == nearly2, "nearly_sorted must be reproducible with same seed");
    expect(nearly1 != nearly_other, "nearly_sorted should vary with different seeds");
    expect(!std::is_sorted(nearly1.begin(), nearly1.end()),
           "nearly_sorted dataset of size 1000 should contain perturbations");

    std::size_t ordered_pairs = 0;
    for (std::size_t i = 1; i < nearly1.size(); ++i) {
        if (nearly1[i - 1] <= nearly1[i]) {
            ++ordered_pairs;
        }
    }
    expect(ordered_pairs > (size * 80) / 100,
           "nearly_sorted should preserve ordering on the vast majority of adjacent pairs");

    std::vector<int> sorted_copy = nearly1;
    std::sort(sorted_copy.begin(), sorted_copy.end());
    std::vector<int> expected(size);
    std::iota(expected.begin(), expected.end(), 0);
    expect(sorted_copy == expected, "nearly_sorted must remain an exact permutation of 0..n-1");

    const std::vector<int> size2 =
        benchforge::generate_dataset(benchforge::DatasetType::NearlySorted, 2, 42);
    expect(size2 == std::vector<int>({1, 0}),
           "size-2 nearly_sorted with positive perturbation_ratio should swap elements");

    benchforge::DatasetSpec zero_perturb;
    zero_perturb.type = benchforge::DatasetType::NearlySorted;
    zero_perturb.size = 50;
    zero_perturb.perturbation_ratio = 0.0;
    expect(benchforge::generate_dataset(zero_perturb) ==
               benchforge::generate_dataset(benchforge::DatasetType::Sorted, 50),
           "perturbation_ratio == 0.0 should yield an already sorted dataset");
}

void test_duplicate_heavy_properties() {
    benchforge::DatasetSpec spec;
    spec.type = benchforge::DatasetType::DuplicateHeavy;
    spec.size = 5000;
    spec.seed = 2026;
    spec.duplicate_cardinality = 8;

    const std::vector<int> data1 = benchforge::generate_dataset(spec);
    const std::vector<int> data2 = benchforge::generate_dataset(spec);
    spec.seed = 2027;
    const std::vector<int> data_other = benchforge::generate_dataset(spec);

    expect(data1.size() == 5000, "duplicate_heavy size mismatch");
    expect(data1 == data2, "duplicate_heavy must be reproducible with same seed");
    expect(data1 != data_other, "duplicate_heavy should vary with different seeds");

    const std::set<int> unique_values(data1.begin(), data1.end());
    expect(!unique_values.empty() && unique_values.size() <= 8,
           "duplicate_heavy unique value count should be bounded by duplicate_cardinality");
    for (int value : data1) {
        expect(value >= spec.min_value && value <= spec.max_value,
               "duplicate_heavy value out of configured bounds");
    }
}

void test_large_datasets_all_types() {
    constexpr std::size_t kLargeSize = 100000;
    for (const benchforge::DatasetType type : benchforge::kAllDatasetTypes) {
        const std::vector<int> data = benchforge::generate_dataset(type, kLargeSize, 42);
        expect(data.size() == kLargeSize,
               "large dataset size mismatch for " + benchforge::to_string(type));

        switch (type) {
        case benchforge::DatasetType::Random: {
            const std::vector<int> again = benchforge::generate_dataset(type, kLargeSize, 42);
            expect(data == again, "large random dataset should be reproducible");
            break;
        }
        case benchforge::DatasetType::Sorted:
            expect(std::is_sorted(data.begin(), data.end()), "large sorted dataset check failed");
            break;
        case benchforge::DatasetType::ReverseSorted:
            expect(std::is_sorted(data.rbegin(), data.rend()),
                   "large reverse dataset check failed");
            break;
        case benchforge::DatasetType::NearlySorted: {
            std::size_t ordered_pairs = 0;
            for (std::size_t i = 1; i < data.size(); ++i) {
                if (data[i - 1] <= data[i]) {
                    ++ordered_pairs;
                }
            }
            expect(ordered_pairs > (kLargeSize * 85) / 100,
                   "large nearly_sorted should keep >85% adjacent pairs ordered");
            break;
        }
        case benchforge::DatasetType::DuplicateHeavy: {
            const std::set<int> unique_values(data.begin(), data.end());
            expect(unique_values.size() <= 10,
                   "large duplicate_heavy should contain at most 10 unique values by default");
            break;
        }
        }
    }
}

void test_validation_and_error_handling() {
    auto expect_invalid = [](const benchforge::DatasetSpec& spec, const std::string& label) {
        const auto validation = benchforge::validate_dataset_spec(spec);
        expect(!validation.ok && !validation.error_message.empty(),
               label + " should fail validate_dataset_spec");
        bool threw = false;
        try {
            (void)benchforge::generate_dataset(spec);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        expect(threw, label + " should throw std::invalid_argument");
    };

    {
        benchforge::DatasetSpec bad;
        bad.min_value = 10;
        bad.max_value = 5;
        expect_invalid(bad, "min_value > max_value");
    }
    {
        benchforge::DatasetSpec bad;
        bad.duplicate_cardinality = 0;
        expect_invalid(bad, "duplicate_cardinality == 0");
    }
    {
        benchforge::DatasetSpec bad;
        bad.perturbation_ratio = -0.1;
        expect_invalid(bad, "negative perturbation_ratio");
    }
    {
        benchforge::DatasetSpec bad;
        bad.perturbation_ratio = 1.5;
        expect_invalid(bad, "perturbation_ratio > 1.0");
    }
    {
        benchforge::DatasetSpec bad;
        bad.perturbation_ratio = std::numeric_limits<double>::quiet_NaN();
        expect_invalid(bad, "NaN perturbation_ratio");
    }
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*fn)();
    };

    const TestCase tests[] = {
        {"test_dataset_type_conversions", test_dataset_type_conversions},
        {"test_empty_datasets_all_types", test_empty_datasets_all_types},
        {"test_single_element_datasets_all_types", test_single_element_datasets_all_types},
        {"test_random_reproducibility_and_bounds", test_random_reproducibility_and_bounds},
        {"test_sorted_and_reverse_sorted", test_sorted_and_reverse_sorted},
        {"test_nearly_sorted_properties", test_nearly_sorted_properties},
        {"test_duplicate_heavy_properties", test_duplicate_heavy_properties},
        {"test_large_datasets_all_types", test_large_datasets_all_types},
        {"test_validation_and_error_handling", test_validation_and_error_handling},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        try {
            test.fn();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& ex) {
            ++failures;
            std::cerr << "[FAIL] " << test.name << ": " << ex.what() << '\n';
        }
    }

    std::cout << "Ran " << (sizeof(tests) / sizeof(tests[0])) << " test(s), " << failures
              << " failure(s).\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
