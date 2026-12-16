#include "benchforge/statistics.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Assertion failed: " + message);
    }
}

void expect_near(double actual, double expected, const std::string& message) {
    expect(std::abs(actual - expected) < 1e-12, message);
}

template <typename Function>
void expect_invalid(Function function, const std::string& message) {
    bool threw = false;
    try {
        function();
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, message);
}

void test_empty_measurements() {
    const std::vector<double> measurements;
    const auto summary = benchforge::calculate_statistics(measurements);
    expect(!summary.minimum && !summary.maximum && !summary.mean && !summary.median,
           "empty input should have no location statistics");
    expect(!summary.sample_variance && !summary.sample_standard_deviation,
           "empty input should have no sample dispersion statistics");
    expect(!summary.p90 && !summary.p95 && !summary.p99,
           "empty input should have no percentiles");
    expect(!benchforge::percentile(measurements, 90.0),
           "percentile of empty input should be undefined");
}

void test_single_measurement() {
    const auto summary = benchforge::calculate_statistics({7.25});
    expect(summary.minimum == 7.25 && summary.maximum == 7.25,
           "single measurement should be both minimum and maximum");
    expect(summary.mean == 7.25 && summary.median == 7.25,
           "single measurement should be both mean and median");
    expect(!summary.sample_variance && !summary.sample_standard_deviation,
           "sample variance and deviation require at least two measurements");
    expect(summary.p90 == 7.25 && summary.p95 == 7.25 && summary.p99 == 7.25,
           "single measurement percentiles should equal that measurement");
}

void test_even_measurements_and_percentiles() {
    const std::vector<double> input{4.0, 1.0, 3.0, 2.0};
    const auto original = input;
    const auto summary = benchforge::calculate_statistics(input);
    expect(input == original, "statistics should not modify input data");
    expect(summary.minimum == 1.0 && summary.maximum == 4.0,
           "minimum and maximum should be correct");
    expect(summary.mean == 2.5 && summary.median == 2.5,
           "even-sized mean and median should be correct");
    expect_near(*summary.sample_variance, 5.0 / 3.0, "sample variance should use n - 1");
    expect_near(*summary.sample_standard_deviation,
                std::sqrt(5.0 / 3.0),
                "sample standard deviation should be square root of variance");
    expect_near(*summary.p90, 3.7, "P90 should use linear interpolation");
    expect_near(*summary.p95, 3.85, "P95 should use linear interpolation");
    expect_near(*summary.p99, 3.97, "P99 should use linear interpolation");
    expect(benchforge::percentile(input, 0.0) == 1.0,
           "zero percentile should return the minimum");
    expect(benchforge::percentile(input, 100.0) == 4.0,
           "100th percentile should return the maximum");
}

void test_odd_and_identical_measurements() {
    const auto odd = benchforge::calculate_statistics({9.0, 1.0, 5.0, 3.0, 7.0});
    expect(odd.median == 5.0, "odd-sized median should be the middle value");
    expect(odd.sample_variance == 10.0, "odd-sized sample variance should be correct");
    expect_near(*odd.p90, 8.2, "odd-sized P90 should use linear interpolation");
    expect_near(*odd.p95, 8.6, "odd-sized P95 should use linear interpolation");
    expect_near(*odd.p99, 8.92, "odd-sized P99 should use linear interpolation");

    const auto identical = benchforge::calculate_statistics({4.0, 4.0, 4.0});
    expect(identical.sample_variance == 0.0 &&
               identical.sample_standard_deviation == 0.0,
           "identical measurements should have zero sample variance and deviation");
}

void test_invalid_values_and_percentiles() {
    expect_invalid(
        [] { benchforge::calculate_statistics({1.0, std::numeric_limits<double>::quiet_NaN()}); },
        "NaN measurement should be rejected");
    expect_invalid(
        [] { benchforge::calculate_statistics({std::numeric_limits<double>::infinity()}); },
        "infinite measurement should be rejected");
    expect_invalid([] { benchforge::percentile({1.0, 2.0}, -0.1); },
                   "negative percentile should be rejected");
    expect_invalid([] { benchforge::percentile({1.0, 2.0}, 100.1); },
                   "percentile above 100 should be rejected");
    expect_invalid(
        [] {
            benchforge::percentile(
                {1.0, 2.0}, std::numeric_limits<double>::quiet_NaN());
        },
        "non-finite percentile should be rejected");
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };
    const TestCase tests[] = {
        {"empty_measurements", test_empty_measurements},
        {"single_measurement", test_single_measurement},
        {"even_measurements_and_percentiles", test_even_measurements_and_percentiles},
        {"odd_and_identical_measurements", test_odd_and_identical_measurements},
        {"invalid_values_and_percentiles", test_invalid_values_and_percentiles},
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
