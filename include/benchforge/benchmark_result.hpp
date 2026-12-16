#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace benchforge {

/// Timing data and metadata for one algorithm/dataset benchmark.
struct BenchmarkResult {
    std::string algorithm_name;
    std::string dataset_type;
    std::size_t dataset_size = 0;
    std::optional<std::uint64_t> random_seed;
    std::size_t warmup_runs = 0;
    std::size_t measured_runs = 0;
    std::vector<double> execution_times_microseconds;
    double minimum_time_microseconds = 0.0;
    double maximum_time_microseconds = 0.0;
    double average_time_microseconds = 0.0;
    double median_time_microseconds = 0.0;
    std::optional<double> sample_standard_deviation_microseconds;
    std::optional<double> sample_variance_microseconds_squared;
    std::optional<double> p90_time_microseconds;
    std::optional<double> p95_time_microseconds;
    std::optional<double> p99_time_microseconds;
};

} // namespace benchforge
