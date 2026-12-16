#include "benchforge/csv_exporter.hpp"

#include "benchforge/statistics.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        const auto ticks =
            std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("benchforge_csv_test_" + std::to_string(ticks));
        if (!std::filesystem::create_directory(path_)) {
            throw std::runtime_error("Failed to create temporary directory: " +
                                     path_.string());
        }
    }

    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const std::filesystem::path& path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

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

std::string read_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to read test output: " + path.string());
    }
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

std::vector<std::vector<std::string>> parse_csv(const std::string& text) {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row;
    std::string field;
    bool in_quotes = false;

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char character = text[i];
        if (in_quotes) {
            if (character == '"') {
                if (i + 1 < text.size() && text[i + 1] == '"') {
                    field.push_back('"');
                    ++i;
                } else {
                    in_quotes = false;
                }
            } else {
                field.push_back(character);
            }
        } else if (character == '"' && field.empty()) {
            in_quotes = true;
        } else if (character == ',') {
            row.push_back(std::move(field));
            field.clear();
        } else if (character == '\n') {
            row.push_back(std::move(field));
            field.clear();
            rows.push_back(std::move(row));
            row.clear();
        } else if (character != '\r') {
            field.push_back(character);
        }
    }
    if (!field.empty() || !row.empty()) {
        row.push_back(std::move(field));
        rows.push_back(std::move(row));
    }
    return rows;
}

benchforge::BenchmarkResult make_result(std::string algorithm,
                                        std::string dataset_type,
                                        std::size_t dataset_size,
                                        std::optional<std::uint64_t> seed,
                                        std::size_t warmups,
                                        std::vector<double> times) {
    benchforge::BenchmarkResult result;
    result.algorithm_name = std::move(algorithm);
    result.dataset_type = std::move(dataset_type);
    result.dataset_size = dataset_size;
    result.random_seed = seed;
    result.warmup_runs = warmups;
    result.measured_runs = times.size();
    result.execution_times_microseconds = std::move(times);

    const auto statistics =
        benchforge::calculate_statistics(result.execution_times_microseconds);
    result.minimum_time_microseconds = *statistics.minimum;
    result.maximum_time_microseconds = *statistics.maximum;
    result.average_time_microseconds = *statistics.mean;
    result.median_time_microseconds = *statistics.median;
    result.sample_standard_deviation_microseconds = statistics.sample_standard_deviation;
    result.sample_variance_microseconds_squared = statistics.sample_variance;
    result.p90_time_microseconds = statistics.p90;
    result.p95_time_microseconds = statistics.p95;
    result.p99_time_microseconds = statistics.p99;
    return result;
}

void test_summary_and_raw_export() {
    TemporaryDirectory directory;
    const auto summary_path = directory.path() / "summary.csv";
    const auto raw_path = directory.path() / "raw.csv";
    const std::vector<benchforge::BenchmarkResult> results = {
        make_result("quick, \"fast\"\nvariant",
                    "random,uniform",
                    3,
                    42,
                    2,
                    {1.23456789012345, 2.0, 3.0}),
        make_result("merge", "reverse", 2, std::nullopt, 0, {4.5, 5.5}),
    };

    benchforge::CSVExporter::write_summary_csv(summary_path, results);
    benchforge::CSVExporter::write_raw_measurements_csv(raw_path, results);
    const auto summary_rows = parse_csv(read_file(summary_path));
    const auto raw_rows = parse_csv(read_file(raw_path));

    expect(summary_rows.size() == 3, "summary should contain header and one row per result");
    expect(summary_rows[0] ==
               std::vector<std::string>({"algorithm",
                                         "dataset_type",
                                         "dataset_size",
                                         "seed",
                                         "warmup_runs",
                                         "measured_runs",
                                         "minimum_time_us",
                                         "maximum_time_us",
                                         "mean_time_us",
                                         "median_time_us",
                                         "sample_standard_deviation_us",
                                         "sample_variance_us_squared",
                                         "p90_time_us",
                                         "p95_time_us",
                                         "p99_time_us"}),
           "summary header should match its documented schema");
    expect(summary_rows[1].size() == 15, "summary row should contain all columns");
    expect(summary_rows[1][0] == "quick, \"fast\"\nvariant",
           "algorithm commas, quotes, and newlines should round-trip");
    expect(summary_rows[1][1] == "random,uniform",
           "dataset field containing a comma should round-trip");
    expect(summary_rows[1][3] == "42", "summary should include available seed");
    expect(summary_rows[2][3].empty(), "summary should leave unavailable seed empty");
    expect(std::stod(summary_rows[1][6]) == 1.23456789012345,
           "summary should preserve timing precision in microseconds");
    expect(!summary_rows[1][10].empty() && !summary_rows[1][11].empty(),
           "multiple measurements should export sample deviation and variance");
    expect(!summary_rows[1][12].empty() && !summary_rows[1][13].empty() &&
               !summary_rows[1][14].empty(),
           "summary should export P90, P95, and P99");

    expect(raw_rows.size() == 6, "raw export should contain one row per measured run");
    expect(raw_rows[0] ==
               std::vector<std::string>({"algorithm",
                                         "dataset_type",
                                         "dataset_size",
                                         "seed",
                                         "run_number",
                                         "execution_time_us"}),
           "raw header should match its documented schema");
    expect(raw_rows[1][4] == "1" && raw_rows[3][4] == "3" && raw_rows[4][4] == "1",
           "raw run numbers should start at one for each result");
    expect(raw_rows[1][0] == "quick, \"fast\"\nvariant",
           "raw export should use the same CSV escaping");
    expect(std::stod(raw_rows[1][5]) == 1.23456789012345,
           "raw export should preserve timing precision in microseconds");
}

