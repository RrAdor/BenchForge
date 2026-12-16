# BenchForge

BenchForge is a modular C++17 command-line performance benchmarking toolkit designed to compare sorting algorithms, standard library data structures, approximate memory usage, and compiler optimization levels with reproducible datasets and CSV export.

> **Current Status — Phase 5 (Statistical Analysis & CSV Export):**
> Implemented: dataset generation, seven ascending sort implementations, a reusable `steady_clock` runner, statistical summaries, and separate summary/raw CSV export.
> Upcoming phases will add data structure benchmarks, memory estimation, Python/Matplotlib plotting, and multi-flag compiler comparison.

## Features

### Implemented (Phases 1–5)
- C++17 modular library (`benchforge_core`) and CLI binary (`benchforge`)
- `--help` (`-h`) and `--version` (`-V`) flags with compile-time compiler metadata
- Strongly-typed `BenchmarkConfig` with validation and JSON loading (`config/benchmark_config.json`)
- Explicit error reporting for invalid CLI arguments, malformed JSON, and unimplemented subcommands
- Seeded dataset generator (`benchforge::DatasetType`, `benchforge::DatasetConfig`, `benchforge::DatasetGenerator`) supporting `random`, `sorted`, `reverse`, `nearly_sorted`, and `duplicate_heavy` distributions with configurable sizes and seeds
- Header-only sorting algorithms under `benchforge::algorithms`, with a separate `benchforge::run_sort()` registry for dispatch
- Reusable benchmark runner recording raw microsecond timings, min/max/average/median, and dataset metadata
- Shared statistics calculations: min/max/mean/median, sample variance and standard deviation, and P90/P95/P99
- Separate summary and raw-measurement CSV exporters with escaping, precision, and opt-in overwrites
- Zero-dependency unit test suites for Phase 1, dataset generation, sorting, benchmarking, statistics, and CSV export registered with CTest

### Planned (Phases 6–10)
- Container benchmarks (`std::vector`, `std::list`, `std::deque`, `std::set`, `std::unordered_set`) with approximate memory reporting
- `report` summary command, Python/Matplotlib visualizations, and multi-optimization build orchestration (`-O0` to `-O3`, `-Os`)

## Project Structure

```text
BenchForge/
├── CMakeLists.txt
├── config/
│   └── benchmark_config.json
├── docs/
│   ├── ARCHITECTURE.md
│   ├── BENCHMARK_METHODOLOGY.md
│   └── ROADMAP.md
├── include/
│   ├── algorithms/
│   │   ├── bubble_sort.hpp
│   │   ├── heap_sort.hpp
│   │   ├── insertion_sort.hpp
│   │   ├── merge_sort.hpp
│   │   ├── quick_sort.hpp
│   │   └── selection_sort.hpp
│   └── benchforge/
│       ├── benchmark_result.hpp
│       ├── benchmark_runner.hpp
│       ├── cli.hpp
│       ├── config.hpp
│       ├── csv_exporter.hpp
│       ├── dataset.hpp
│       ├── dataset_generator.hpp
│       ├── statistics.hpp
│       ├── sorting_benchmarks.hpp
│       └── version.hpp
├── results/
├── scripts/
├── src/
│   ├── benchmark_runner.cpp
│   ├── cli.cpp
│   ├── config.cpp
│   ├── csv_exporter.cpp
│   ├── dataset.cpp
│   ├── dataset_generator.cpp
│   ├── main.cpp
│   ├── sorting_benchmarks.cpp
│   ├── statistics.cpp
│   └── version.cpp
└── tests/
    ├── test_benchmark_runner.cpp
    ├── test_csv_exporter.cpp
    ├── test_dataset.cpp
    ├── test_dataset_generator.cpp
    ├── test_phase1.cpp
    ├── test_sorting.cpp
    └── test_statistics.cpp
```

## Installation & Build Instructions

### Prerequisites
- Linux (or compatible POSIX environment)
- C++17 compiler (`g++` >= 7 or `clang++` >= 5)
- `cmake` >= 3.16 (recommended)
- Python 3 + Matplotlib (required in Phase 8 for plotting scripts)

