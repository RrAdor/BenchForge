#include "benchforge/benchmark_runner.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace benchforge {

BenchmarkRunner::BenchmarkRunner(std::size_t warmup_runs, std::size_t measured_runs)
    : warmup_runs_(warmup_runs), measured_runs_(measured_runs) {
    if (measured_runs_ == 0) {
        throw std::invalid_argument(
            "Benchmark error: measured_runs must be greater than 0.");
    }
}

BenchmarkResult BenchmarkRunner::run(const std::string& algorithm_name,
                                    const SortingFunction& sort,
                                    const std::vector<int>& dataset,
                                    DatasetType dataset_type,
                                    std::optional<std::uint64_t> random_seed) const {
    if (algorithm_name.empty()) {
        throw std::invalid_argument("Benchmark error: algorithm_name must not be empty.");
    }
    if (!sort) {
        throw std::invalid_argument("Benchmark error: sorting callback must be callable.");
    }
    const std::string dataset_type_name = to_string(dataset_type);
    if (dataset_type_name == "unknown") {
        throw std::invalid_argument("Benchmark error: unsupported DatasetType.");
    }

    std::vector<int> expected = dataset;
    std::sort(expected.begin(), expected.end());

    BenchmarkResult result;
    result.algorithm_name = algorithm_name;
    result.dataset_type = dataset_type_name;
    result.dataset_size = dataset.size();
    result.random_seed = random_seed;
    result.warmup_runs = warmup_runs_;
    result.measured_runs = measured_runs_;
    result.execution_times_microseconds.reserve(measured_runs_);

    const auto execute = [&](bool measure) {
        std::vector<int> input = dataset;
        const auto start = std::chrono::steady_clock::now();
        sort(input);
        const auto finish = std::chrono::steady_clock::now();

        if (input != expected) {
            throw std::runtime_error("Benchmark error: sorting algorithm '" + algorithm_name +
                                     "' produced an incorrect result.");
        }

        if (measure) {
            const std::chrono::duration<double, std::micro> elapsed = finish - start;
            result.execution_times_microseconds.push_back(elapsed.count());
        }
    };

    for (std::size_t i = 0; i < warmup_runs_; ++i) {
        execute(false);
    }
    for (std::size_t i = 0; i < measured_runs_; ++i) {
        execute(true);
    }

    std::vector<double> sorted_times = result.execution_times_microseconds;
    std::sort(sorted_times.begin(), sorted_times.end());
    result.minimum_time_microseconds = sorted_times.front();
    result.maximum_time_microseconds = sorted_times.back();
    double total = 0.0;
    for (const double time : result.execution_times_microseconds) {
        total += time;
    }
    result.average_time_microseconds =
        total / static_cast<double>(result.execution_times_microseconds.size());
    const std::size_t middle = sorted_times.size() / 2;
    if (sorted_times.size() % 2 == 0) {
        result.median_time_microseconds =
            (sorted_times[middle - 1] + sorted_times[middle]) / 2.0;
    } else {
        result.median_time_microseconds = sorted_times[middle];
    }
    return result;
}

BenchmarkResult BenchmarkRunner::run(SortingAlgorithm algorithm,
                                    const std::vector<int>& dataset,
                                    DatasetType dataset_type,
                                    std::optional<std::uint64_t> random_seed) const {
    const std::string algorithm_name = to_string(algorithm);
    if (algorithm_name == "unknown") {
        throw std::invalid_argument("Benchmark error: unsupported SortingAlgorithm.");
    }
    return run(algorithm_name,
               [algorithm](std::vector<int>& values) { run_sort(algorithm, values); },
               dataset,
               dataset_type,
               random_seed);
}

BenchmarkResult BenchmarkRunner::run(SortingAlgorithm algorithm,
                                    const DatasetConfig& dataset_config) const {
    const std::vector<int> dataset = generate_dataset(dataset_config);
    return run(algorithm, dataset, dataset_config.type, dataset_config.seed);
}

} // namespace benchforge
