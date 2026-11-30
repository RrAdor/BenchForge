# Benchmark methodology
- Use `std::chrono::steady_clock`.
- Run warm-up and repeated measurements.
- Report raw measurements and median, mean, min, max, standard deviation.
- Ensure algorithms use identical datasets and validate output.
- Do not time dataset generation or CSV writing as part of algorithm execution.
- Explain compiler, CPU, OS, dataset, seed and optimization settings.
- Avoid overinterpreting results: system load, thermal throttling and cache effects matter.
- Memory values may be estimates; label them clearly and document assumptions.

## Dataset Generation Methodology (Phase 2)
- All datasets are generated as `std::vector<int>` by `benchforge::generate_dataset()` prior to timing any benchmarked operation.
- **Reproducibility**: Stochastic generators (`random`, `nearly_sorted`, `duplicate_heavy`) seed `std::mt19937_64` explicitly from `DatasetSpec::seed` (default `42`). Given the same `DatasetSpec`, generated inputs are byte-for-byte reproducible across runs.
- **Distributions**:
  - `random`: Uniform integer distribution across `[min_value, max_value]` (default `[-1000000, 1000000]`).
  - `sorted`: Strictly ascending sequence `0, 1, ..., size - 1`.
  - `reverse`: Strictly descending sequence `size - 1, ..., 0`.
  - `nearly_sorted`: Starts from `0, 1, ..., size - 1` and applies `round(size * perturbation_ratio)` (minimum `1` when `size >= 2` and `perturbation_ratio > 0`) local swaps within a bounded window (`max(4, size / 100)` capped at `size - 1`), keeping inversions localized.
  - `duplicate_heavy`: Samples a small pool of `min(duplicate_cardinality, size)` values (default `10`) from `[min_value, max_value]` and draws all `size` elements uniformly from that pool.
