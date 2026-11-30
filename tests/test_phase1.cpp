#include "benchforge/cli.hpp"
#include "benchforge/config.hpp"
#include "benchforge/version.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class TempFile {
public:
    TempFile(const std::string& filename, const std::string& contents)
        : path_(std::filesystem::temp_directory_path() / filename) {
        std::ofstream ofs(path_, std::ios::out | std::ios::trunc);
        if (!ofs.is_open()) {
            throw std::runtime_error("Failed to create temp file: " + path_.string());
        }
        ofs << contents;
        ofs.flush();
        if (!ofs) {
            throw std::runtime_error("Failed to write temp file: " + path_.string());
        }
    }

    ~TempFile() {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }

    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    std::string path() const {
        return path_.string();
    }

private:
    std::filesystem::path path_;
};

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Assertion failed: " + message);
    }
}

int invoke_cli(const std::vector<std::string>& args, std::string& out_str, std::string& err_str) {
    std::vector<const char*> argv;
    argv.reserve(args.size());
    for (const std::string& arg : args) {
        argv.push_back(arg.c_str());
    }
    std::ostringstream out;
    std::ostringstream err;
    const int exit_code =
        benchforge::run_cli(static_cast<int>(argv.size()), argv.data(), out, err);
    out_str = out.str();
    err_str = err.str();
    return exit_code;
}

void test_default_config_is_valid() {
    const benchforge::BenchmarkConfig cfg = benchforge::default_config();
    const benchforge::ConfigResult res = benchforge::validate_config(cfg);
    expect(res.ok, "default config should be valid: " + res.error_message);
    expect(cfg.runs == 15, "default runs should be 15");
    expect(cfg.warmup_runs == 2, "default warmup_runs should be 2");
    expect(cfg.seed == 42, "default seed should be 42");
    expect(cfg.dataset_sizes.size() == 4, "default dataset_sizes should have 4 entries");
    expect(cfg.dataset_types.size() == 5, "default dataset_types should have 5 entries");
    expect(cfg.output_path == "results/benchmark_results.csv",
           "default output_path should match config/benchmark_config.json");
}

void test_config_validation_rejects_invalid_values() {
    {
        benchforge::BenchmarkConfig cfg = benchforge::default_config();
        cfg.runs = 0;
        const auto res = benchforge::validate_config(cfg);
        expect(!res.ok, "runs == 0 should fail validation");
    }
    {
        benchforge::BenchmarkConfig cfg = benchforge::default_config();
        cfg.warmup_runs = 0;
        const auto res = benchforge::validate_config(cfg);
        expect(res.ok, "warmup_runs == 0 should be allowed");
    }
    {
        benchforge::BenchmarkConfig cfg = benchforge::default_config();
        cfg.dataset_sizes.clear();
        const auto res = benchforge::validate_config(cfg);
        expect(!res.ok, "empty dataset_sizes should fail validation");
    }
    {
        benchforge::BenchmarkConfig cfg = benchforge::default_config();
        cfg.dataset_types.clear();
        const auto res = benchforge::validate_config(cfg);
        expect(!res.ok, "empty dataset_types should fail validation");
    }
    {
        benchforge::BenchmarkConfig cfg = benchforge::default_config();
        cfg.dataset_types.push_back("gaussian");
        const auto res = benchforge::validate_config(cfg);
        expect(!res.ok, "unknown dataset_type should fail validation");
    }
    {
        benchforge::BenchmarkConfig cfg = benchforge::default_config();
        cfg.output_path.clear();
        const auto res = benchforge::validate_config(cfg);
        expect(!res.ok, "empty output_path should fail validation");
    }
}

void test_load_valid_config_file() {
    const std::string json = R"({
        "runs": 25,
        "warmup_runs": 5,
        "seed": 12345,
        "dataset_sizes": [64, 512, 4096],
        "dataset_types": ["random", "reverse"],
        "output": "results/custom.csv"
    })";
    TempFile file("benchforge_test_valid.json", json);

    const benchforge::ConfigResult res = benchforge::load_config_from_file(file.path());
    expect(res.ok, "valid JSON config should load: " + res.error_message);
    expect(res.config.runs == 25, "parsed runs should be 25");
    expect(res.config.warmup_runs == 5, "parsed warmup_runs should be 5");
    expect(res.config.seed == 12345, "parsed seed should be 12345");
    expect(res.config.dataset_sizes == std::vector<std::size_t>({64, 512, 4096}),
           "parsed dataset_sizes mismatch");
    expect(res.config.dataset_types == std::vector<std::string>({"random", "reverse"}),
           "parsed dataset_types mismatch");
    expect(res.config.output_path == "results/custom.csv", "parsed output_path mismatch");

    if (std::filesystem::exists("config/benchmark_config.json")) {
        const auto repo_cfg = benchforge::load_config_from_file("config/benchmark_config.json");
        expect(repo_cfg.ok,
               "config/benchmark_config.json should load cleanly: " + repo_cfg.error_message);
    }
}

