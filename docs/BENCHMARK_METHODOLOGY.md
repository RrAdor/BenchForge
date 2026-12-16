# Benchmark methodology
- Use `std::chrono::steady_clock`.
- Run warm-up and repeated measurements.
- Keep raw measurements and report median, mean, min, max, sample standard deviation, sample variance, and P90/P95/P99.
- Ensure algorithms use identical datasets and validate output.
- Do not time dataset generation or CSV writing as part of algorithm execution.
- Explain compiler, CPU, OS, dataset, seed and optimization settings.
- Avoid overinterpreting results: system load, thermal throttling and cache effects matter.
- Memory values may be estimates; label them clearly and document assumptions.

## Dataset Generation Methodology (Phase 2)
- All datasets are generated as `std::vector<int>` by `benchforge::DatasetGenerator` (or its `generate_dataset()` convenience function) prior to timing any benchmarked operation.
- **Reproducibility**: Stochastic generators (`random`, `nearly_sorted`, `duplicate_heavy`) use a local `std::mt19937` seeded explicitly from `DatasetConfig::seed` (default `42`). Reusing the same configuration and seed produces identical inputs, so algorithm comparisons use equivalent data rather than generator timing or different random samples.
- **Distributions**:
  - `random`: Uniform integer distribution across `[min_value, max_value]` (default `[-1000000, 1000000]`).
  - `sorted`: Strictly ascending sequence `0, 1, ..., size - 1`.
  - `reverse`: Strictly descending sequence `size - 1, ..., 0`.
  - `nearly_sorted`: Starts from `0, 1, ..., size - 1` and applies approximately `size * nearly_sorted_swap_percentage / 100` local swaps within a bounded window (`max(4, size / 100)` capped at `size - 1`); a positive percentage performs at least one swap for datasets of at least two elements.
  - `duplicate_heavy`: Samples a small pool of `min(duplicate_cardinality, size)` values (default `10`) from `[min_value, max_value]` and draws all `size` elements uniformly from that pool.

Using an identical configuration and seed controls the input variable in repeated runs. This is necessary for fair benchmarking: observed differences should come from the algorithm under test, not from datasets with different values or orderings. Dataset creation must remain outside the timed interval.

## BenchmarkRunner Methodology (Phase 4)

`BenchmarkRunner` accepts an already generated `std::vector<int>` and a named callback, or uses the existing sorting registry. Its `DatasetConfig` overload generates the dataset once before beginning trials. For every warm-up and measured trial, the runner copies the original input before the clock starts. It calls `std::chrono::steady_clock::now()` immediately before the callback and again immediately after it returns; it does not include allocation/copying, expected-result preparation, or output validation in the elapsed duration.

Warm-ups are executed and correctness-checked to exercise the code before measurement, but their durations are discarded. The result retains only measured durations in microseconds, plus run counts and statistical summaries computed from those durations by the shared statistics module. The runner compares each output with an independently sorted reference after stopping the clock; an incorrect result raises an error rather than being reported as a successful timing.

Excluding dataset copying focuses the reported value on the sort callback and guarantees that each run begins with the same original values/order. This is useful for algorithm comparisons but is not a measurement of end-to-end application cost: callers interested in copying or input preparation should measure those as separate operations.

Microbenchmarks have limits. Clock resolution and callback/dispatch overhead can be significant for tiny inputs; OS scheduling, competing processes, cache and branch-predictor state, CPU frequency scaling, thermal throttling, compiler optimization, and library/compiler versions all influence results. Warm-ups do not eliminate these effects. Use enough repetitions, compare distributions and raw measurements, record environment details, and avoid treating results from one machine or run as universal performance claims.

## Statistical Analysis (Phase 5)

`calculate_statistics()` operates on the raw measured durations and does not mutate them. It returns minimum, maximum, arithmetic mean, median, sample variance, sample standard deviation, and P90/P95/P99. Empty input yields undefined (empty optional) metrics. A single measurement has defined location and percentile metrics; sample variance and standard deviation are undefined because the sample denominator is zero.

For `n >= 2`, sample variance is calculated as:

`s^2 = sum((x_i - mean)^2) / (n - 1)`

Sample standard deviation is `s = sqrt(s^2)`. The denominator `n - 1` makes these sample estimators appropriate for repeated benchmark trials used to estimate variability beyond the observed runs.

Percentiles use linear interpolation at rank `r = p * (n - 1)`, where `p` is between 0 and 1. After sorting a copy of the measurements, the fractional part of `r` interpolates between the values at `floor(r)` and `ceil(r)`. For example, P90 of `[1, 2, 3, 4]` is 3.7. This method is one of several accepted percentile conventions; values can differ from statistical software that uses a different quantile definition.

Summary metrics compact a sample and cannot show its full distribution, multimodality, or outliers. Keep and prefer analyzing raw trial measurements where possible. The statistics describe the observed run set and do not correct for system noise, sample selection, or uncontrolled experimental conditions.

## CSV Export (Phase 5)

`CSVExporter` writes two separate CSV files directly from one or more `BenchmarkResult` objects. It does not import files and the current CLI has no benchmark or export command; call `BenchmarkRunner`, retain its result(s), then pass them to `CSVExporter`.

Summary CSV columns, one row per result:

`algorithm,dataset_type,dataset_size,seed,warmup_runs,measured_runs,minimum_time_us,maximum_time_us,mean_time_us,median_time_us,sample_standard_deviation_us,sample_variance_us_squared,p90_time_us,p95_time_us,p99_time_us`

Raw measurements CSV columns, one row per measured trial:

`algorithm,dataset_type,dataset_size,seed,run_number,execution_time_us`

Durations consistently use microseconds (`us`); variance uses microseconds squared. Seeds that are unavailable and sample variance/deviation for a single run are empty CSV cells. Raw run numbers start at 1 for each benchmark result. CSV quoting follows the standard doubled-quote convention and fields containing commas, quotes, CR, or LF are quoted. Floating-point output uses `max_digits10` precision. Empty collections produce header-only files. Export fails explicitly on invalid result data, file creation/write errors, or an existing path; set `overwrite=true` to replace an existing file. Parent directories are not created automatically and must exist before export.

## Sorting Correctness and Comparison (Phase 3)

- Compare sorting implementations using identical copies of the same generated input. This avoids giving algorithms different values, distributions, or initial order.
- Check correctness against a `std::sort` result outside the timed region; timing must measure the selected sort operation rather than dataset copying or validation.
- Use modest input sizes when testing or eventually timing quadratic algorithms (Bubble, Insertion, Selection). Use larger datasets only with algorithms whose expected complexity makes those sizes practical.
- Record the dataset type, size, and seed in each benchmark result so an input can be regenerated for verification.
