#pragma once

#include <string>

#ifndef BENCHFORGE_VERSION
#define BENCHFORGE_VERSION "0.1.0"
#endif

namespace benchforge {

inline constexpr const char* kProjectName = "BenchForge";
inline constexpr const char* kExecutableName = "benchforge";
inline constexpr const char* kVersion = BENCHFORGE_VERSION;

/// Returns the formatted project name and semantic version string.
std::string version_string();

/// Returns the detected C++ compiler name at compile time.
std::string compiler_name();

/// Returns the detected C++ compiler version string at compile time.
std::string compiler_version();

} // namespace benchforge