void test_empty_results_and_overwrite_policy() {
    TemporaryDirectory directory;
    const auto summary_path = directory.path() / "empty.csv";
    benchforge::CSVExporter::write_summary_csv(summary_path, {});
    expect(parse_csv(read_file(summary_path)).size() == 1,
           "empty summary export should contain its header only");

    const std::vector<benchforge::BenchmarkResult> results = {
        make_result("quick", "sorted", 1, 7, 0, {0.25})};
    expect_throws<std::runtime_error>(
        [&] { benchforge::CSVExporter::write_summary_csv(summary_path, results); },
        "existing output should not be overwritten by default");
    expect(parse_csv(read_file(summary_path)).size() == 1,
           "refused overwrite should preserve the original file");
    benchforge::CSVExporter::write_summary_csv(summary_path, results, true);
    expect(parse_csv(read_file(summary_path)).size() == 2,
           "explicit overwrite should replace the existing file");

    const auto raw_path = directory.path() / "empty_raw.csv";
    benchforge::CSVExporter::write_raw_measurements_csv(raw_path, {});
    expect(parse_csv(read_file(raw_path)).size() == 1,
           "empty raw export should contain its header only");
}

void test_invalid_paths_and_result_data() {
    TemporaryDirectory directory;
    const auto results = std::vector<benchforge::BenchmarkResult>{
        make_result("quick", "random", 1, 1, 0, {1.0})};

    expect_throws<std::invalid_argument>(
        [&] { benchforge::CSVExporter::write_summary_csv({}, results); },
        "empty output path should be rejected");
    expect_throws<std::runtime_error>(
        [&] {
            benchforge::CSVExporter::write_summary_csv(
                directory.path() / "missing" / "output.csv", results);
        },
        "nonexistent parent directory should report file creation failure");
    expect_throws<std::invalid_argument>(
        [&] {
            auto invalid = results;
            invalid[0].measured_runs = 2;
            benchforge::CSVExporter::write_raw_measurements_csv(
                directory.path() / "invalid.csv", invalid);
        },
        "inconsistent run count should be rejected");
    expect_throws<std::invalid_argument>(
        [&] {
            auto invalid = results;
            invalid[0].execution_times_microseconds[0] =
                std::numeric_limits<double>::quiet_NaN();
            benchforge::CSVExporter::write_raw_measurements_csv(
                directory.path() / "nonfinite.csv", invalid);
        },
        "non-finite measurement should be rejected");

#if defined(__linux__)
    if (std::filesystem::exists("/dev/full")) {
        expect_throws<std::runtime_error>(
            [&] {
                benchforge::CSVExporter::write_raw_measurements_csv("/dev/full", results, true);
            },
            "write failure should be reported");
    }
#endif
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };
    const TestCase tests[] = {
        {"summary_and_raw_export", test_summary_and_raw_export},
        {"empty_results_and_overwrite_policy", test_empty_results_and_overwrite_policy},
        {"invalid_paths_and_result_data", test_invalid_paths_and_result_data},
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
