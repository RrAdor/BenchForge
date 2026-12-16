#pragma once

#include "benchforge/benchmark_result.hpp"
#include "benchforge/dataset.hpp"
#include "benchforge/dataset_generator.hpp"
#include "benchforge/sorting_benchmarks.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace benchforge {

/// Runs sorting callbacks on identical inputs and records execution-time statistics.
class BenchmarkRunner {
public:
    using SortingFunction = std::function<void(std::vector<int>&)>;

    explicit BenchmarkRunner(std::size_t warmup_runs = 1,
                             std::size_t measured_runs = 5);

    /// Benchmarks a callback using a previously generated dataset.
    BenchmarkResult run(const std::string& algorithm_name,
                        const SortingFunction& sort,
                        const std::vector<int>& dataset,
                        DatasetType dataset_type,
                        std::optional<std::uint64_t> random_seed = std::nullopt) const;

    /// Benchmarks a registered algorithm using a previously generated dataset.
    BenchmarkResult run(SortingAlgorithm algorithm,
                        const std::vector<int>& dataset,
                        DatasetType dataset_type,
                        std::optional<std::uint64_t> random_seed = std::nullopt) const;

    /// Generates a dataset once, then benchmarks the registered algorithm.
    BenchmarkResult run(SortingAlgorithm algorithm,
                        const DatasetConfig& dataset_config) const;

private:
    std::size_t warmup_runs_;
    std::size_t measured_runs_;
};

} // namespace benchforge
