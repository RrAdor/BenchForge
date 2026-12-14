#pragma once

#include "benchforge/dataset.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace benchforge {

/// Configuration for generating one integer dataset.
struct DatasetConfig {
    DatasetType type = DatasetType::Random;
    std::size_t size = 0;
    std::uint64_t seed = 42;
    int min_value = -1000000;
    int max_value = 1000000;
    double nearly_sorted_swap_percentage = 5.0;
    std::size_t duplicate_cardinality = 10;
};

/// Generates reproducible integer datasets from a validated configuration.
class DatasetGenerator {
public:
    explicit DatasetGenerator(DatasetConfig config);

    /// Generates a dataset. Random state is local to this call.
    std::vector<int> generate() const;

private:
    DatasetConfig config_;
};

/// Convenience function for one-off dataset generation.
std::vector<int> generate_dataset(const DatasetConfig& config);

} // namespace benchforge
