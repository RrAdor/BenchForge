# Benchmark methodology
- Use `std::chrono::steady_clock`.
- Run warm-up and repeated measurements.
- Keep raw measurements and report median, mean, min, and max (standard deviation is not currently calculated).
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

Warm-ups are executed and correctness-checked to exercise the code before measurement, but their durations are discarded. The result retains only measured durations in microseconds, plus run counts and min/max/arithmetic mean/median computed from those durations. The runner compares each output with an independently sorted reference after stopping the clock; an incorrect result raises an error rather than being reported as a successful timing.

Excluding dataset copying focuses the reported value on the sort callback and guarantees that each run begins with the same original values/order. This is useful for algorithm comparisons but is not a measurement of end-to-end application cost: callers interested in copying or input preparation should measure those as separate operations.

Microbenchmarks have limits. Clock resolution and callback/dispatch overhead can be significant for tiny inputs; OS scheduling, competing processes, cache and branch-predictor state, CPU frequency scaling, thermal throttling, compiler optimization, and library/compiler versions all influence results. Warm-ups do not eliminate these effects. Use enough repetitions, compare distributions and raw measurements, record environment details, and avoid treating results from one machine or run as universal performance claims.

## Sorting Correctness and Comparison (Phase 3)

- Compare sorting implementations using identical copies of the same generated input. This avoids giving algorithms different values, distributions, or initial order.
- Check correctness against a `std::sort` result outside any future timed region; timing must measure the selected sort operation rather than dataset copying or validation.
- Use modest input sizes when testing or eventually timing quadratic algorithms (Bubble, Insertion, Selection). Use larger datasets only with algorithms whose expected complexity makes those sizes practical.
- Record the dataset type, size, and seed with future results so an input can be regenerated for verification.
