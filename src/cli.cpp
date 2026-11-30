#include "benchforge/cli.hpp"
#include "benchforge/version.hpp"

#include <ostream>
#include <sstream>
#include <string>

namespace benchforge {
namespace {

bool is_planned_subcommand(const std::string& arg) {
    return arg == "sort" || arg == "structures" || arg == "report";
}

} // namespace

CliOptions parse_cli_args(int argc, const char* const argv[]) {
    CliOptions options;
    if (argc <= 1 || argv == nullptr) {
        options.action = CliAction::Help;
        return options;
    }

    for (int i = 1; i < argc; ++i) {
        if (argv[i] == nullptr) {
            options.action = CliAction::Error;
            options.error_message = "Encountered null argument pointer.";
            return options;
        }
        const std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            options.action = CliAction::Help;
            return options;
        }
        if (arg == "-V" || arg == "--version") {
            options.action = CliAction::Version;
            return options;
        }
        if (arg == "-c" || arg == "--config") {
            if (i + 1 >= argc || argv[i + 1] == nullptr) {
                options.action = CliAction::Error;
                options.error_message = "Option '" + arg + "' requires a file path argument.";
                return options;
            }
            const std::string path = argv[++i];
            if (path.empty()) {
                options.action = CliAction::Error;
                options.error_message = "Option '" + arg + "' requires a non-empty file path.";
                return options;
            }
            if (!options.config_path.empty()) {
                options.action = CliAction::Error;
                options.error_message = "Option '--config' specified multiple times.";
                return options;
            }
            options.config_path = path;
            continue;
        }
        if (arg == "--show-config") {
            options.show_config = true;
            continue;
        }
        if (is_planned_subcommand(arg)) {
            options.action = CliAction::Error;
            options.error_message =
                "Subcommand '" + arg +
                "' is not implemented yet in Phase 1. Run 'benchforge --help' for available "
                "options.";
            return options;
        }
        if (!arg.empty() && arg[0] == '-') {
            options.action = CliAction::Error;
            options.error_message =
                "Unknown option '" + arg + "'. Run 'benchforge --help' for usage.";
            return options;
        }

        options.action = CliAction::Error;
        options.error_message =
            "Unexpected argument '" + arg + "'. Run 'benchforge --help' for usage.";
        return options;
    }

    if (options.show_config) {
        options.action = CliAction::ShowConfig;
    } else if (!options.config_path.empty()) {
        options.action = CliAction::ValidateConfig;
    } else {
        options.action = CliAction::Help;
    }
    return options;
}

std::string format_help() {
    std::ostringstream oss;
    oss << version_string() << " - C++17 Performance Benchmarking Toolkit\n"
        << "\n"
        << "Usage:\n"
        << "  " << kExecutableName << " [options]\n"
        << "\n"
        << "Options:\n"
        << "  -h, --help             Show this help message and exit\n"
        << "  -V, --version          Show version and compiler metadata and exit\n"
        << "  -c, --config <path>    Load and validate a JSON configuration file\n"
        << "      --show-config      Display the active benchmark configuration\n"
        << "\n"
        << "Planned Subcommands (upcoming phases):\n"
        << "  sort                   Benchmark sorting algorithms\n"
        << "  structures             Benchmark standard library containers\n"
        << "  report                 Summarize and analyze exported CSV results\n"
        << "\n"
        << "Examples:\n"
        << "  " << kExecutableName << " --help\n"
        << "  " << kExecutableName << " --version\n"
        << "  " << kExecutableName << " --show-config\n"
        << "  " << kExecutableName << " --config config/benchmark_config.json --show-config\n";
    return oss.str();
}

std::string format_version() {
    std::ostringstream oss;
    oss << version_string() << " (" << compiler_name() << " " << compiler_version() << ")\n";
    return oss.str();
}

int run_cli(int argc, const char* const argv[], std::ostream& out, std::ostream& err) {
    const CliOptions options = parse_cli_args(argc, argv);

    switch (options.action) {
    case CliAction::Help:
        out << format_help();
        return 0;
    case CliAction::Version:
        out << format_version();
        return 0;
    case CliAction::ShowConfig:
    case CliAction::ValidateConfig: {
        const ConfigResult config_result =
            options.config_path.empty() ? validate_config(default_config())
                                        : load_config_from_file(options.config_path);
        if (!config_result.ok) {
            err << "Error: " << config_result.error_message << '\n';
            return 1;
        }
        if (options.action == CliAction::ShowConfig) {
            out << format_config(config_result.config);
        } else {
            out << "Configuration '" << options.config_path << "' is valid.\n";
        }
        return 0;
    }
    case CliAction::Error:
        err << "Error: " << options.error_message << '\n';
        return 1;
    }

    err << "Error: Unhandled CLI action.\n";
    return 1;
}

} // namespace benchforge
