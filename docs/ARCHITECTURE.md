# Architecture

BenchForge separates CLI parsing, configuration management, dataset generation, algorithm implementations, timing/statistics, memory estimation, and CSV export into distinct modules with clear dependency boundaries.

## Design Principles

- **No mutable global state**: Configuration and parsed CLI options are passed explicitly via value objects (`BenchmarkConfig`, `CliOptions`).
- **Library + thin executable split**: Core logic compiles into the `benchforge_core` static library so both `src/main.cpp` and unit tests in `tests/` exercise identical code without duplicating `main()`.
- **RAII and explicit error handling**: File streams and test fixtures rely on RAII, and configuration/CLI operations return structured results (`ConfigResult`, `CliOptions`) with explicit error messages instead of silently failing.
- **No fake placeholders**: Unimplemented subcommands (`sort`, `structures`, `report`) fail cleanly with a clear Phase 1 status message until implemented.

## Phase 1–2 Module Layout

- `include/benchforge/version.hpp`, `src/version.cpp`
  - Project name, semantic version, and compile-time compiler identification (`compiler_name()`, `compiler_version()`).
- `include/benchforge/dataset.hpp`, `src/dataset.cpp`
  - `DatasetType` enum (`Random`, `Sorted`, `ReverseSorted`, `NearlySorted`, `DuplicateHeavy`), canonical string conversion/parsing (`to_string()`, `parse_dataset_type()`), `DatasetSpec` validation (`validate_dataset_spec()`), and `generate_dataset()` producing reproducible `std::vector<int>` datasets completely independent of timing logic.
- `include/benchforge/dataset_generator.hpp`, `src/dataset_generator.cpp`
  - Reusable `DatasetConfig` and `DatasetGenerator` interface for random, ascending, descending, nearly sorted, and duplicate-heavy `std::vector<int>` data. The generator validates applicable settings and uses a local `std::mt19937` engine seeded from the configuration. The existing `DatasetSpec` API delegates generation to this module; it has no dependency on the CLI or benchmark timer.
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

## Dependency Direction

```text
src/main.cpp  ──▶  benchforge::cli  ──▶  benchforge::config  ──▶  benchforge::dataset
                                    └──▶ benchforge::version
```

Planned modules (`algorithms/`, `benchmark`, `statistics`, `memory`, `csv_exporter`, `report`) will plug cleanly behind `benchforge::cli` in subsequent phases while consuming `benchforge::dataset` outside measured timing intervals.
