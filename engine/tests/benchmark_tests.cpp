#include "test_framework.hpp"

#include "flux/benchmark.hpp"

#include <stdexcept>

FLUX_TEST(benchmark_reports_configured_sizes_and_positive_throughput) {
    flux::BenchmarkConfig config{};
    config.simulation.particleCount = 256;
    config.steps = 20;
    config.warmupSteps = 2;
    config.repetitions = 2;
    const flux::BenchmarkResult result = flux::runBenchmark(config);

    REQUIRE_EQ(result.particleCount, static_cast<std::size_t>(256));
    REQUIRE_EQ(result.steps, static_cast<std::size_t>(20));
    REQUIRE_EQ(result.repetitions, static_cast<std::size_t>(2));
    REQUIRE_EQ(result.warmupSteps, static_cast<std::size_t>(2));
    REQUIRE(result.bestWallTimeSeconds > 0.0);
    REQUIRE(result.stepsPerSecond > 0.0);
    REQUIRE(result.particleUpdatesPerSecond > 0.0);
}

FLUX_TEST(benchmark_rejects_invalid_settings) {
    flux::BenchmarkConfig config{};
    config.steps = 0;
    REQUIRE_THROWS(flux::runBenchmark(config), std::invalid_argument);

    config = flux::BenchmarkConfig{};
    config.repetitions = 0;
    REQUIRE_THROWS(flux::runBenchmark(config), std::invalid_argument);

    config = flux::BenchmarkConfig{};
    config.simulation.particleCount = 0;
    REQUIRE_THROWS(flux::runBenchmark(config), std::invalid_argument);
}
