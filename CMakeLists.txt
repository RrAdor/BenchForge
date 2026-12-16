cmake_minimum_required(VERSION 3.16)

project(
    BenchForge
    VERSION 0.1.0
    DESCRIPTION "Modular C++17 performance benchmarking toolkit"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BENCHFORGE_BUILD_TESTS "Build BenchForge unit tests" ON)
option(BENCHFORGE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(benchforge_core STATIC
    src/benchmark_runner.cpp
    src/cli.cpp
    src/config.cpp
    src/csv_exporter.cpp
    src/dataset.cpp
    src/dataset_generator.cpp
    src/sorting_benchmarks.cpp
    src/statistics.cpp
    src/version.cpp
)

target_include_directories(benchforge_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(benchforge_core
    PUBLIC
        BENCHFORGE_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(benchforge_core PRIVATE /W4)
    if(BENCHFORGE_WARNINGS_AS_ERRORS)
        target_compile_options(benchforge_core PRIVATE /WX)
    endif()
else()
    target_compile_options(benchforge_core PRIVATE -Wall -Wextra -Wpedantic)
    if(BENCHFORGE_WARNINGS_AS_ERRORS)
        target_compile_options(benchforge_core PRIVATE -Werror)
    endif()
endif()

add_executable(benchforge
    src/main.cpp
)

target_link_libraries(benchforge
    PRIVATE
        benchforge_core
)

if(BENCHFORGE_BUILD_TESTS)
    enable_testing()

    add_executable(benchforge_tests
        tests/test_phase1.cpp
    )

    target_link_libraries(benchforge_tests
        PRIVATE
            benchforge_core
    )

    add_executable(benchforge_dataset_tests
        tests/test_dataset.cpp
    )

    target_link_libraries(benchforge_dataset_tests
        PRIVATE
            benchforge_core
    )

    add_executable(benchforge_dataset_generator_tests
        tests/test_dataset_generator.cpp
    )

    target_link_libraries(benchforge_dataset_generator_tests
        PRIVATE
            benchforge_core
    )

    add_executable(benchforge_sorting_tests
        tests/test_sorting.cpp
    )

    target_link_libraries(benchforge_sorting_tests
        PRIVATE
            benchforge_core
    )

    add_executable(benchforge_benchmark_runner_tests
        tests/test_benchmark_runner.cpp
    )

    target_link_libraries(benchforge_benchmark_runner_tests
        PRIVATE
            benchforge_core
    )

    add_executable(benchforge_statistics_tests
        tests/test_statistics.cpp
    )

    target_link_libraries(benchforge_statistics_tests
        PRIVATE
            benchforge_core
    )

    add_executable(benchforge_csv_exporter_tests
        tests/test_csv_exporter.cpp
    )

    target_link_libraries(benchforge_csv_exporter_tests
        PRIVATE
            benchforge_core
    )

    foreach(test_target IN ITEMS
            benchforge_tests
            benchforge_dataset_tests
            benchforge_dataset_generator_tests
            benchforge_sorting_tests
            benchforge_benchmark_runner_tests
            benchforge_statistics_tests
            benchforge_csv_exporter_tests)
        if(MSVC)
            target_compile_options(${test_target} PRIVATE /W4)
            if(BENCHFORGE_WARNINGS_AS_ERRORS)
                target_compile_options(${test_target} PRIVATE /WX)
            endif()
        else()
            target_compile_options(${test_target} PRIVATE -Wall -Wextra -Wpedantic)
            if(BENCHFORGE_WARNINGS_AS_ERRORS)
                target_compile_options(${test_target} PRIVATE -Werror)
            endif()
        endif()
    endforeach()

    add_test(
        NAME benchforge_phase1_tests
        COMMAND benchforge_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(
        NAME benchforge_dataset_tests
        COMMAND benchforge_dataset_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(
        NAME benchforge_dataset_generator_tests
        COMMAND benchforge_dataset_generator_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(
        NAME benchforge_sorting_tests
        COMMAND benchforge_sorting_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(
        NAME benchforge_benchmark_runner_tests
        COMMAND benchforge_benchmark_runner_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(
        NAME benchforge_statistics_tests
        COMMAND benchforge_statistics_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_test(
        NAME benchforge_csv_exporter_tests
        COMMAND benchforge_csv_exporter_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()
