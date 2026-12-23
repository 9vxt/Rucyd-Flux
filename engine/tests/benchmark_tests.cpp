#include "test_framework.hpp"

#include "flux/benchmark.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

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

FLUX_TEST(benchmark_reports_median_and_variability) {
    flux::BenchmarkConfig config{};
    config.simulation.particleCount = 512;
    config.steps = 30;
    config.warmupSteps = 2;
    config.repetitions = 4;
    const flux::BenchmarkResult result = flux::runBenchmark(config);

    REQUIRE(result.medianWallTimeSeconds > 0.0);
    REQUIRE(result.meanWallTimeSeconds > 0.0);
    REQUIRE(result.minWallTimeSeconds > 0.0);
    REQUIRE(result.maxWallTimeSeconds > 0.0);
    REQUIRE(result.stdDevWallTimeSeconds >= 0.0);
    REQUIRE(std::isfinite(result.stdDevWallTimeSeconds));
    REQUIRE(result.bestWallTimeSeconds == result.minWallTimeSeconds);
    REQUIRE(result.minWallTimeSeconds <= result.medianWallTimeSeconds);
    REQUIRE(result.medianWallTimeSeconds <= result.maxWallTimeSeconds);
    REQUIRE(result.meanWallTimeSeconds >= result.minWallTimeSeconds);
    REQUIRE(result.meanWallTimeSeconds <= result.maxWallTimeSeconds);
    REQUIRE(std::isfinite(result.stateChecksum));
    REQUIRE((result.layout) == flux::ParticleLayout::AoS);
    REQUIRE_EQ(result.threadCount, static_cast<std::size_t>(1));
    REQUIRE_EQ(result.memoryBytes,
               static_cast<std::size_t>(512 * sizeof(flux::Particle)));
    REQUIRE_NEAR(result.memoryBytesPerParticle,
                 static_cast<double>(sizeof(flux::Particle)), 0.0);
}

FLUX_TEST(benchmark_layouts_and_thread_counts_agree_on_state) {
    flux::BenchmarkConfig config{};
    config.simulation.particleCount = 1024;
    config.simulation.seed = 2024;
    config.steps = 40;
    config.warmupSteps = 5;
    config.repetitions = 2;

    flux::BenchmarkResult aos1 = flux::runBenchmark(config);

    config.simulation.layout = flux::ParticleLayout::SoA;
    flux::BenchmarkResult soa1 = flux::runBenchmark(config);

    config.simulation.threadCount = 3;
    flux::BenchmarkResult soa3 = flux::runBenchmark(config);

    config.simulation.layout = flux::ParticleLayout::AoS;
    flux::BenchmarkResult aos3 = flux::runBenchmark(config);

    REQUIRE_NEAR(aos1.stateChecksum, soa1.stateChecksum, 0.0);
    REQUIRE_NEAR(aos1.stateChecksum, soa3.stateChecksum, 0.0);
    REQUIRE_NEAR(aos1.stateChecksum, aos3.stateChecksum, 0.0);
    REQUIRE_EQ(aos1.memoryBytes, soa1.memoryBytes);
    REQUIRE_EQ(soa3.threadCount, static_cast<std::size_t>(3));
    REQUIRE(soa3.particleUpdatesPerSecond > 0.0);
    REQUIRE(aos3.particleUpdatesPerSecond > 0.0);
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

    config = flux::BenchmarkConfig{};
    config.simulation.threadCount = 0;
    REQUIRE_THROWS(flux::runBenchmark(config), std::invalid_argument);
}

FLUX_TEST(spatial_benchmark_matches_brute_force) {
    flux::SpatialBenchmarkConfig config{};
    config.simulation.particleCount = 1024;
    config.simulation.seed = 4242;
    config.warmupSteps = 5;
    config.queryCount = 200;
    config.queryRadius = 0.05;
    config.cellSize = 0.05;
    config.repetitions = 2;
    const flux::SpatialBenchmarkResult result = flux::runSpatialBenchmark(config);

    REQUIRE_EQ(result.particleCount, static_cast<std::size_t>(1024));
    REQUIRE_EQ(result.queryCount, static_cast<std::size_t>(200));
    REQUIRE(result.resultsMatchBruteForce);
    REQUIRE(result.gridBuildSeconds > 0.0);
    REQUIRE(result.gridSeconds > 0.0);
    REQUIRE(result.bruteForceSeconds > 0.0);
    REQUIRE(result.gridSpeedup > 0.0);
    REQUIRE(result.totalMatches > 0);
}

