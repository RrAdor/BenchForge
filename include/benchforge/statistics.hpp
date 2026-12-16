#pragma once

#include <optional>
#include <vector>

namespace benchforge {

/// Statistical summary for a set of measurements; undefined values are empty.
struct StatisticsSummary {
    std::optional<double> minimum;
    std::optional<double> maximum;
    std::optional<double> mean;
    std::optional<double> median;
    std::optional<double> sample_variance;
    std::optional<double> sample_standard_deviation;
    std::optional<double> p90;
    std::optional<double> p95;
    std::optional<double> p99;
};

/// Calculates statistics without modifying the input measurements.
/// Variance and standard deviation use the sample formulas (n - 1); they are
/// undefined for fewer than two measurements. Empty input yields empty metrics.
StatisticsSummary calculate_statistics(const std::vector<double>& measurements);

/// Calculates a percentile using linear interpolation at rank p * (n - 1).
/// The percentile must be finite and within [0, 100]. Empty input returns nullopt.
std::optional<double> percentile(const std::vector<double>& measurements, double p);

} // namespace benchforge
