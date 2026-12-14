#include "benchforge/dataset_generator.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

namespace benchforge {
namespace {

bool uses_value_range(DatasetType type) {
    return type == DatasetType::Random || type == DatasetType::DuplicateHeavy;
}

void validate_config(const DatasetConfig& config) {
    switch (config.type) {
    case DatasetType::Random:
    case DatasetType::Sorted:
    case DatasetType::ReverseSorted:
    case DatasetType::NearlySorted:
    case DatasetType::DuplicateHeavy:
        break;
    default:
        throw std::invalid_argument("Dataset error: unsupported DatasetType.");
    }

    if (uses_value_range(config.type) && config.min_value > config.max_value) {
        throw std::invalid_argument(
            "Dataset error: min_value must be less than or equal to max_value.");
    }
    if (config.type == DatasetType::DuplicateHeavy && config.duplicate_cardinality == 0) {
        throw std::invalid_argument(
            "Dataset error: duplicate_cardinality must be greater than 0.");
    }
    if (config.type == DatasetType::NearlySorted &&
        (!std::isfinite(config.nearly_sorted_swap_percentage) ||
         config.nearly_sorted_swap_percentage < 0.0 ||
         config.nearly_sorted_swap_percentage > 100.0)) {
        throw std::invalid_argument(
            "Dataset error: nearly_sorted_swap_percentage must be within [0, 100].");
    }
    if ((config.type == DatasetType::Sorted || config.type == DatasetType::ReverseSorted ||
         config.type == DatasetType::NearlySorted) &&
        config.size > static_cast<std::uintmax_t>(std::numeric_limits<int>::max()) + 1U) {
        throw std::invalid_argument(
            "Dataset error: size exceeds sequential int range for ordered dataset generation.");
    }
}

std::mt19937 make_engine(std::uint64_t seed) {
    const std::uint32_t low = static_cast<std::uint32_t>(seed);
    const std::uint32_t high = static_cast<std::uint32_t>(seed >> 32U);
    std::seed_seq seed_sequence{low, high};
    return std::mt19937(seed_sequence);
}

std::vector<int> generate_sequential(std::size_t size, bool reverse) {
    std::vector<int> data;
    data.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        const std::size_t value = reverse ? size - i - 1 : i;
        data.push_back(static_cast<int>(value));
    }
    return data;
}

std::vector<int> generate_nearly_sorted(const DatasetConfig& config) {
    std::vector<int> data = generate_sequential(config.size, false);
    if (config.size < 2 || config.nearly_sorted_swap_percentage == 0.0) {
        return data;
    }

    const double requested_swaps =
        static_cast<double>(config.size) * config.nearly_sorted_swap_percentage / 100.0;
    const std::size_t swap_count =
        std::min(config.size, std::max<std::size_t>(
                                  1, static_cast<std::size_t>(std::llround(requested_swaps))));
    const std::size_t max_offset =
        std::min<std::size_t>(config.size - 1, std::max<std::size_t>(4, config.size / 100));

    std::mt19937 engine = make_engine(config.seed);
    std::uniform_int_distribution<std::size_t> index_distribution(0, config.size - 1);
    std::uniform_int_distribution<std::size_t> offset_distribution(1, max_offset);
    std::uniform_int_distribution<int> direction_distribution(0, 1);

    for (std::size_t i = 0; i < swap_count; ++i) {
        const std::size_t first = index_distribution(engine);
        const std::size_t offset = offset_distribution(engine);
        const bool move_right = direction_distribution(engine) != 0;
        std::size_t second = first;
        if (move_right) {
            if (first + offset < config.size) {
                second = first + offset;
            } else if (first >= offset) {
                second = first - offset;
            } else {
                second = config.size - 1;
            }
        } else {
            if (first >= offset) {
                second = first - offset;
            } else if (first + offset < config.size) {
                second = first + offset;
            } else {
                second = config.size - 1;
            }
        }
        std::swap(data[first], data[second]);
    }
    return data;
}

std::vector<int> generate_duplicate_heavy(const DatasetConfig& config) {
    std::vector<int> data;
    data.reserve(config.size);
    if (config.size == 0) {
        return data;
    }

    std::mt19937 engine = make_engine(config.seed);
    std::uniform_int_distribution<int> value_distribution(config.min_value, config.max_value);
    const std::size_t pool_size = std::min(config.duplicate_cardinality, config.size);
    std::vector<int> values;
    values.reserve(pool_size);
    for (std::size_t i = 0; i < pool_size; ++i) {
        values.push_back(value_distribution(engine));
    }

    std::uniform_int_distribution<std::size_t> pool_distribution(0, pool_size - 1);
    for (std::size_t i = 0; i < config.size; ++i) {
        data.push_back(values[pool_distribution(engine)]);
    }
    return data;
}

} // namespace

DatasetGenerator::DatasetGenerator(DatasetConfig config) : config_(std::move(config)) {
    validate_config(config_);
}

std::vector<int> DatasetGenerator::generate() const {
    if (config_.type == DatasetType::Random) {
        std::vector<int> data;
        data.reserve(config_.size);
        if (config_.size == 0) {
            return data;
        }

        std::mt19937 engine = make_engine(config_.seed);
        std::uniform_int_distribution<int> distribution(config_.min_value, config_.max_value);
        for (std::size_t i = 0; i < config_.size; ++i) {
            data.push_back(distribution(engine));
        }
        return data;
    }
    if (config_.type == DatasetType::Sorted) {
        return generate_sequential(config_.size, false);
    }
    if (config_.type == DatasetType::ReverseSorted) {
        return generate_sequential(config_.size, true);
    }
    if (config_.type == DatasetType::NearlySorted) {
        return generate_nearly_sorted(config_);
    }
    return generate_duplicate_heavy(config_);
}

std::vector<int> generate_dataset(const DatasetConfig& config) {
    return DatasetGenerator(config).generate();
}

} // namespace benchforge
