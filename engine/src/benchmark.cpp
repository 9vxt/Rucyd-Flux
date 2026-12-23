#include "flux/benchmark.hpp"

#include "flux/simulation_engine.hpp"
#include "flux/spatial_grid.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace flux {

namespace {

using Clock = std::chrono::steady_clock;

double medianOf(std::vector<double> values) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const std::size_t n = values.size();
    if (n % 2 == 1) {
        return values[n / 2];
    }
    return 0.5 * (values[n / 2 - 1] + values[n / 2]);
}

double meanOf(const std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }
    double total = 0.0;
    for (double value : values) {
        total += value;
    }
    return total / static_cast<double>(values.size());
}

double sampleStdDevOf(const std::vector<double>& values, double mean) {
    if (values.size() < 2) {
        return 0.0;
    }
    double sumSquares = 0.0;
    for (double value : values) {
        const double diff = value - mean;
        sumSquares += diff * diff;
    }
    return std::sqrt(sumSquares / static_cast<double>(values.size() - 1));
}

std::string osName() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "Unknown OS";
#endif
}

std::string architectureName() {
#if defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#elif defined(__i386__) || defined(_M_IX86)
    return "x86";
#else
    return "unknown arch";
#endif
}

std::string cpuModel() {
#if defined(__linux__)
    std::ifstream info("/proc/cpuinfo");
    std::string line;
    while (std::getline(info, line)) {
        const std::string key = "model name";
        if (line.rfind(key, 0) == 0) {
            const std::size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string model = line.substr(colon + 1);
                const std::size_t first = model.find_first_not_of(" \t");
                if (first == std::string::npos) {
                    break;
                }
                const std::size_t last = model.find_last_not_of(" \t");
                return model.substr(first, last - first + 1);
            }
        }
    }
    return "unknown";
#elif defined(_WIN32)
    const char* identifier = std::getenv("PROCESSOR_IDENTIFIER");
    return identifier != nullptr ? std::string(identifier) : std::string("unknown");
#else
    return "unknown";
#endif
}

std::string compilerName() {
#if defined(__clang__)
    return std::string("Clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("GCC ") + __VERSION__;
#elif defined(_MSC_VER)
    return std::string("MSVC ") + std::to_string(_MSC_VER);
#else
    return "unknown compiler";
#endif
}

std::string buildTypeName() {
#if defined(FLUX_BUILD_TYPE)
    const std::string value = FLUX_BUILD_TYPE;
    if (!value.empty()) {
        return value;
    }
#endif
    return "unknown";
}

std::vector<std::size_t> defaultThreadCounts() {
    const std::size_t hardware =
        std::max<std::size_t>(1, std::thread::hardware_concurrency());
    std::vector<std::size_t> counts{1};
    for (std::size_t threads = 2; threads <= hardware && threads <= 1024; threads *= 2) {
        counts.push_back(threads);
    }
    return counts;
}

std::string jsonEscape(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (const char c : text) {
        switch (c) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    std::ostringstream hex;
                    hex << "\\u" << std::hex << static_cast<int>(static_cast<unsigned char>(c));
                    out += hex.str();
                } else {
                    out += c;
                }
                break;
        }
    }
    return out;
}

}  // namespace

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
    result.layout = config.simulation.layout;
    result.threadCount = config.simulation.threadCount;

    std::vector<double> times;
    times.reserve(config.repetitions);
    double checksum = 0.0;
    bool haveChecksum = false;

    for (std::size_t repetition = 0; repetition < config.repetitions; ++repetition) {
        SimulationEngine engine(config.simulation);
        for (std::size_t i = 0; i < config.warmupSteps; ++i) {
            engine.step();
        }

        const auto start = Clock::now();
        for (std::size_t i = 0; i < config.steps; ++i) {
            engine.step();
        }
        const auto end = Clock::now();

        const double seconds = std::chrono::duration<double>(end - start).count();
        times.push_back(seconds);

        // Consume final state so the timed steps cannot be discarded.
        const double finalChecksum = engine.stateChecksum();
        if (!haveChecksum) {
            checksum = finalChecksum;
            haveChecksum = true;
        } else if (finalChecksum != checksum) {
            throw std::logic_error("benchmark repetitions produced different final states");
        }
        result.memoryBytes = engine.memoryUsageBytes();
    }

    result.bestWallTimeSeconds = *std::min_element(times.begin(), times.end());
    result.minWallTimeSeconds = result.bestWallTimeSeconds;
    result.maxWallTimeSeconds = *std::max_element(times.begin(), times.end());
    result.medianWallTimeSeconds = medianOf(times);
    result.meanWallTimeSeconds = meanOf(times);
    result.stdDevWallTimeSeconds =
        sampleStdDevOf(times, result.meanWallTimeSeconds);
    result.stateChecksum = checksum;

    const double safeMedian =
        result.medianWallTimeSeconds > 0.0 ? result.medianWallTimeSeconds : 1e-9;
    result.stepsPerSecond = static_cast<double>(config.steps) / safeMedian;
    result.particleUpdatesPerSecond =
        static_cast<double>(config.steps) * static_cast<double>(config.simulation.particleCount) /
        safeMedian;
    result.memoryBytesPerParticle =
        config.simulation.particleCount > 0
            ? static_cast<double>(result.memoryBytes) /
                  static_cast<double>(config.simulation.particleCount)
            : 0.0;
    return result;
}

