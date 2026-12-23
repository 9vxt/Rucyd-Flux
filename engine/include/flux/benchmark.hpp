#pragma once

#include "flux/simulation.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace flux {

/// Settings for a CPU simulation benchmark.
struct BenchmarkConfig {
    SimulationConfig simulation{};
    std::size_t steps{300};
    std::size_t warmupSteps{30};
    std::size_t repetitions{5};
};

/// Measured result of a benchmark run. Times come from std::chrono::steady_clock.
struct BenchmarkResult {
    // Phase 0 fields. stepsPerSecond and particleUpdatesPerSecond use the median.
    std::size_t particleCount{0};
    std::size_t steps{0};
    std::size_t repetitions{0};
    std::size_t warmupSteps{0};
    double bestWallTimeSeconds{0.0};
    double stepsPerSecond{0.0};
    double particleUpdatesPerSecond{0.0};

    // Phase 1 fields.
    ParticleLayout layout{ParticleLayout::AoS};
    std::size_t threadCount{1};
    std::size_t memoryBytes{0};
    double memoryBytesPerParticle{0.0};
    double medianWallTimeSeconds{0.0};
    double meanWallTimeSeconds{0.0};
    double stdDevWallTimeSeconds{0.0};
    double minWallTimeSeconds{0.0};
    double maxWallTimeSeconds{0.0};
    /// Final state checksum. If repetitions or backends disagree, runBenchmark throws.
    double stateChecksum{0.0};
};

/// Settings for a spatial query benchmark (uniform grid versus brute force).
struct SpatialBenchmarkConfig {
    SimulationConfig simulation{};
    double cellSize{0.05};
    std::size_t queryCount{5000};
    double queryRadius{0.05};
    std::size_t warmupSteps{30};
    std::size_t repetitions{5};
    std::uint32_t querySeed{20260501};
};

/// Measured result of the spatial query benchmark. All times are medians over
/// repetitions, except totalMatches which is a count from one grid pass.
struct SpatialBenchmarkResult {
    std::size_t particleCount{0};
    std::size_t queryCount{0};
    double cellSize{0.0};
    double queryRadius{0.0};
    double gridBuildSeconds{0.0};
    double bruteForceSeconds{0.0};
    double gridSeconds{0.0};
    /// bruteForceSeconds / gridSeconds (0 when gridSeconds is 0).
    double gridSpeedup{0.0};
    std::size_t totalMatches{0};
    /// True when the grid returned the same indices as brute force for every query.
    bool resultsMatchBruteForce{false};
};

/// Recorded machine and build facts. No value is estimated.
struct BenchmarkEnvironment {
    std::string os;
    std::string cpu;
    std::string compiler;
    std::string buildType;
    std::size_t hardwareThreads{0};
};

/// Settings for the full comparison suite (layout, thread scaling, spatial, history).
struct BenchmarkSuiteConfig {
    SimulationConfig simulation{};
    std::size_t steps{300};
    std::size_t warmupSteps{30};
    std::size_t repetitions{5};
    /// Thread counts to test. Empty means 1 plus powers of two up to hardwareThreads.
    std::vector<std::size_t> threadCounts{};
    /// Number of additional headline benchmark captures for the history list.
    std::size_t historyRuns{3};
    SpatialBenchmarkConfig spatial{};
};

/// Full suite output. results contains one entry per (layout, thread count).
struct BenchmarkSuiteResult {
    BenchmarkEnvironment environment;
    SimulationConfig simulation{};
    std::size_t steps{0};
    std::size_t warmupSteps{0};
    std::size_t repetitions{0};
    std::vector<BenchmarkResult> results;
    SpatialBenchmarkResult spatial;
    std::vector<BenchmarkResult> history;
};

/// Throws std::invalid_argument for invalid steps or repetitions.
void validateBenchmarkConfig(const BenchmarkConfig& config);

/// Run the benchmark and report median and spread across repetitions.
BenchmarkResult runBenchmark(const BenchmarkConfig& config);

void validateSpatialBenchmarkConfig(const SpatialBenchmarkConfig& config);

/// Compare uniform grid queries with the brute-force reference query.
SpatialBenchmarkResult runSpatialBenchmark(const SpatialBenchmarkConfig& config);

/// Collect OS, CPU model, compiler, build type, and hardware thread count.
BenchmarkEnvironment collectEnvironment();

/// Run AoS and SoA across the selected thread counts, the spatial benchmark,
/// and the history captures.
BenchmarkSuiteResult runBenchmarkSuite(const BenchmarkSuiteConfig& config);

/// Serialize a suite result as JSON for the Studio snapshot.
std::string suiteToJson(const BenchmarkSuiteResult& suite,
                        const std::string& command,
                        const std::string& capturedAt);

}  // namespace flux