void test_load_invalid_config_files() {
    {
        const auto res = benchforge::load_config_from_file("/tmp/benchforge_missing_xyz_999.json");
        expect(!res.ok, "missing file should fail");
    }
    {
        TempFile file("benchforge_bad_unknown_key.json", R"({"runs": 10, "extra": 1})");
        const auto res = benchforge::load_config_from_file(file.path());
        expect(!res.ok, "unknown JSON key should fail");
    }
    {
        TempFile file("benchforge_bad_neg.json", R"({"runs": -5})");
        const auto res = benchforge::load_config_from_file(file.path());
        expect(!res.ok, "negative runs should fail");
    }
    {
        TempFile file("benchforge_bad_float.json", R"({"runs": 10.5})");
        const auto res = benchforge::load_config_from_file(file.path());
        expect(!res.ok, "floating-point runs should fail");
    }
    {
        TempFile file("benchforge_bad_trailing.json", R"({"runs": 10} trailing)");
        const auto res = benchforge::load_config_from_file(file.path());
        expect(!res.ok, "trailing content after JSON object should fail");
    }
    {
        TempFile file("benchforge_bad_dup.json", R"({"runs": 10, "runs": 20})");
        const auto res = benchforge::load_config_from_file(file.path());
        expect(!res.ok, "duplicate JSON keys should fail");
    }
    {
        TempFile file("benchforge_bad_syntax.json", R"({"runs": 10,)");
        const auto res = benchforge::load_config_from_file(file.path());
        expect(!res.ok, "malformed JSON should fail");
    }
}

void test_cli_help_and_version() {
    std::string out;
    std::string err;

    expect(invoke_cli({"benchforge"}, out, err) == 0, "bare invocation should return 0");
    expect(err.empty(), "bare invocation should not write to stderr");
    expect(out.find("Usage:") != std::string::npos, "bare invocation should display Usage");

    expect(invoke_cli({"benchforge", "--help"}, out, err) == 0, "--help should return 0");
    expect(err.empty(), "--help should not write to stderr");
    expect(out.find("--version") != std::string::npos, "--help should list --version");
    expect(out.find("--config") != std::string::npos, "--help should list --config");

    expect(invoke_cli({"benchforge", "-h"}, out, err) == 0, "-h should return 0");
    expect(out.find("Usage:") != std::string::npos, "-h should show help");

    expect(invoke_cli({"benchforge", "--version"}, out, err) == 0, "--version should return 0");
    expect(err.empty(), "--version should not write to stderr");
    expect(out.find(benchforge::version_string()) != std::string::npos,
           "--version output should include project version string");

    expect(invoke_cli({"benchforge", "-V"}, out, err) == 0, "-V should return 0");
    expect(out.find(benchforge::version_string()) != std::string::npos,
           "-V output should include project version string");
}

void test_cli_config_and_errors() {
    std::string out;
    std::string err;

    expect(invoke_cli({"benchforge", "--show-config"}, out, err) == 0,
           "--show-config should return 0");
    expect(err.empty(), "--show-config should not write to stderr");
    expect(out.find("runs: 15") != std::string::npos, "--show-config should print default runs");

    TempFile valid_cfg("benchforge_cli_cfg.json",
                       R"({"runs": 9, "warmup_runs": 1, "seed": 77})");
    expect(invoke_cli({"benchforge", "--config", valid_cfg.path(), "--show-config"}, out, err) == 0,
           "--config with --show-config should return 0");
    expect(out.find("runs: 9") != std::string::npos, "CLI should display loaded runs");
    expect(out.find("seed: 77") != std::string::npos, "CLI should display loaded seed");

    expect(invoke_cli({"benchforge", "--config", valid_cfg.path()}, out, err) == 0,
           "--config alone should validate and return 0");
    expect(out.find("is valid") != std::string::npos, "--config alone should confirm validity");

    expect(invoke_cli({"benchforge", "--config"}, out, err) != 0,
           "missing --config value should fail");
    expect(!err.empty(), "missing --config value should print error");

    expect(invoke_cli({"benchforge", "--config", "/tmp/does_not_exist_bf.json"}, out, err) != 0,
           "missing config file should fail");
    expect(!err.empty(), "missing config file should print error");

    expect(invoke_cli({"benchforge", "--unknown-flag"}, out, err) != 0,
           "unknown flag should fail");
    expect(!err.empty(), "unknown flag should print error");

    expect(invoke_cli({"benchforge", "sort"}, out, err) != 0,
           "unimplemented Phase 2+ subcommand should fail cleanly");
    expect(err.find("not implemented yet") != std::string::npos,
           "unimplemented subcommand should report status clearly");
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*fn)();
    };

    const TestCase tests[] = {
        {"test_default_config_is_valid", test_default_config_is_valid},
        {"test_config_validation_rejects_invalid_values",
         test_config_validation_rejects_invalid_values},
        {"test_load_valid_config_file", test_load_valid_config_file},
        {"test_load_invalid_config_files", test_load_invalid_config_files},
        {"test_cli_help_and_version", test_cli_help_and_version},
        {"test_cli_config_and_errors", test_cli_config_and_errors},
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
