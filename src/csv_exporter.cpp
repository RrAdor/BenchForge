#include "benchforge/csv_exporter.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <stdexcept>
#include <string>
#include <system_error>

namespace benchforge {
namespace {

void validate_result(const BenchmarkResult& result) {
    if (result.algorithm_name.empty()) {
        throw std::invalid_argument("CSV export error: algorithm_name must not be empty.");
    }
    if (result.dataset_type.empty()) {
        throw std::invalid_argument("CSV export error: dataset_type must not be empty.");
    }
    if (result.measured_runs == 0 ||
        result.measured_runs != result.execution_times_microseconds.size()) {
        throw std::invalid_argument(
            "CSV export error: measured_runs must match the non-empty raw measurements.");
    }
    for (const double time : result.execution_times_microseconds) {
        if (!std::isfinite(time) || time < 0.0) {
            throw std::invalid_argument(
                "CSV export error: execution times must be finite and non-negative.");
        }
    }
    const double summary_times[] = {result.minimum_time_microseconds,
                                    result.maximum_time_microseconds,
                                    result.average_time_microseconds,
                                    result.median_time_microseconds};
    for (const double time : summary_times) {
        if (!std::isfinite(time) || time < 0.0) {
            throw std::invalid_argument(
                "CSV export error: summary times must be finite and non-negative.");
        }
    }
    if (result.minimum_time_microseconds > result.maximum_time_microseconds ||
        result.average_time_microseconds < result.minimum_time_microseconds ||
        result.average_time_microseconds > result.maximum_time_microseconds ||
        result.median_time_microseconds < result.minimum_time_microseconds ||
        result.median_time_microseconds > result.maximum_time_microseconds) {
        throw std::invalid_argument("CSV export error: summary times are inconsistent.");
    }
    const std::optional<double>* optional_statistics[] = {
        &result.sample_standard_deviation_microseconds,
        &result.sample_variance_microseconds_squared,
        &result.p90_time_microseconds,
        &result.p95_time_microseconds,
        &result.p99_time_microseconds,
    };
    for (const std::optional<double>* statistic : optional_statistics) {
        if (statistic->has_value() &&
            (!std::isfinite(**statistic) || **statistic < 0.0)) {
            throw std::invalid_argument(
                "CSV export error: optional statistics must be finite and non-negative.");
        }
    }
}

void validate_results(const std::vector<BenchmarkResult>& results) {
    for (const BenchmarkResult& result : results) {
        validate_result(result);
    }
}

std::string escape_csv(const std::string& field) {
    if (field.find_first_of(",\"\r\n") == std::string::npos) {
        return field;
    }

    std::string escaped;
    escaped.reserve(field.size() + 2);
    escaped.push_back('"');
    for (const char character : field) {
        if (character == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(character);
    }
    escaped.push_back('"');
    return escaped;
}

void write_optional(std::ostream& output, const std::optional<double>& value) {
    if (value.has_value()) {
        if (!std::isfinite(*value)) {
            throw std::invalid_argument("CSV export error: statistics must be finite.");
        }
        output << *value;
    }
}

std::ofstream open_output(const std::filesystem::path& path, bool overwrite) {
    if (path.empty()) {
        throw std::invalid_argument("CSV export error: output path must not be empty.");
    }

    std::error_code error;
    const bool exists = std::filesystem::exists(path, error);
    if (error) {
        throw std::runtime_error("CSV export error: cannot inspect output path '" +
                                 path.string() + "': " + error.message());
    }
    if (exists && !overwrite) {
        throw std::runtime_error("CSV export error: output file already exists: '" +
                                 path.string() + "'. Pass overwrite=true to replace it.");
    }

    std::ofstream output;
    output.imbue(std::locale::classic());
    output.open(path, std::ios::out | std::ios::trunc);
    if (!output.is_open()) {
        throw std::runtime_error("CSV export error: cannot open output file '" +
                                 path.string() + "'.");
    }
    output << std::setprecision(std::numeric_limits<double>::max_digits10);
    return output;
}

void finish_output(std::ofstream& output, const std::filesystem::path& path) {
    output.flush();
    if (!output) {
        throw std::runtime_error("CSV export error: failed while writing '" + path.string() +
                                 "'.");
    }
    output.close();
    if (!output) {
        throw std::runtime_error("CSV export error: failed while closing '" + path.string() +
                                 "'.");
    }
}

void write_metadata(std::ostream& output, const BenchmarkResult& result) {
    output << escape_csv(result.algorithm_name) << ','
           << escape_csv(result.dataset_type) << ','
           << result.dataset_size << ',';
    if (result.random_seed.has_value()) {
        output << *result.random_seed;
    }
}

} // namespace

void CSVExporter::write_summary_csv(const std::filesystem::path& path,
                                    const std::vector<BenchmarkResult>& results,
                                    bool overwrite) {
    validate_results(results);
    std::ofstream output = open_output(path, overwrite);
    output << "algorithm,dataset_type,dataset_size,seed,warmup_runs,measured_runs,"
              "minimum_time_us,maximum_time_us,mean_time_us,median_time_us,"
              "sample_standard_deviation_us,sample_variance_us_squared,p90_time_us,"
              "p95_time_us,p99_time_us\n";

    for (const BenchmarkResult& result : results) {
        write_metadata(output, result);
        output << ',' << result.warmup_runs << ',' << result.measured_runs << ','
               << result.minimum_time_microseconds << ','
               << result.maximum_time_microseconds << ','
               << result.average_time_microseconds << ','
               << result.median_time_microseconds << ',';
        write_optional(output, result.sample_standard_deviation_microseconds);
        output << ',';
        write_optional(output, result.sample_variance_microseconds_squared);
        output << ',';
        write_optional(output, result.p90_time_microseconds);
        output << ',';
        write_optional(output, result.p95_time_microseconds);
        output << ',';
        write_optional(output, result.p99_time_microseconds);
        output << '\n';
    }
    finish_output(output, path);
}

void CSVExporter::write_raw_measurements_csv(
    const std::filesystem::path& path,
    const std::vector<BenchmarkResult>& results,
    bool overwrite) {
    validate_results(results);
    std::ofstream output = open_output(path, overwrite);
    output << "algorithm,dataset_type,dataset_size,seed,run_number,execution_time_us\n";

    for (const BenchmarkResult& result : results) {
        for (std::size_t i = 0; i < result.execution_times_microseconds.size(); ++i) {
            write_metadata(output, result);
            output << ',' << (i + 1) << ',' << result.execution_times_microseconds[i] << '\n';
        }
    }
    finish_output(output, path);
}

} // namespace benchforge
