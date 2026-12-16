#pragma once

#include "benchforge/benchmark_result.hpp"

#include <filesystem>
#include <vector>

namespace benchforge {

/// Writes benchmark summaries or raw measurements as separate CSV files.
class CSVExporter {
public:
    /// Writes one row per result. Existing files are preserved unless overwrite is true.
    static void write_summary_csv(const std::filesystem::path& path,
                                 const std::vector<BenchmarkResult>& results,
                                 bool overwrite = false);

    /// Writes one row per measured run. Run numbers start at 1 for each result.
    static void write_raw_measurements_csv(const std::filesystem::path& path,
                                           const std::vector<BenchmarkResult>& results,
                                           bool overwrite = false);
};

} // namespace benchforge
