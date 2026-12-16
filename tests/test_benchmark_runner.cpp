#include "benchforge/benchmark_runner.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Assertion failed: " + message);
    }
}

template <typename Exception, typename Function>
void expect_throws(Function function, const std::string& message) {
    bool threw = false;
    try {
        function();
    } catch (const Exception&) {
        threw = true;
    }
    expect(threw, message);
}

void test_measured_runs_and_statistics() {
    benchforge::BenchmarkRunner runner(2, 5);
    std::size_t calls = 0;
    const std::vector<int> input{4, 1, 3, 1, 2};
    const auto result = runner.run(
        "test_sort",
        [&calls](std::vector<int>& values) {
            ++calls;
            std::sort(values.begin(), values.end());
        },
        input,
        benchforge::DatasetType::Random,
        123);

    expect(calls == 7, "callback should run for warm-ups and measured runs");
    expect(result.warmup_runs == 2, "warm-up count should be reported");
    expect(result.measured_runs == 5, "measured run count should be reported");
    expect(result.execution_times_microseconds.size() == 5,
           "only measured run durations should be retained");
    expect(result.algorithm_name == "test_sort", "algorithm name should be retained");
    expect(result.dataset_type == "random", "dataset type should be retained");
    expect(result.dataset_size == input.size(), "dataset size should be retained");
    expect(result.random_seed == 123, "random seed should be retained");

    for (const double time : result.execution_times_microseconds) {
        expect(time >= 0.0, "execution times should be non-negative");
    }
    expect(result.minimum_time_microseconds <= result.median_time_microseconds,
           "minimum should not exceed median");
    expect(result.median_time_microseconds <= result.maximum_time_microseconds,
           "median should not exceed maximum");
    expect(result.minimum_time_microseconds <= result.average_time_microseconds,
           "minimum should not exceed average");
    expect(result.average_time_microseconds <= result.maximum_time_microseconds,
           "average should not exceed maximum");
    expect(result.sample_variance_microseconds_squared.has_value() &&
               result.sample_standard_deviation_microseconds.has_value(),
           "runner should populate shared sample statistics");
    expect(result.p90_time_microseconds.has_value() &&
               result.p95_time_microseconds.has_value() &&
               result.p99_time_microseconds.has_value(),
           "runner should populate shared percentile statistics");

    std::vector<double> sorted_times = result.execution_times_microseconds;
    std::sort(sorted_times.begin(), sorted_times.end());
    double total = 0.0;
    for (const double time : result.execution_times_microseconds) {
        total += time;
    }
    expect(result.minimum_time_microseconds == sorted_times.front(),
           "minimum should match the raw measurements");
    expect(result.maximum_time_microseconds == sorted_times.back(),
           "maximum should match the raw measurements");
    expect(result.average_time_microseconds == total / sorted_times.size(),
           "average should use only the raw measured timings");
    expect(result.median_time_microseconds == sorted_times[2],
           "median should use only the raw measured timings");
}

void test_empty_and_single_element_datasets() {
    benchforge::BenchmarkRunner runner(0, 2);
    const auto empty = runner.run(benchforge::SortingAlgorithm::StandardLibrary,
                                  {},
                                  benchforge::DatasetType::Sorted);
    expect(empty.dataset_size == 0, "empty dataset should be benchmarked");

    const auto single = runner.run(benchforge::SortingAlgorithm::Quick,
                                   {42},
                                   benchforge::DatasetType::Random);
    expect(single.dataset_size == 1, "single-element dataset should be benchmarked");
    expect(!single.random_seed.has_value(), "seed may be absent for supplied datasets");
}

void test_registry_and_generated_dataset() {
    benchforge::DatasetConfig config;
    config.type = benchforge::DatasetType::ReverseSorted;
    config.size = 32;
    config.seed = 987;

    const auto result =
        benchforge::BenchmarkRunner(1, 3).run(benchforge::SortingAlgorithm::Heap, config);
    expect(result.algorithm_name == "heap", "registered algorithm name should be recorded");
    expect(result.dataset_type == "reverse", "generated dataset type should be recorded");
    expect(result.dataset_size == config.size, "generated dataset size should be recorded");
    expect(result.random_seed == config.seed, "generator seed should be recorded");
    expect(result.execution_times_microseconds.size() == 3,
           "generated dataset should produce requested repetitions");
}

void test_custom_algorithm_and_repeated_sizes() {
    benchforge::BenchmarkRunner runner(0, 1);
    const auto sort_descending = [](std::vector<int>& values) {
        std::sort(values.begin(), values.end());
    };

    const auto small =
        runner.run("custom", sort_descending, {3, 1}, benchforge::DatasetType::Random);
    const auto large = runner.run(
        "custom", sort_descending, {5, 4, 3, 2, 1}, benchforge::DatasetType::Sorted);
    expect(small.dataset_size == 2, "first invocation should retain its dataset size");
    expect(large.dataset_size == 5, "runner should support a different later dataset size");
    expect(small.execution_times_microseconds.size() == 1 &&
               large.execution_times_microseconds.size() == 1,
           "each invocation should return its own timings");
}

void test_invalid_inputs_and_incorrect_sort() {
    expect_throws<std::invalid_argument>(
        [] { benchforge::BenchmarkRunner(0, 0); },
        "zero measured runs should be rejected");

    const benchforge::BenchmarkRunner runner(0, 1);
    expect_throws<std::invalid_argument>(
        [&] {
            runner.run("empty", {}, {2, 1}, benchforge::DatasetType::Random);
        },
        "empty callback should be rejected");
    expect_throws<std::invalid_argument>(
        [&] {
            runner.run("", [](std::vector<int>&) {}, {}, benchforge::DatasetType::Sorted);
        },
        "empty algorithm name should be rejected");
    expect_throws<std::invalid_argument>(
        [&] {
            runner.run("invalid type",
                       [](std::vector<int>& values) { std::sort(values.begin(), values.end()); },
                       {},
                       static_cast<benchforge::DatasetType>(999));
        },
        "invalid dataset type should be rejected");
    expect_throws<std::invalid_argument>(
        [&] {
            runner.run(static_cast<benchforge::SortingAlgorithm>(999),
                       {},
                       benchforge::DatasetType::Sorted);
        },
        "invalid registered algorithm should be rejected");
    expect_throws<std::runtime_error>(
        [&] {
            runner.run("does_not_sort",
                       [](std::vector<int>&) {},
                       {2, 1},
                       benchforge::DatasetType::Random);
        },
        "incorrect sort output should be rejected");
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };
    const TestCase tests[] = {
        {"measured_runs_and_statistics", test_measured_runs_and_statistics},
        {"empty_and_single_element_datasets", test_empty_and_single_element_datasets},
        {"registry_and_generated_dataset", test_registry_and_generated_dataset},
        {"custom_algorithm_and_repeated_sizes", test_custom_algorithm_and_repeated_sizes},
        {"invalid_inputs_and_incorrect_sort", test_invalid_inputs_and_incorrect_sort},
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