### Build with CMake
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Direct `g++` Build (if CMake is not installed)
```bash
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -DBENCHFORGE_VERSION='"0.1.0"' \
    src/benchmark_runner.cpp src/cli.cpp src/config.cpp src/csv_exporter.cpp src/dataset.cpp src/dataset_generator.cpp src/sorting_benchmarks.cpp src/statistics.cpp \
    src/version.cpp \
    src/main.cpp -o build/benchforge

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -DBENCHFORGE_VERSION='"0.1.0"' \
    src/cli.cpp src/config.cpp src/dataset.cpp src/dataset_generator.cpp src/sorting_benchmarks.cpp \
    src/version.cpp \
    tests/test_phase1.cpp -o build/benchforge_tests
./build/benchforge_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -DBENCHFORGE_VERSION='"0.1.0"' \
    src/dataset.cpp src/dataset_generator.cpp tests/test_dataset.cpp -o build/benchforge_dataset_tests
./build/benchforge_dataset_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/dataset_generator.cpp tests/test_dataset_generator.cpp -o build/benchforge_dataset_generator_tests
./build/benchforge_dataset_generator_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/dataset.cpp src/dataset_generator.cpp src/sorting_benchmarks.cpp tests/test_sorting.cpp \
    -o build/benchforge_sorting_tests
./build/benchforge_sorting_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/benchmark_runner.cpp src/dataset.cpp src/dataset_generator.cpp src/sorting_benchmarks.cpp src/statistics.cpp \
    tests/test_benchmark_runner.cpp -o build/benchforge_benchmark_runner_tests
./build/benchforge_benchmark_runner_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/statistics.cpp tests/test_statistics.cpp -o build/benchforge_statistics_tests
./build/benchforge_statistics_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/csv_exporter.cpp src/statistics.cpp tests/test_csv_exporter.cpp \
    -o build/benchforge_csv_exporter_tests
./build/benchforge_csv_exporter_tests
```

## Usage & CLI Examples

Currently available CLI commands:

```bash
./build/benchforge --help
./build/benchforge --version
./build/benchforge --show-config
./build/benchforge --config config/benchmark_config.json
./build/benchforge --config config/benchmark_config.json --show-config
```

## Dataset Generation

The reusable generator creates `std::vector<int>` data independently of benchmark timing. Configure the dataset type, size, seed, and relevant value or perturbation settings with `DatasetConfig`; the same configuration and seed produce the same dataset.

Supported types:

- `DatasetType::Random`: uniform integers from the inclusive `[min_value, max_value]` range.
- `DatasetType::Sorted` and `DatasetType::ReverseSorted`: ascending or descending sequences from `0` to `size - 1`.
- `DatasetType::NearlySorted`: ascending sequence with a configurable percentage of local swaps.
- `DatasetType::DuplicateHeavy`: values sampled from a configurable small pool within the configured value range.

Example C++ usage:

```cpp
#include "benchforge/dataset_generator.hpp"

benchforge::DatasetConfig config;
config.type = benchforge::DatasetType::Random;
config.size = 20;
config.seed = 42;
const std::vector<int> values = benchforge::generate_dataset(config);
```

An equivalent object-oriented call is `benchforge::DatasetGenerator(config).generate()`. Invalid ranges, duplicate pool sizes, and swap percentages throw `std::invalid_argument`. The existing CLI has no dataset subcommand yet; CLI integration remains optional and does not affect the generator API.

## Sorting Algorithms

Each algorithm is a header-only function in `benchforge::algorithms`, accepts a `std::vector<int>&`, and sorts in ascending order. The independent dispatcher `benchforge::run_sort()` selects an implementation using `SortingAlgorithm`; sorting code contains no timing logic.

| Algorithm | Best time | Average time | Worst time | Additional space |
|---|---:|---:|---:|---:|
| Bubble Sort (early exit) | O(n) | O(n^2) | O(n^2) | O(1) |
| Insertion Sort | O(n) | O(n^2) | O(n^2) | O(1) |
| Selection Sort | O(n^2) | O(n^2) | O(n^2) | O(1) |
| Merge Sort | O(n log n) | O(n log n) | O(n log n) | O(n) |
| Quick Sort (three-way partition) | O(n log n) | O(n log n) | O(n^2) | O(log n) stack |
| Heap Sort | O(n log n) | O(n log n) | O(n log n) | O(1) |
| Standard Library (`std::sort`) | O(n log n) | O(n log n) | O(n log n) comparisons | Implementation-dependent (commonly O(log n)) |

Quick Sort recurses only on the smaller partition to bound stack depth; this does not remove its O(n^2) worst-case time. `std::sort` has a standard O(n log n) comparison bound; its internal storage strategy is library-dependent.

Example:

