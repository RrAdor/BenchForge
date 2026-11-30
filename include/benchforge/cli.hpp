#pragma once

#include "benchforge/config.hpp"

#include <iosfwd>
#include <string>

namespace benchforge {

/// High-level action selected by CLI arguments.
enum class CliAction {
    Help,
    Version,
    ShowConfig,
    ValidateConfig,
    Error,
};

/// Parsed command-line options and resolved status.
struct CliOptions {
    CliAction action = CliAction::Help;
    std::string config_path;
    bool show_config = false;
    std::string error_message;
};

/// Parses command-line arguments without mutating global state.
CliOptions parse_cli_args(int argc, const char* const argv[]);

/// Returns the formatted CLI help message.
std::string format_help();

/// Returns the formatted CLI version string.
std::string format_version();

/// Executes the BenchForge CLI using the provided output and error streams.
/// Returns 0 on success and a non-zero exit code on errors.
int run_cli(int argc, const char* const argv[], std::ostream& out, std::ostream& err);

} // namespace benchforge
