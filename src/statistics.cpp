#include "benchforge/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace benchforge {
namespace {

void validate_measurements(const std::vector<double>& measurements) {
    for (const double measurement : measurements) {
        if (!std::isfinite(measurement)) {
            throw std::invalid_argument(
                "Statistics error: measurements must contain only finite values.");
        }
    }
}

double percentile_sorted(const std::vector<double>& sorted_measurements, double p) {
    const double rank = (p / 100.0) * static_cast<double>(sorted_measurements.size() - 1);
    const std::size_t lower_index = static_cast<std::size_t>(std::floor(rank));
    const std::size_t upper_index = static_cast<std::size_t>(std::ceil(rank));
    const double fraction = rank - static_cast<double>(lower_index);
    const double lower = sorted_measurements[lower_index];
    const double upper = sorted_measurements[upper_index];
    return lower * (1.0 - fraction) + upper * fraction;
}

} // namespace

StatisticsSummary calculate_statistics(const std::vector<double>& measurements) {
    validate_measurements(measurements);
    StatisticsSummary summary;
    if (measurements.empty()) {
        return summary;
    }

    std::vector<double> sorted_measurements = measurements;
    std::sort(sorted_measurements.begin(), sorted_measurements.end());

    double mean = 0.0;
    double squared_deviation_sum = 0.0;
    std::size_t count = 0;
    for (const double measurement : measurements) {
        ++count;
        const double delta = measurement - mean;
        mean += delta / static_cast<double>(count);
        const double updated_delta = measurement - mean;
        squared_deviation_sum += delta * updated_delta;
        if (!std::isfinite(mean) || !std::isfinite(squared_deviation_sum)) {
            throw std::overflow_error("Statistics error: calculation exceeded double range.");
        }
    }

    summary.minimum = sorted_measurements.front();
    summary.maximum = sorted_measurements.back();
    summary.mean = mean;
    summary.median = percentile_sorted(sorted_measurements, 50.0);
    summary.p90 = percentile_sorted(sorted_measurements, 90.0);
    summary.p95 = percentile_sorted(sorted_measurements, 95.0);
    summary.p99 = percentile_sorted(sorted_measurements, 99.0);

    if (measurements.size() > 1) {
        const double variance =
            squared_deviation_sum / static_cast<double>(measurements.size() - 1);
        if (!std::isfinite(variance)) {
            throw std::overflow_error("Statistics error: calculation exceeded double range.");
        }
        summary.sample_variance = variance;
        summary.sample_standard_deviation = std::sqrt(variance);
    }
    return summary;
}

std::optional<double> percentile(const std::vector<double>& measurements, double p) {
    if (!std::isfinite(p) || p < 0.0 || p > 100.0) {
        throw std::invalid_argument(
            "Statistics error: percentile must be finite and within [0, 100].");
    }
    validate_measurements(measurements);
    if (measurements.empty()) {
        return std::nullopt;
    }
    std::vector<double> sorted_measurements = measurements;
    std::sort(sorted_measurements.begin(), sorted_measurements.end());
    return percentile_sorted(sorted_measurements, p);
}

} // namespace benchforge