FLUX_TEST(spatial_benchmark_validates_settings) {
    flux::SpatialBenchmarkConfig config{};
    config.queryCount = 0;
    REQUIRE_THROWS(flux::runSpatialBenchmark(config), std::invalid_argument);

    config = flux::SpatialBenchmarkConfig{};
    config.queryRadius = -0.1;
    REQUIRE_THROWS(flux::runSpatialBenchmark(config), std::invalid_argument);

    config = flux::SpatialBenchmarkConfig{};
    config.cellSize = 0.0;
    REQUIRE_THROWS(flux::runSpatialBenchmark(config), std::invalid_argument);

    config = flux::SpatialBenchmarkConfig{};
    config.repetitions = 0;
    REQUIRE_THROWS(flux::runSpatialBenchmark(config), std::invalid_argument);

    config = flux::SpatialBenchmarkConfig{};
    config.simulation.particleCount = 0;
    REQUIRE_THROWS(flux::runSpatialBenchmark(config), std::invalid_argument);
}

FLUX_TEST(environment_reports_machine_and_build_facts) {
    const flux::BenchmarkEnvironment env = flux::collectEnvironment();
    REQUIRE(!env.os.empty());
    REQUIRE(!env.cpu.empty());
    REQUIRE(!env.compiler.empty());
    REQUIRE(!env.buildType.empty());
    REQUIRE(env.hardwareThreads >= 1);
    REQUIRE(env.compiler.find("unknown") == std::string::npos);
    REQUIRE(env.buildType != "unknown");
}

FLUX_TEST(suite_runs_all_comparisons_and_serializes_json) {
    flux::BenchmarkSuiteConfig config{};
    config.simulation.particleCount = 128;
    config.simulation.seed = 99;
    config.steps = 5;
    config.warmupSteps = 1;
    config.repetitions = 1;
    config.threadCounts = {1, 2};
    config.historyRuns = 2;
    config.spatial.queryCount = 30;
    config.spatial.repetitions = 1;
    const flux::BenchmarkSuiteResult suite = flux::runBenchmarkSuite(config);

    REQUIRE_EQ(suite.results.size(), static_cast<std::size_t>(4));
    REQUIRE_EQ(suite.history.size(), static_cast<std::size_t>(2));
    REQUIRE(suite.spatial.resultsMatchBruteForce);
    REQUIRE((suite.results[0].layout) == flux::ParticleLayout::AoS);
    REQUIRE_EQ(suite.results[0].threadCount, static_cast<std::size_t>(1));
    REQUIRE((suite.results[1].layout) == flux::ParticleLayout::AoS);
    REQUIRE_EQ(suite.results[1].threadCount, static_cast<std::size_t>(2));
    REQUIRE((suite.results[2].layout) == flux::ParticleLayout::SoA);
    REQUIRE_EQ(suite.results[2].threadCount, static_cast<std::size_t>(1));
    REQUIRE((suite.results[3].layout) == flux::ParticleLayout::SoA);
    REQUIRE_EQ(suite.results[3].threadCount, static_cast<std::size_t>(2));

    const double referenceChecksum = suite.results[0].stateChecksum;
    for (const flux::BenchmarkResult& result : suite.results) {
        REQUIRE_NEAR(result.stateChecksum, referenceChecksum, 0.0);
    }

    const std::string json = flux::suiteToJson(suite, "flux-sim --benchmark-all", "2026-12-23");
    REQUIRE(json.find("\"schemaVersion\": 1") != std::string::npos);
    REQUIRE(json.find("\"benchmarks\"") != std::string::npos);
    REQUIRE(json.find("\"aos-1\"") != std::string::npos);
    REQUIRE(json.find("\"soa-2\"") != std::string::npos);
    REQUIRE(json.find("\"spatial\"") != std::string::npos);
    REQUIRE(json.find("\"resultsMatchBruteForce\": true") != std::string::npos);
    REQUIRE(json.find("\"history\"") != std::string::npos);
    REQUIRE(json.find("\"capturedAt\": \"2026-12-23\"") != std::string::npos);
}
