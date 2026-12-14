#include "benchforge/dataset.hpp"
#include "benchforge/dataset_generator.hpp"

#include <limits>
#include <stdexcept>

namespace benchforge {
std::string to_string(DatasetType type) {
    switch (type) {
    case DatasetType::Random:
        return "random";
    case DatasetType::Sorted:
        return "sorted";
    case DatasetType::ReverseSorted:
        return "reverse";
    case DatasetType::NearlySorted:
        return "nearly_sorted";
    case DatasetType::DuplicateHeavy:
        return "duplicate_heavy";
    }
    return "unknown";
}

std::optional<DatasetType> parse_dataset_type(const std::string& name) {
    for (const DatasetType type : kAllDatasetTypes) {
        if (to_string(type) == name) {
            return type;
        }
    }
    return std::nullopt;
}

DatasetSpecValidation validate_dataset_spec(const DatasetSpec& spec) {
    DatasetSpecValidation result;

    if (spec.min_value > spec.max_value) {
        result.error_message = "Dataset error: min_value must be less than or equal to max_value.";
        return result;
    }
    if (spec.duplicate_cardinality == 0) {
        result.error_message = "Dataset error: duplicate_cardinality must be greater than 0.";
        return result;
    }
    if (spec.perturbation_ratio < 0.0 || spec.perturbation_ratio > 1.0 ||
        spec.perturbation_ratio != spec.perturbation_ratio) {
        result.error_message = "Dataset error: perturbation_ratio must be within [0.0, 1.0].";
        return result;
    }
    if ((spec.type == DatasetType::Sorted || spec.type == DatasetType::ReverseSorted ||
         spec.type == DatasetType::NearlySorted) &&
        static_cast<std::uint64_t>(spec.size) >
            static_cast<std::uint64_t>(std::numeric_limits<int>::max()) + 1ULL) {
        result.error_message =
            "Dataset error: size exceeds sequential int range for ordered dataset generation.";
        return result;
    }

    result.ok = true;
    return result;
}

std::vector<int> generate_dataset(const DatasetSpec& spec) {
    const DatasetSpecValidation validation = validate_dataset_spec(spec);
    if (!validation.ok) {
        throw std::invalid_argument(validation.error_message);
    }
    const DatasetConfig config{spec.type,
                               spec.size,
                               spec.seed,
                               spec.min_value,
                               spec.max_value,
                               spec.perturbation_ratio * 100.0,
                               spec.duplicate_cardinality};
    return benchforge::generate_dataset(config);
}

std::vector<int> generate_dataset(DatasetType type, std::size_t size, std::uint64_t seed) {
    DatasetSpec spec;
    spec.type = type;
    spec.size = size;
    spec.seed = seed;
    return generate_dataset(spec);
}

} // namespace benchforge