```cpp
#include "benchforge/sorting_benchmarks.hpp"

#include <vector>

std::vector<int> values{8, -2, 5, 5, 0};
benchforge::run_sort(benchforge::SortingAlgorithm::Quick, values);
// values is now {-2, 0, 5, 5, 8}
```

Individual implementations can also be called directly, for example by including `algorithms/merge_sort.hpp` and using `benchforge::algorithms::merge_sort(values)`. Tests compare every implementation with `std::sort` on common edge cases and Phase 2 dataset types.

## Benchmarking

`BenchmarkRunner` accepts any named sorting callback and a pre-generated dataset, or dispatches a registered `SortingAlgorithm`. Its `DatasetConfig` overload generates the input once before any trial. Each trial copies that original input before timing, calls the sort callback between two `std::chrono::steady_clock` reads, and checks the resulting values against a sorted reference after timing. Warm-up calls are validated but excluded from the raw timing vector and all statistics.

```cpp
#include "benchforge/benchmark_runner.hpp"

benchforge::DatasetConfig config;
config.type = benchforge::DatasetType::Random;
config.size = 1000;
config.seed = 42;

const benchforge::BenchmarkResult result =
    benchforge::BenchmarkRunner(2, 10).run(benchforge::SortingAlgorithm::Quick, config);
// result.execution_times_microseconds contains only the 10 measured trials.
```

The result records algorithm and dataset metadata, optional seed, run counts, raw microsecond measurements, and minimum, maximum, average, and median times. Copying is excluded so the measurements focus on the sort operation rather than input preparation; this also provides every trial with an identical unsorted input. As with other microbenchmarks, timer and callback overhead, scheduling, cache state, CPU frequency, compiler settings, and thermal conditions can affect short measurements. Compare repeated runs in controlled conditions and do not interpret a single result as a general performance guarantee.

## Statistical Analysis and CSV Export

The shared `calculate_statistics()` function calculates minimum, maximum, arithmetic mean, median, sample variance, sample standard deviation, and P90/P95/P99 without modifying the input. The benchmark runner uses these same calculations to populate `BenchmarkResult`. Sample variance is `sum((x - mean)^2) / (n - 1)`; sample standard deviation is its square root. Both are undefined for fewer than two measurements and are left blank in summary CSV. Percentiles use linear interpolation at rank `p * (n - 1)` after sorting a copy of the input.

`CSVExporter` writes summary and raw measurements to separate files. Summary output contains one row per `BenchmarkResult`; raw output contains one row per measured run with a 1-based run number. All durations use microseconds (`_us`); variance uses squared microseconds (`_us_squared`). Headers are included, CSV fields escape commas/quotes/newlines, and floating-point values use round-trip precision. Empty result collections produce a header-only file.

```cpp
#include "benchforge/benchmark_runner.hpp"
#include "benchforge/csv_exporter.hpp"

#include <vector>

benchforge::DatasetConfig config;
config.type = benchforge::DatasetType::Random;
config.size = 10000;
config.seed = 42;
const auto result =
    benchforge::BenchmarkRunner(2, 30).run(benchforge::SortingAlgorithm::Quick, config);
const std::vector<benchforge::BenchmarkResult> results{result};
benchforge::CSVExporter::write_summary_csv("results/benchmark_summary.csv", results);
benchforge::CSVExporter::write_raw_measurements_csv("results/benchmark_raw.csv", results);
```

The `results/` directory must already exist. Existing files are not overwritten unless the optional `overwrite` argument is `true` (for example, `write_summary_csv(path, results, true)`). The current CLI does not execute benchmarks or import CSV files; use the library API to run a benchmark and export its `BenchmarkResult` directly. The two example paths above locate the generated files.

## Limitations

- Phases 1–5 cover the CLI skeleton, configuration parser/validator, dataset generator, sorting algorithms, benchmark runner, statistics, and CSV export; CLI benchmark/export commands and CSV import remain unimplemented.
- Built-in JSON configuration loading intentionally supports BenchForge's flat configuration schema rather than arbitrary nested JSON structures, avoiding external JSON dependencies.
- Memory estimates and wall-clock microbenchmarks are subject to OS scheduling, allocator internals, cache state, and thermal behavior; see [docs/BENCHMARK_METHODOLOGY.md](docs/BENCHMARK_METHODOLOGY.md).

## Screenshots

*Benchmark result plots generated with Matplotlib will be added here in Phase 8.*

## Future Roadmap

See [docs/ROADMAP.md](docs/ROADMAP.md) for the full 10-phase incremental plan and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for module boundaries.