void validateSpatialBenchmarkConfig(const SpatialBenchmarkConfig& config) {
    validateConfig(config.simulation);
    if (!std::isfinite(config.cellSize) || config.cellSize <= 0.0) {
        throw std::invalid_argument("spatial cellSize must be finite and positive");
    }
    if (!std::isfinite(config.queryRadius) || config.queryRadius < 0.0) {
        throw std::invalid_argument("spatial queryRadius must be finite and non-negative");
    }
    if (config.queryCount == 0) {
        throw std::invalid_argument("spatial queryCount must be at least 1");
    }
    if (config.repetitions == 0) {
        throw std::invalid_argument("spatial repetitions must be at least 1");
    }
}

SpatialBenchmarkResult runSpatialBenchmark(const SpatialBenchmarkConfig& config) {
    validateSpatialBenchmarkConfig(config);

    // Build a real simulation state to index.
    SimulationEngine engine(config.simulation);
    for (std::size_t i = 0; i < config.warmupSteps; ++i) {
        engine.step();
    }
    const std::vector<Particle> particles = engine.snapshot();

    UniformGrid grid(config.simulation.boundsWidth,
                     config.simulation.boundsHeight,
                     config.cellSize);
    std::vector<double> buildTimes;
    buildTimes.reserve(config.repetitions);
    for (std::size_t rep = 0; rep < config.repetitions; ++rep) {
        const auto start = Clock::now();
        grid.build(particles);
        const auto end = Clock::now();
        buildTimes.push_back(std::chrono::duration<double>(end - start).count());
    }

    // Deterministic query points from raw MT19937 output, same mapping as init.
    std::mt19937 rng(config.querySeed);
    auto nextUnit = [&rng]() -> double {
        const std::uint64_t value =
            (static_cast<std::uint64_t>(rng()) << 32) ^ static_cast<std::uint64_t>(rng());
        return static_cast<double>(value >> 11) * (1.0 / 9007199254740992.0);
    };
    std::vector<double> queryX(config.queryCount);
    std::vector<double> queryY(config.queryCount);
    for (std::size_t i = 0; i < config.queryCount; ++i) {
        queryX[i] = nextUnit() * config.simulation.boundsWidth;
        queryY[i] = nextUnit() * config.simulation.boundsHeight;
    }

    // Verify correctness once against the brute-force reference.
    std::vector<std::uint32_t> gridOut;
    std::vector<std::uint32_t> referenceOut;
    bool allMatch = true;
    std::size_t totalMatches = 0;
    for (std::size_t i = 0; i < config.queryCount; ++i) {
        grid.queryRadius(queryX[i], queryY[i], config.queryRadius, gridOut);
        bruteForceRadiusQuery(particles, queryX[i], queryY[i], config.queryRadius, referenceOut);
        if (gridOut != referenceOut) {
            allMatch = false;
        }
        totalMatches += gridOut.size();
    }

    // Time grid queries.
    std::vector<double> gridTimes;
    gridTimes.reserve(config.repetitions);
    std::size_t gridHits = 0;
    for (std::size_t rep = 0; rep < config.repetitions; ++rep) {
        std::size_t hits = 0;
        const auto start = Clock::now();
        for (std::size_t i = 0; i < config.queryCount; ++i) {
            grid.queryRadius(queryX[i], queryY[i], config.queryRadius, gridOut);
            hits += gridOut.size();
        }
        const auto end = Clock::now();
        gridTimes.push_back(std::chrono::duration<double>(end - start).count());
        gridHits += hits;
    }

    // Time brute-force queries on the same points.
    std::vector<double> bruteTimes;
    bruteTimes.reserve(config.repetitions);
    std::size_t bruteHits = 0;
    for (std::size_t rep = 0; rep < config.repetitions; ++rep) {
        std::size_t hits = 0;
        const auto start = Clock::now();
        for (std::size_t i = 0; i < config.queryCount; ++i) {
            bruteForceRadiusQuery(
                particles, queryX[i], queryY[i], config.queryRadius, referenceOut);
            hits += referenceOut.size();
        }
        const auto end = Clock::now();
        bruteTimes.push_back(std::chrono::duration<double>(end - start).count());
        bruteHits += hits;
    }

    SpatialBenchmarkResult result{};
    result.particleCount = particles.size();
    result.queryCount = config.queryCount;
    result.cellSize = config.cellSize;
    result.queryRadius = config.queryRadius;
    result.gridBuildSeconds = medianOf(buildTimes);
    result.gridSeconds = medianOf(gridTimes);
    result.bruteForceSeconds = medianOf(bruteTimes);
    result.resultsMatchBruteForce = allMatch && (gridHits == bruteHits);
    // Store the summed hit counts from timed passes so query work is consumed.
    result.totalMatches = gridHits + bruteHits;
    result.gridSpeedup =
        result.gridSeconds > 0.0 ? result.bruteForceSeconds / result.gridSeconds : 0.0;
    return result;
}

