#include "benchforge/config.hpp"
#include "benchforge/dataset.hpp"

#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace benchforge {
namespace {

class JsonConfigParser {
public:
    explicit JsonConfigParser(std::string input) : input_(std::move(input)) {}

    bool parse(BenchmarkConfig& out_config, std::string& out_error) {
        skip_whitespace();
        if (!consume('{')) {
            out_error = make_error("Expected '{' at start of JSON configuration object");
            return false;
        }

        std::set<std::string> seen_keys;
        skip_whitespace();
        if (peek() == '}') {
            advance();
            skip_whitespace();
            if (!at_end()) {
                out_error = make_error("Unexpected trailing content after JSON object");
                return false;
            }
            return true;
        }

        while (true) {
            skip_whitespace();
            std::string key;
            if (!parse_string(key, out_error)) {
                return false;
            }
            if (!seen_keys.insert(key).second) {
                out_error = make_error("Duplicate configuration key '" + key + "'");
                return false;
            }

            skip_whitespace();
            if (!consume(':')) {
                out_error = make_error("Expected ':' after key '" + key + "'");
                return false;
            }

            skip_whitespace();
            if (!parse_field(key, out_config, out_error)) {
                return false;
            }

            skip_whitespace();
            if (consume(',')) {
                continue;
            }
            if (consume('}')) {
                break;
            }
            out_error = make_error("Expected ',' or '}' after value for key '" + key + "'");
            return false;
        }

        skip_whitespace();
        if (!at_end()) {
            out_error = make_error("Unexpected trailing content after JSON object");
            return false;
        }
        return true;
    }

private:
    std::string input_;
    std::size_t pos_ = 0;

    bool at_end() const {
        return pos_ >= input_.size();
    }

    char peek() const {
        return at_end() ? '\0' : input_[pos_];
    }

    char advance() {
        return at_end() ? '\0' : input_[pos_++];
    }

    bool consume(char expected) {
        if (peek() == expected) {
            ++pos_;
            return true;
        }
        return false;
    }

    void skip_whitespace() {
        while (!at_end() && std::isspace(static_cast<unsigned char>(input_[pos_])) != 0) {
            ++pos_;
        }
    }

    std::string make_error(const std::string& message) const {
        std::ostringstream oss;
        oss << message << " (byte offset " << pos_ << ")";
        return oss.str();
    }

    bool parse_field(const std::string& key, BenchmarkConfig& config, std::string& out_error) {
        if (key == "runs") {
            return parse_size_t(config.runs, out_error);
        }
        if (key == "warmup_runs") {
            return parse_size_t(config.warmup_runs, out_error);
        }
        if (key == "seed") {
            return parse_uint64(config.seed, out_error);
        }
        if (key == "dataset_sizes") {
            return parse_size_array(config.dataset_sizes, out_error);
        }
        if (key == "dataset_types") {
            return parse_string_array(config.dataset_types, out_error);
        }
        if (key == "output") {
            return parse_string(config.output_path, out_error);
        }
        out_error = make_error("Unknown configuration key '" + key + "'");
        return false;
    }

    bool parse_string(std::string& out_value, std::string& out_error) {
        if (!consume('"')) {
            out_error = make_error("Expected '\"' to start JSON string");
            return false;
        }

        out_value.clear();
        while (!at_end()) {
            const char ch = advance();
            if (ch == '"') {
                return true;
            }
            if (static_cast<unsigned char>(ch) < 0x20U) {
                out_error = make_error("Unescaped control character in JSON string");
                return false;
            }
            if (ch == '\\') {
                if (at_end()) {
                    out_error = make_error("Unterminated escape sequence in JSON string");
                    return false;
                }
                const char escaped = advance();
                switch (escaped) {
                case '"':
                    out_value.push_back('"');
                    break;
                case '\\':
                    out_value.push_back('\\');
                    break;
                case '/':
                    out_value.push_back('/');
                    break;
                case 'b':
                    out_value.push_back('\b');
                    break;
                case 'f':
                    out_value.push_back('\f');
                    break;
                case 'n':
                    out_value.push_back('\n');
                    break;
                case 'r':
                    out_value.push_back('\r');
                    break;
                case 't':
                    out_value.push_back('\t');
                    break;
                default:
                    out_error = make_error("Unsupported escape sequence in JSON string");
                    return false;
                }
            } else {
                out_value.push_back(ch);
            }
        }

        out_error = make_error("Unterminated JSON string");
        return false;
    }

    bool parse_uint64(std::uint64_t& out_value, std::string& out_error) {
        if (at_end()) {
            out_error = make_error("Expected non-negative integer");
            return false;
        }
        if (peek() == '-') {
            out_error = make_error("Negative numbers are not supported for unsigned fields");
            return false;
        }
        if (std::isdigit(static_cast<unsigned char>(peek())) == 0) {
            out_error = make_error("Expected non-negative integer");
            return false;
        }

        const std::size_t start = pos_;
        std::uint64_t value = 0;
        while (!at_end() && std::isdigit(static_cast<unsigned char>(peek())) != 0) {
            const std::uint64_t digit = static_cast<std::uint64_t>(advance() - '0');
            if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / 10ULL) {
                out_error = make_error("Integer value exceeds 64-bit unsigned range");
                return false;
            }
            value = value * 10ULL + digit;
        }

