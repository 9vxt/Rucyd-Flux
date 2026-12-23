#pragma once

#include "flux/simulation.hpp"

#include <cstddef>

namespace flux {

/// Settings for a single-threaded CPU benchmark.
struct BenchmarkConfig {
    SimulationConfig simulation{};
    std::size_t steps{300};
    std::size_t warmupSteps{30};
    std::size_t repetitions{3};
};

/// Measured result of a benchmark run. Times come from std::chrono::steady_clock.
struct BenchmarkResult {
    std::size_t particleCount{0};
    std::size_t steps{0};
    std::size_t repetitions{0};
    std::size_t warmupSteps{0};
    double bestWallTimeSeconds{0.0};
    double stepsPerSecond{0.0};
    double particleUpdatesPerSecond{0.0};
};

/// Throws std::invalid_argument for invalid steps, warmup, or repetitions.
void validateBenchmarkConfig(const BenchmarkConfig& config);

/// Run the benchmark and keep the fastest repetition.
BenchmarkResult runBenchmark(const BenchmarkConfig& config);

}  // namespace flux