BenchmarkEnvironment collectEnvironment() {
    BenchmarkEnvironment env{};
    env.os = osName() + " " + architectureName();
    env.cpu = cpuModel();
    env.compiler = compilerName();
    env.buildType = buildTypeName();
    env.hardwareThreads = std::max<std::size_t>(1, std::thread::hardware_concurrency());
    return env;
}

BenchmarkSuiteResult runBenchmarkSuite(const BenchmarkSuiteConfig& config) {
    BenchmarkSuiteResult suite{};
    validateBenchmarkConfig(BenchmarkConfig{config.simulation, config.steps, config.warmupSteps, config.repetitions});
    suite.environment = collectEnvironment();
    suite.simulation = config.simulation;
    suite.steps = config.steps;
    suite.warmupSteps = config.warmupSteps;
    suite.repetitions = config.repetitions;

    std::vector<std::size_t> threadCounts = config.threadCounts;
    if (threadCounts.empty()) {
        threadCounts = defaultThreadCounts();
    }
    for (const std::size_t threads : threadCounts) {
        if (threads == 0 || threads > 1024) {
            throw std::invalid_argument("suite threadCounts must be in [1, 1024]");
        }
    }

    for (const ParticleLayout layout : {ParticleLayout::AoS, ParticleLayout::SoA}) {
        for (const std::size_t threads : threadCounts) {
            BenchmarkConfig bench{};
            bench.simulation = config.simulation;
            bench.simulation.layout = layout;
            bench.simulation.threadCount = threads;
            bench.steps = config.steps;
            bench.warmupSteps = config.warmupSteps;
            bench.repetitions = config.repetitions;
            suite.results.push_back(runBenchmark(bench));
        }
    }

    SpatialBenchmarkConfig spatial = config.spatial;
    spatial.simulation = config.simulation;
    suite.spatial = runSpatialBenchmark(spatial);

    // History: repeated captures of the headline configuration (the suite input).
    for (std::size_t i = 0; i < config.historyRuns; ++i) {
        BenchmarkConfig bench{};
        bench.simulation = config.simulation;
        bench.steps = config.steps;
        bench.warmupSteps = config.warmupSteps;
        bench.repetitions = config.repetitions;
        suite.history.push_back(runBenchmark(bench));
    }
    return suite;
}