        if (pos_ - start > 1 && input_[start] == '0') {
            out_error = make_error("Leading zeros are not permitted in JSON integers");
            return false;
        }
        if (peek() == '.' || peek() == 'e' || peek() == 'E') {
            out_error = make_error("Expected integer value, got floating-point notation");
            return false;
        }

        out_value = value;
        return true;
    }

    bool parse_size_t(std::size_t& out_value, std::string& out_error) {
        std::uint64_t parsed = 0;
        if (!parse_uint64(parsed, out_error)) {
            return false;
        }
        if (parsed > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
            out_error = make_error("Integer value exceeds std::size_t range");
            return false;
        }
        out_value = static_cast<std::size_t>(parsed);
        return true;
    }

    bool parse_size_array(std::vector<std::size_t>& out_values, std::string& out_error) {
        if (!consume('[')) {
            out_error = make_error("Expected '[' to start integer array");
            return false;
        }

        out_values.clear();
        skip_whitespace();
        if (consume(']')) {
            return true;
        }

        while (true) {
            skip_whitespace();
            std::size_t element = 0;
            if (!parse_size_t(element, out_error)) {
                return false;
            }
            out_values.push_back(element);

            skip_whitespace();
            if (consume(',')) {
                continue;
            }
            if (consume(']')) {
                return true;
            }
            out_error = make_error("Expected ',' or ']' in integer array");
            return false;
        }
    }

    bool parse_string_array(std::vector<std::string>& out_values, std::string& out_error) {
        if (!consume('[')) {
            out_error = make_error("Expected '[' to start string array");
            return false;
        }

        out_values.clear();
        skip_whitespace();
        if (consume(']')) {
            return true;
        }

        while (true) {
            skip_whitespace();
            std::string element;
            if (!parse_string(element, out_error)) {
                return false;
            }
            out_values.push_back(std::move(element));

            skip_whitespace();
            if (consume(',')) {
                continue;
            }
            if (consume(']')) {
                return true;
            }
            out_error = make_error("Expected ',' or ']' in string array");
            return false;
        }
    }
};

} // namespace

BenchmarkConfig default_config() {
    return BenchmarkConfig{};
}

bool is_supported_dataset_type(const std::string& dataset_type) {
    return parse_dataset_type(dataset_type).has_value();
}

ConfigResult validate_config(const BenchmarkConfig& config) {
    ConfigResult result;
    result.config = config;

    if (config.runs == 0) {
        result.error_message = "Configuration error: 'runs' must be greater than 0.";
        return result;
    }
    if (config.dataset_sizes.empty()) {
        result.error_message = "Configuration error: 'dataset_sizes' must not be empty.";
        return result;
    }
    if (config.dataset_types.empty()) {
        result.error_message = "Configuration error: 'dataset_types' must not be empty.";
        return result;
    }
    for (const std::string& dataset_type : config.dataset_types) {
        if (!is_supported_dataset_type(dataset_type)) {
            result.error_message =
                "Configuration error: unsupported dataset type '" + dataset_type + "'.";
            return result;
        }
    }
    if (config.output_path.empty()) {
        result.error_message = "Configuration error: 'output' must not be empty.";
        return result;
    }

    result.ok = true;
    return result;
}

ConfigResult load_config_from_file(const std::string& file_path) {
    ConfigResult result;
    if (file_path.empty()) {
        result.error_message = "Configuration error: file path must not be empty.";
        return result;
    }

    std::ifstream input_stream(file_path, std::ios::in);
    if (!input_stream.is_open()) {
        result.error_message = "Failed to open configuration file: '" + file_path + "'.";
        return result;
    }

    std::ostringstream buffer;
    buffer << input_stream.rdbuf();
    if (input_stream.bad()) {
        result.error_message = "Failed while reading configuration file: '" + file_path + "'.";
        return result;
    }

    BenchmarkConfig parsed = default_config();
    JsonConfigParser parser(buffer.str());
    std::string parse_error;
    if (!parser.parse(parsed, parse_error)) {
        result.error_message =
            "Invalid JSON in configuration file '" + file_path + "': " + parse_error;
        return result;
    }

    return validate_config(parsed);
}

std::string format_config(const BenchmarkConfig& config) {
    std::ostringstream oss;
    oss << "BenchForge Configuration\n"
        << "  runs: " << config.runs << "\n"
        << "  warmup_runs: " << config.warmup_runs << "\n"
        << "  seed: " << config.seed << "\n"
        << "  dataset_sizes: [";

    for (std::size_t i = 0; i < config.dataset_sizes.size(); ++i) {
        if (i > 0) {
            oss << ", ";
        }
        oss << config.dataset_sizes[i];
    }
    oss << "]\n"
        << "  dataset_types: [";

    for (std::size_t i = 0; i < config.dataset_types.size(); ++i) {
        if (i > 0) {
            oss << ", ";
        }
        oss << config.dataset_types[i];
    }
    oss << "]\n"
        << "  output: " << config.output_path << "\n";

    return oss.str();
}

} // namespace benchforge
