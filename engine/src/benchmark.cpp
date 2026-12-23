#include "flux/benchmark.hpp"

#include <chrono>
#include <limits>
#include <stdexcept>

namespace flux {

void validateBenchmarkConfig(const BenchmarkConfig& config) {
    validateConfig(config.simulation);
    if (config.steps == 0) {
        throw std::invalid_argument("benchmark steps must be at least 1");
    }
    if (config.repetitions == 0) {
        throw std::invalid_argument("benchmark repetitions must be at least 1");
    }
}

BenchmarkResult runBenchmark(const BenchmarkConfig& config) {
    validateBenchmarkConfig(config);

    BenchmarkResult result{};
    result.particleCount = config.simulation.particleCount;
    result.steps = config.steps;
    result.repetitions = config.repetitions;
    result.warmupSteps = config.warmupSteps;
    result.bestWallTimeSeconds = std::numeric_limits<double>::infinity();

    using Clock = std::chrono::steady_clock;

    for (std::size_t repetition = 0; repetition < config.repetitions; ++repetition) {
        Simulation simulation(config.simulation);
        for (std::size_t i = 0; i < config.warmupSteps; ++i) {
            simulation.step();
        }

        const auto start = Clock::now();
        for (std::size_t i = 0; i < config.steps; ++i) {
            simulation.step();
        }
        const auto end = Clock::now();

        const double seconds = std::chrono::duration<double>(end - start).count();
        // Treat zero elapsed time (possible on coarse clocks) as not better than
        // a measured value, but keep it as a fallback.
        if (seconds < result.bestWallTimeSeconds) {
            result.bestWallTimeSeconds = seconds;
        }
    }

    const double safeSeconds =
        result.bestWallTimeSeconds > 0.0 ? result.bestWallTimeSeconds : 1e-9;
    result.stepsPerSecond =
        static_cast<double>(config.steps) / safeSeconds;
    result.particleUpdatesPerSecond =
        static_cast<double>(config.steps) *
        static_cast<double>(config.simulation.particleCount) / safeSeconds;
    return result;
}

}  // namespace flux
