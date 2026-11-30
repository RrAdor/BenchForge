#include "benchforge/dataset.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

namespace benchforge {
namespace {

std::vector<int> generate_random(const DatasetSpec& spec) {
    std::vector<int> data;
    data.reserve(spec.size);
    if (spec.size == 0) {
        return data;
    }

    std::mt19937_64 rng(spec.seed);
    std::uniform_int_distribution<int> dist(spec.min_value, spec.max_value);
    for (std::size_t i = 0; i < spec.size; ++i) {
        data.push_back(dist(rng));
    }
    return data;
}

std::vector<int> generate_sorted(std::size_t size) {
    std::vector<int> data;
    data.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        data.push_back(static_cast<int>(i));
    }
    return data;
}

std::vector<int> generate_reverse_sorted(std::size_t size) {
    std::vector<int> data;
    data.reserve(size);
    for (std::size_t i = size; i > 0; --i) {
        data.push_back(static_cast<int>(i - 1));
    }
    return data;
}

std::vector<int> generate_nearly_sorted(const DatasetSpec& spec) {
    std::vector<int> data = generate_sorted(spec.size);
    if (spec.size <= 1 || spec.perturbation_ratio == 0.0) {
        return data;
    }

    const double raw_swaps = static_cast<double>(spec.size) * spec.perturbation_ratio;
    const std::size_t swap_count =
        std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(raw_swaps)));
    const std::size_t max_window =
        std::min<std::size_t>(spec.size - 1, std::max<std::size_t>(4, spec.size / 100));

    std::mt19937_64 rng(spec.seed);
    std::uniform_int_distribution<std::size_t> index_dist(0, spec.size - 1);
    std::uniform_int_distribution<std::size_t> offset_dist(1, max_window);
    std::uniform_int_distribution<int> dir_dist(0, 1);

    for (std::size_t s = 0; s < swap_count; ++s) {
        const std::size_t i = index_dist(rng);
        const std::size_t offset = offset_dist(rng);
        const bool go_right = (dir_dist(rng) == 1);

        std::size_t j = i;
        if (go_right) {
            j = (i + offset < spec.size) ? (i + offset) : (i >= offset ? i - offset : 0);
        } else {
            j = (i >= offset) ? (i - offset)
                              : (i + offset < spec.size ? i + offset : spec.size - 1);
        }
        if (j == i) {
            j = (i + 1 < spec.size) ? (i + 1) : (i - 1);
        }
        std::swap(data[i], data[j]);
    }
    return data;
}

std::vector<int> generate_duplicate_heavy(const DatasetSpec& spec) {
    std::vector<int> data;
    data.reserve(spec.size);
    if (spec.size == 0) {
        return data;
    }

    std::mt19937_64 rng(spec.seed);
    std::uniform_int_distribution<int> value_dist(spec.min_value, spec.max_value);

    const std::size_t pool_size = std::min<std::size_t>(spec.duplicate_cardinality, spec.size);
    std::vector<int> pool;
    pool.reserve(pool_size);
    for (std::size_t i = 0; i < pool_size; ++i) {
        pool.push_back(value_dist(rng));
    }

    std::uniform_int_distribution<std::size_t> pool_dist(0, pool_size - 1);
    for (std::size_t i = 0; i < spec.size; ++i) {
        data.push_back(pool[pool_dist(rng)]);
    }
    return data;
}

bool requires_sequential_int_range(DatasetType type) {
    return type == DatasetType::Sorted || type == DatasetType::ReverseSorted ||
           type == DatasetType::NearlySorted;
}

} // namespace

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
    if (std::isnan(spec.perturbation_ratio) || spec.perturbation_ratio < 0.0 ||
        spec.perturbation_ratio > 1.0) {
        result.error_message = "Dataset error: perturbation_ratio must be within [0.0, 1.0].";
        return result;
    }
    if (requires_sequential_int_range(spec.type) &&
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

    switch (spec.type) {
    case DatasetType::Random:
        return generate_random(spec);
    case DatasetType::Sorted:
        return generate_sorted(spec.size);
    case DatasetType::ReverseSorted:
        return generate_reverse_sorted(spec.size);
    case DatasetType::NearlySorted:
        return generate_nearly_sorted(spec);
    case DatasetType::DuplicateHeavy:
        return generate_duplicate_heavy(spec);
    }

    throw std::invalid_argument("Dataset error: unsupported DatasetType.");
}

std::vector<int> generate_dataset(DatasetType type, std::size_t size, std::uint64_t seed) {
    DatasetSpec spec;
    spec.type = type;
    spec.size = size;
    spec.seed = seed;
    return generate_dataset(spec);
}

} // namespace benchforge
