#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace benchforge {

/// Configuration parameters governing benchmark execution and output.
struct BenchmarkConfig {
    std::size_t runs = 15;
    std::size_t warmup_runs = 2;
    std::uint64_t seed = 42;
    std::vector<std::size_t> dataset_sizes = {100, 1000, 5000, 10000};
    std::vector<std::string> dataset_types = {
        "random",
        "sorted",
        "reverse",
        "nearly_sorted",
        "duplicate_heavy",
    };
    std::string output_path = "results/benchmark_results.csv";
};

/// Result wrapper for configuration loading and validation operations.
struct ConfigResult {
    bool ok = false;
    BenchmarkConfig config;
    std::string error_message;
};

/// Returns the default BenchForge configuration.
BenchmarkConfig default_config();

/// Validates configuration invariants and returns a ConfigResult.
/// On failure, ConfigResult::ok is false and error_message explains the issue.
ConfigResult validate_config(const BenchmarkConfig& config);

/// Loads and validates a configuration from a JSON file on disk.
ConfigResult load_config_from_file(const std::string& file_path);

/// Formats a BenchmarkConfig into a human-readable multi-line summary.
std::string format_config(const BenchmarkConfig& config);

/// Returns true if the given dataset type name is supported.
bool is_supported_dataset_type(const std::string& dataset_type);

} // namespace benchforge
