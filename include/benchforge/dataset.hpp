#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace benchforge {

/// Supported benchmark dataset distributions.
enum class DatasetType {
    Random,
    Sorted,
    ReverseSorted,
    NearlySorted,
    DuplicateHeavy,
};

/// Canonical list of all supported dataset distributions.
inline constexpr std::array<DatasetType, 5> kAllDatasetTypes = {
    DatasetType::Random,
    DatasetType::Sorted,
    DatasetType::ReverseSorted,
    DatasetType::NearlySorted,
    DatasetType::DuplicateHeavy,
};

/// Parameters controlling dataset generation.
///
/// Note: min_value and max_value control the value range for Random and
/// DuplicateHeavy datasets. Sorted, ReverseSorted, and NearlySorted produce
/// canonical integer sequences in [0, size - 1] (perturbed locally for NearlySorted).
struct DatasetSpec {
    DatasetType type = DatasetType::Random;
    std::size_t size = 0;
    std::uint64_t seed = 42;
    int min_value = -1000000;
    int max_value = 1000000;
    std::size_t duplicate_cardinality = 10;
    double perturbation_ratio = 0.05;
};

/// Validation result for DatasetSpec.
struct DatasetSpecValidation {
    bool ok = false;
    std::string error_message;
};

/// Converts a DatasetType enum value to its canonical string identifier.
std::string to_string(DatasetType type);

/// Parses a canonical dataset type string (e.g. "random", "nearly_sorted").
std::optional<DatasetType> parse_dataset_type(const std::string& name);

/// Validates a DatasetSpec without throwing exceptions.
DatasetSpecValidation validate_dataset_spec(const DatasetSpec& spec);

/// Generates a dataset matching the given specification.
/// Throws std::invalid_argument if the specification fails validation.
std::vector<int> generate_dataset(const DatasetSpec& spec);

/// Convenience overload generating a dataset by type, size, and random seed.
std::vector<int> generate_dataset(DatasetType type,
                                  std::size_t size,
                                  std::uint64_t seed = 42);

} // namespace benchforge
