# BenchForge

BenchForge is a modular C++17 command-line performance benchmarking toolkit designed to compare sorting algorithms, standard library data structures, approximate memory usage, and compiler optimization levels with reproducible datasets and CSV export.

> **Current Status — Phase 2 (Dataset Generation & Seeded Reproducibility):**
> Implemented: modular C++17 `DatasetType`, `DatasetConfig`, and `DatasetGenerator` APIs (`random`, `sorted`, `reverse`, `nearly_sorted`, `duplicate_heavy`), seeded reproducibility via `std::mt19937`, config integration, and Phase 1 + Phase 2 unit tests (`ctest`).
> Upcoming phases will add sorting algorithms, timing/statistics, CSV export, data structure benchmarks, memory estimation, Python/Matplotlib plotting, and multi-flag compiler comparison.

## Features

### Implemented (Phases 1–2)
- C++17 modular library (`benchforge_core`) and CLI binary (`benchforge`)
- `--help` (`-h`) and `--version` (`-V`) flags with compile-time compiler metadata
- Strongly-typed `BenchmarkConfig` with validation and JSON loading (`config/benchmark_config.json`)
- Explicit error reporting for invalid CLI arguments, malformed JSON, and unimplemented subcommands
- Seeded dataset generator (`benchforge::DatasetType`, `benchforge::DatasetConfig`, `benchforge::DatasetGenerator`) supporting `random`, `sorted`, `reverse`, `nearly_sorted`, and `duplicate_heavy` distributions with configurable sizes and seeds
- Zero-dependency unit test suites (`tests/test_phase1.cpp`, `tests/test_dataset.cpp`) registered with CTest

### Planned (Phases 3–10)
- Sorting benchmarks (`Bubble`, `Insertion`, `Selection`, `Merge`, `Quick`, `Heap`, `std::sort`) with correctness verification
- `std::chrono::steady_clock` timing engine with warm-ups, repetitions, and summary statistics (mean, median, min, max, standard deviation)
- Container benchmarks (`std::vector`, `std::list`, `std::deque`, `std::set`, `std::unordered_set`) with approximate memory reporting
- Raw CSV export, `report` summary command, Python/Matplotlib visualizations, and multi-optimization build orchestration (`-O0` to `-O3`, `-Os`)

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
│   └── benchforge/
│       ├── cli.hpp
│       ├── config.hpp
│       ├── dataset.hpp
│       ├── dataset_generator.hpp
│       └── version.hpp
├── results/
├── scripts/
├── src/
│   ├── cli.cpp
│   ├── config.cpp
│   ├── dataset.cpp
│   ├── dataset_generator.cpp
│   ├── main.cpp
│   └── version.cpp
└── tests/
    ├── test_dataset.cpp
    └── test_phase1.cpp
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
    src/cli.cpp src/config.cpp src/dataset.cpp src/dataset_generator.cpp src/version.cpp \
    src/main.cpp -o build/benchforge

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -DBENCHFORGE_VERSION='"0.1.0"' \
    src/cli.cpp src/config.cpp src/dataset.cpp src/dataset_generator.cpp src/version.cpp \
    tests/test_phase1.cpp -o build/benchforge_tests
./build/benchforge_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -DBENCHFORGE_VERSION='"0.1.0"' \
    src/dataset.cpp src/dataset_generator.cpp tests/test_dataset.cpp -o build/benchforge_dataset_tests
./build/benchforge_dataset_tests

g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude \
    src/dataset_generator.cpp tests/test_dataset_generator.cpp -o build/benchforge_dataset_generator_tests
./build/benchforge_dataset_generator_tests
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

## Planned CSV Format (Phase 5+)

When benchmark execution and CSV export are implemented in later phases, raw results will include:

`benchmark_id,category,algorithm,operation,dataset_type,dataset_size,iteration,elapsed_time,memory_estimate,compiler,compiler_version,optimization_flag,success_status`

## Limitations

- Phases 1–2 cover the CLI skeleton, configuration parser/validator, and dataset generator; benchmarking subcommands (`sort`, `structures`, `report`) intentionally return an unimplemented error until their phases are built.
- Built-in JSON configuration loading intentionally supports BenchForge's flat configuration schema rather than arbitrary nested JSON structures, avoiding external JSON dependencies.
- Memory estimates and wall-clock microbenchmarks (in upcoming phases) are subject to OS scheduling, allocator internals, cache state, and thermal behavior; see [docs/BENCHMARK_METHODOLOGY.md](docs/BENCHMARK_METHODOLOGY.md).

## Screenshots

*Benchmark result plots generated with Matplotlib will be added here in Phase 8.*

## Future Roadmap

See [docs/ROADMAP.md](docs/ROADMAP.md) for the full 10-phase incremental plan and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for module boundaries.
