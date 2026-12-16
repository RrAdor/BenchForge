# Architecture

BenchForge separates CLI parsing, configuration management, dataset generation, algorithm implementations, timing/statistics, memory estimation, and CSV export into distinct modules with clear dependency boundaries.

## Design Principles

- **No mutable global state**: Configuration and parsed CLI options are passed explicitly via value objects (`BenchmarkConfig`, `CliOptions`).
- **Library + thin executable split**: Core logic compiles into the `benchforge_core` static library so both `src/main.cpp` and unit tests in `tests/` exercise identical code without duplicating `main()`.
- **RAII and explicit error handling**: File streams and test fixtures rely on RAII, and configuration/CLI operations return structured results (`ConfigResult`, `CliOptions`) with explicit error messages instead of silently failing.
- **No fake placeholders**: Unimplemented subcommands (`sort`, `structures`, `report`) fail cleanly with an explicit not-implemented message until their corresponding command phases are complete.

## Phase 1–5 Module Layout

- `include/benchforge/version.hpp`, `src/version.cpp`
  - Project name, semantic version, and compile-time compiler identification (`compiler_name()`, `compiler_version()`).
- `include/benchforge/dataset.hpp`, `src/dataset.cpp`
  - `DatasetType` enum (`Random`, `Sorted`, `ReverseSorted`, `NearlySorted`, `DuplicateHeavy`), canonical string conversion/parsing (`to_string()`, `parse_dataset_type()`), `DatasetSpec` validation (`validate_dataset_spec()`), and `generate_dataset()` producing reproducible `std::vector<int>` datasets completely independent of timing logic.
- `include/benchforge/dataset_generator.hpp`, `src/dataset_generator.cpp`
  - Reusable `DatasetConfig` and `DatasetGenerator` interface for random, ascending, descending, nearly sorted, and duplicate-heavy `std::vector<int>` data. The generator validates applicable settings and uses a local `std::mt19937` engine seeded from the configuration. The existing `DatasetSpec` API delegates generation to this module; it has no dependency on the CLI or benchmark timer.
- `include/algorithms/*.hpp`
  - Header-only implementations for bubble, insertion, selection, merge, quick, and heap sort. Each accepts `std::vector<int>&` and sorts in ascending order; these functions do not know about datasets, CLI parsing, or timing.
- `include/benchforge/sorting_benchmarks.hpp`, `src/sorting_benchmarks.cpp`
  - `SortingAlgorithm` registry, name conversion/parsing, and `run_sort()` dispatcher. The dispatcher connects a selected algorithm to its implementation without mixing registration or future orchestration into individual algorithm headers.
- `include/benchforge/benchmark_result.hpp`, `include/benchforge/benchmark_runner.hpp`, `src/benchmark_runner.cpp`
  - `BenchmarkResult` retains algorithm and dataset metadata, optional seed, run counts, raw microsecond durations, and statistical summaries. `BenchmarkRunner` accepts a generic sorting callback or the existing sorting registry, generates a dataset once through `DatasetConfig`, and delegates summary calculations to the shared statistics module.
- `include/benchforge/statistics.hpp`, `src/statistics.cpp`
  - Independent calculation of minimum, maximum, mean, median, sample variance, sample standard deviation, and interpolated percentiles. Empty inputs have undefined optional metrics; sample dispersion is undefined for fewer than two values.
- `include/benchforge/csv_exporter.hpp`, `src/csv_exporter.cpp`
  - Writes summary rows or raw per-run rows from `BenchmarkResult`, with escaped CSV fields, microsecond units, round-trip floating-point precision, explicit write errors, and opt-in overwrite. This module has no sorting or timing dependency.
- `include/benchforge/config.hpp`, `src/config.cpp`
  - `BenchmarkConfig` schema, default configuration, invariant validation (`validate_config()`, delegating dataset type validation to `parse_dataset_type()`), human-readable formatting (`format_config()`), and standard-library JSON config loading (`load_config_from_file()`).
- `include/benchforge/cli.hpp`, `src/cli.cpp`
  - Argument parsing (`parse_cli_args()`), help/version formatting, and stream-injectable execution (`run_cli()`).
- `src/main.cpp`
  - Minimal entry point forwarding `argc`/`argv` and standard streams into `benchforge::run_cli()`.
- `tests/test_phase1.cpp`, `tests/test_dataset.cpp`
  - Standalone C++17 unit tests verifying config defaults, validation, JSON parsing/error cases, CLI behavior, and all dataset generation distributions/edge cases.
- `tests/test_dataset_generator.cpp`
  - Standalone tests for the reusable generator, including seed reproducibility, input validation, and empty/single/large datasets.
- `tests/test_sorting.cpp`
  - Compares all seven sorting choices against `std::sort` over edge cases, Phase 2 dataset types, and appropriately sized random data.
- `tests/test_benchmark_runner.cpp`
  - Checks timing result shape, warm-up exclusion, metadata, callback and registry integration, correctness validation, edge cases, and invalid inputs.
- `tests/test_statistics.cpp`
  - Verifies empty/single/multiple samples, dispersion formulas, percentile interpolation, input preservation, and invalid values.
- `tests/test_csv_exporter.cpp`
  - Verifies CSV schemas and row counts, raw and summary output, escaping, precision, empty results, overwrite policy, and file errors.

## Dependency Direction

```text
src/main.cpp  ──▶  benchforge::cli  ──▶  benchforge::config  ──▶  benchforge::dataset
                                    └──▶ benchforge::version
```

Future modules (`memory`, `report`) can consume `BenchmarkResult` and its raw measurements without changing the dataset generator or sorting algorithms. The current CLI does not run benchmarks or import CSV; callers use the library runner and exporter directly.

## Sorting and Future Benchmark Integration

The algorithm headers are independent and header-only. The sorting registry provides a stable selection point for callers that need to choose an implementation by enum or parsed name. `BenchmarkRunner` generates or accepts one source dataset, makes each trial's working copy before timing, invokes the callback between steady-clock reads, and checks the sorted output after timing.

```text
BenchmarkRunner ──────────▶ DatasetGenerator ──▶ input dataset
          │
          └──▶ run_sort() ──▶ selected benchforge::algorithms implementation
          │
          └──▶ statistics ──▶ BenchmarkResult ──▶ CSVExporter
```