std::string suiteToJson(const BenchmarkSuiteResult& suite,
                        const std::string& command,
                        const std::string& capturedAt) {
    std::ostringstream out;
    out.precision(17);
    out << "{\n";
    out << "  \"schemaVersion\": 1,\n";
    out << "  \"capturedAt\": \"" << jsonEscape(capturedAt) << "\",\n";
    out << "  \"command\": \"" << jsonEscape(command) << "\",\n";
    out << "  \"note\": \"Static snapshot captured by flux-sim from real engine runs. "
           "The Studio reads this file; it does not run the engine.\",\n";
    out << "  \"environment\": {\n";
    out << "    \"os\": \"" << jsonEscape(suite.environment.os) << "\",\n";
    out << "    \"cpu\": \"" << jsonEscape(suite.environment.cpu) << "\",\n";
    out << "    \"compiler\": \"" << jsonEscape(suite.environment.compiler) << "\",\n";
    out << "    \"buildType\": \"" << jsonEscape(suite.environment.buildType) << "\",\n";
    out << "    \"hardwareThreads\": " << suite.environment.hardwareThreads << "\n";
    out << "  },\n";

    const SimulationConfig& sim = suite.simulation;
    out << "  \"configuration\": {\n";
    out << "    \"particleCount\": " << sim.particleCount << ",\n";
    out << "    \"seed\": " << sim.seed << ",\n";
    out << "    \"deltaTime\": " << sim.deltaTime << ",\n";
    out << "    \"boundsWidth\": " << sim.boundsWidth << ",\n";
    out << "    \"boundsHeight\": " << sim.boundsHeight << ",\n";
    out << "    \"minSpeed\": " << sim.minSpeed << ",\n";
    out << "    \"maxSpeed\": " << sim.maxSpeed << ",\n";
    out << "    \"particleRadius\": " << sim.particleRadius << ",\n";
    out << "    \"steps\": " << suite.steps << ",\n";
    out << "    \"warmupSteps\": " << suite.warmupSteps << ",\n";
    out << "    \"repetitions\": " << suite.repetitions << ",\n";
    out << "    \"defaultLayout\": \"" << (sim.layout == ParticleLayout::AoS ? "AoS" : "SoA")
        << "\",\n";
    out << "    \"defaultThreadCount\": " << sim.threadCount << ",\n";
    out << "    \"spatialCellSize\": " << suite.spatial.cellSize << ",\n";
    out << "    \"spatialQueryCount\": " << suite.spatial.queryCount << ",\n";
    out << "    \"spatialQueryRadius\": " << suite.spatial.queryRadius << "\n";
    out << "  },\n";

    auto writeBenchmark = [&out](const BenchmarkResult& r, bool includeId, bool trailingComma) {
        if (includeId) {
            out << "    {\n";
            out << "      \"id\": \""
                << (r.layout == ParticleLayout::AoS ? "aos" : "soa") << "-" << r.threadCount
                << "\",\n";
        } else {
            out << "    {\n";
        }
        out << "      \"layout\": \"" << (r.layout == ParticleLayout::AoS ? "AoS" : "SoA")
            << "\",\n";
        out << "      \"threadCount\": " << r.threadCount << ",\n";
        out << "      \"particleCount\": " << r.particleCount << ",\n";
        out << "      \"steps\": " << r.steps << ",\n";
        out << "      \"warmupSteps\": " << r.warmupSteps << ",\n";
        out << "      \"repetitions\": " << r.repetitions << ",\n";
        out << "      \"memoryBytes\": " << r.memoryBytes << ",\n";
        out << "      \"memoryBytesPerParticle\": " << r.memoryBytesPerParticle << ",\n";
        out << "      \"bestWallTimeSeconds\": " << r.bestWallTimeSeconds << ",\n";
        out << "      \"medianWallTimeSeconds\": " << r.medianWallTimeSeconds << ",\n";
        out << "      \"meanWallTimeSeconds\": " << r.meanWallTimeSeconds << ",\n";
        out << "      \"stdDevWallTimeSeconds\": " << r.stdDevWallTimeSeconds << ",\n";
        out << "      \"minWallTimeSeconds\": " << r.minWallTimeSeconds << ",\n";
        out << "      \"maxWallTimeSeconds\": " << r.maxWallTimeSeconds << ",\n";
        out << "      \"stepsPerSecond\": " << r.stepsPerSecond << ",\n";
        out << "      \"particleUpdatesPerSecond\": " << r.particleUpdatesPerSecond << ",\n";
        out << "      \"stateChecksum\": " << r.stateChecksum << "\n";
        out << "    }" << (trailingComma ? "," : "") << "\n";
    };

    out << "  \"benchmarks\": [\n";
    for (std::size_t i = 0; i < suite.results.size(); ++i) {
        writeBenchmark(suite.results[i], true, i + 1 < suite.results.size());
    }
    out << "  ],\n";

    const SpatialBenchmarkResult& spatial = suite.spatial;
    out << "  \"spatial\": {\n";
    out << "    \"particleCount\": " << spatial.particleCount << ",\n";
    out << "    \"queryCount\": " << spatial.queryCount << ",\n";
    out << "    \"cellSize\": " << spatial.cellSize << ",\n";
    out << "    \"queryRadius\": " << spatial.queryRadius << ",\n";
    out << "    \"gridBuildSeconds\": " << spatial.gridBuildSeconds << ",\n";
    out << "    \"bruteForceSeconds\": " << spatial.bruteForceSeconds << ",\n";
    out << "    \"gridSeconds\": " << spatial.gridSeconds << ",\n";
    out << "    \"gridSpeedup\": " << spatial.gridSpeedup << ",\n";
    out << "    \"totalMatches\": " << spatial.totalMatches << ",\n";
    out << "    \"resultsMatchBruteForce\": "
        << (spatial.resultsMatchBruteForce ? "true" : "false") << "\n";
    out << "  },\n";

    out << "  \"history\": [\n";
    for (std::size_t i = 0; i < suite.history.size(); ++i) {
        const BenchmarkResult& r = suite.history[i];
        out << "    {\n";
        out << "      \"capturedAt\": \"" << jsonEscape(capturedAt) << "\",\n";
        out << "      \"layout\": \"" << (r.layout == ParticleLayout::AoS ? "AoS" : "SoA")
            << "\",\n";
        out << "      \"threadCount\": " << r.threadCount << ",\n";
        out << "      \"medianWallTimeSeconds\": " << r.medianWallTimeSeconds << ",\n";
        out << "      \"stepsPerSecond\": " << r.stepsPerSecond << ",\n";
        out << "      \"particleUpdatesPerSecond\": " << r.particleUpdatesPerSecond << "\n";
        out << "    }" << (i + 1 < suite.history.size() ? "," : "") << "\n";
    }
    out << "  ]\n";
    out << "}\n";
    return out.str();
}

}  // namespace flux
