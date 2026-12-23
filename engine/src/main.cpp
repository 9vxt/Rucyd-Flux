#include "flux/benchmark.hpp"
#include "flux/simulation.hpp"
#include "flux/simulation_engine.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>

namespace {

struct Options {
    flux::SimulationConfig simulation{};
    std::size_t steps{600};
    std::size_t warmupSteps{30};
    std::size_t repetitions{5};
    std::size_t historyRuns{3};
    bool benchmark{false};
    bool benchmarkAll{false};
    bool json{false};
};

void printUsage(std::ostream& out) {
    out << "RUCYD FLUX engine CLI\n\n"
        << "Usage: flux-sim [options]\n\n"
        << "Options:\n"
        << "  --particles N     Particle count (default 1024, minimum 1)\n"
        << "  --seed S          Random seed, unsigned 32-bit (default 1337)\n"
        << "  --dt D            Delta time in seconds (default 1/60)\n"
        << "  --steps N         Simulation/benchmark steps (default 600)\n"
        << "  --width W         World width (default 1.0)\n"
        << "  --height H        World height (default 1.0)\n"
        << "  --layout L        Memory layout: aos or soa (default aos)\n"
        << "  --threads N       Worker threads including caller, 1..1024 (default 1)\n"
        << "  --warmup N        Benchmark warmup steps (default 30)\n"
        << "  --repetitions N   Benchmark repetitions (default 5)\n"
        << "  --history N       History captures in the suite (default 3)\n"
        << "  --benchmark       Run one CPU benchmark with the selected settings\n"
        << "  --benchmark-all   Compare AoS/SoA, thread scaling, spatial queries, history\n"
        << "  --json            Print the --benchmark-all result as JSON\n"
        << "  --help            Show this help\n";
}

bool parseU64(std::string_view text, unsigned long long& value) {
    try {
        std::size_t used = 0;
        const std::string copy(text);
        value = std::stoull(copy, &used, 10);
        return used == copy.size();
    } catch (const std::exception&) {
        return false;
    }
}

bool parseDouble(std::string_view text, double& value) {
    try {
        std::size_t used = 0;
        const std::string copy(text);
        value = std::stod(copy, &used);
        return used == copy.size();
    } catch (const std::exception&) {
        return false;
    }
}

std::string lowerCopy(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

bool parseArgs(int argc, char** argv, Options& options, bool& showHelp) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);

        auto nextValue = [&](std::string_view name) -> const char* {
            if (i + 1 >= argc) {
                std::cerr << "error: missing value for " << name << "\n";
                return nullptr;
            }
            ++i;
            return argv[i];
        };

        if (arg == "--help" || arg == "-h") {
            showHelp = true;
            return true;
        }
        if (arg == "--benchmark") {
            options.benchmark = true;
            continue;
        }
        if (arg == "--benchmark-all") {
            options.benchmarkAll = true;
            continue;
        }
        if (arg == "--json") {
            options.json = true;
            continue;
        }
        if (arg == "--particles") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) || parsed == 0 ||
                parsed > std::numeric_limits<std::size_t>::max()) {
                std::cerr << "error: --particles must be a positive integer\n";
                return false;
            }
            options.simulation.particleCount = static_cast<std::size_t>(parsed);
            continue;
        }
        if (arg == "--steps") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) || parsed == 0 ||
                parsed > std::numeric_limits<std::size_t>::max()) {
                std::cerr << "error: --steps must be a positive integer\n";
                return false;
            }
            options.steps = static_cast<std::size_t>(parsed);
            continue;
        }
        if (arg == "--warmup") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) ||
                parsed > std::numeric_limits<std::size_t>::max()) {
                std::cerr << "error: --warmup must be a non-negative integer\n";
                return false;
            }
            options.warmupSteps = static_cast<std::size_t>(parsed);
            continue;
        }
        if (arg == "--repetitions") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) || parsed == 0 ||
                parsed > std::numeric_limits<std::size_t>::max()) {
                std::cerr << "error: --repetitions must be a positive integer\n";
                return false;
            }
            options.repetitions = static_cast<std::size_t>(parsed);
            continue;
        }
        if (arg == "--history") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) || parsed == 0 ||
                parsed > std::numeric_limits<std::size_t>::max()) {
                std::cerr << "error: --history must be a positive integer\n";
                return false;
            }
            options.historyRuns = static_cast<std::size_t>(parsed);
            continue;
        }
        if (arg == "--seed") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) ||
                parsed > std::numeric_limits<std::uint32_t>::max()) {
                std::cerr << "error: --seed must be an unsigned 32-bit integer\n";
                return false;
            }
            options.simulation.seed = static_cast<std::uint32_t>(parsed);
            continue;
        }
        if (arg == "--layout") {
            const char* value = nextValue(arg);
            if (value == nullptr) return false;
            const std::string layout = lowerCopy(value);
            if (layout == "aos") {
                options.simulation.layout = flux::ParticleLayout::AoS;
            } else if (layout == "soa") {
                options.simulation.layout = flux::ParticleLayout::SoA;
            } else {
                std::cerr << "error: --layout must be aos or soa\n";
                return false;
            }
            continue;
        }
        if (arg == "--threads") {
            const char* value = nextValue(arg);
            unsigned long long parsed = 0;
            if (value == nullptr) return false;
            if (!parseU64(value, parsed) || parsed == 0 || parsed > 1024) {
                std::cerr << "error: --threads must be an integer in [1, 1024]\n";
                return false;
            }
            options.simulation.threadCount = static_cast<std::size_t>(parsed);
            continue;
        }
        if (arg == "--dt") {
            const char* value = nextValue(arg);
            if (value == nullptr) return false;
            if (!parseDouble(value, options.simulation.deltaTime)) {
                std::cerr << "error: --dt must be a number\n";
                return false;
            }
            continue;
        }
        if (arg == "--width") {
            const char* value = nextValue(arg);
            if (value == nullptr) return false;
            if (!parseDouble(value, options.simulation.boundsWidth)) {
                std::cerr << "error: --width must be a number\n";
                return false;
            }
            continue;
        }
        if (arg == "--height") {
            const char* value = nextValue(arg);
            if (value == nullptr) return false;
            if (!parseDouble(value, options.simulation.boundsHeight)) {
                std::cerr << "error: --height must be a number\n";
                return false;
            }
            continue;
        }

        std::cerr << "error: unknown argument: " << arg << "\n";
        std::cerr << "Run with --help for usage.\n";
        return false;
    }
    if (options.benchmark && options.benchmarkAll) {
        std::cerr << "error: choose --benchmark or --benchmark-all, not both\n";
        return false;
    }
    if (options.json && !options.benchmarkAll) {
        std::cerr << "error: --json requires --benchmark-all\n";
        return false;
    }
    return true;
}

std::string layoutName(flux::ParticleLayout layout) {
    return layout == flux::ParticleLayout::AoS ? "AoS" : "SoA";
}

std::string timestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return out.str();
}

std::string commandLine(int argc, char** argv) {
    std::string text;
    for (int i = 0; i < argc; ++i) {
        if (i > 0) {
            text += ' ';
        }
        text += argv[i];
    }
    return text;
}

void printEnvironment(const flux::BenchmarkEnvironment& env) {
    std::cout << "OS: " << env.os << "\n"
              << "CPU: " << env.cpu << "\n"
              << "compiler: " << env.compiler << "\n"
              << "build type: " << env.buildType << "\n"
              << "hardware threads: " << env.hardwareThreads << "\n";
}

int runSimulation(const Options& options) {
    flux::SimulationEngine engine(options.simulation);
    for (std::size_t i = 0; i < options.steps; ++i) {
        engine.step();
    }

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "RUCYD FLUX simulation\n"
              << "particles: " << options.simulation.particleCount << "\n"
              << "seed: " << options.simulation.seed << "\n"
              << "delta time: " << options.simulation.deltaTime << " s\n"
              << "steps: " << options.steps << "\n"
              << "simulated time: "
              << static_cast<double>(options.steps) * options.simulation.deltaTime
              << " s\n"
              << "layout: " << layoutName(options.simulation.layout) << "\n"
              << "worker threads: " << options.simulation.threadCount << "\n"
              << "particle memory: " << engine.memoryUsageBytes() << " bytes\n"
              << "mean speed: " << engine.meanSpeed() << " units/s\n"
              << "kinetic energy (mass = 1): " << engine.kineticEnergy() << "\n";
    return 0;
}

int runSingleBenchmark(const Options& options) {
    flux::BenchmarkConfig config{};
    config.simulation = options.simulation;
    config.steps = options.steps;
    config.warmupSteps = options.warmupSteps;
    config.repetitions = options.repetitions;
    const flux::BenchmarkResult result = flux::runBenchmark(config);
    const flux::BenchmarkEnvironment env = flux::collectEnvironment();

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "RUCYD FLUX benchmark (CPU)\n"
              << "layout: " << layoutName(result.layout) << "\n"
              << "worker threads: " << result.threadCount << "\n"
              << "particles: " << result.particleCount << "\n"
              << "steps: " << result.steps << "\n"
              << "warmup steps: " << result.warmupSteps << "\n"
              << "repetitions: " << result.repetitions << "\n"
              << "memory: " << result.memoryBytes << " bytes ("
              << result.memoryBytesPerParticle << " bytes/particle)\n"
              << "best wall time: " << result.bestWallTimeSeconds << " s\n"
              << "median wall time: " << result.medianWallTimeSeconds << " s\n"
              << "mean wall time: " << result.meanWallTimeSeconds << " s\n"
              << "std dev wall time: " << result.stdDevWallTimeSeconds << " s\n"
              << "min wall time: " << result.minWallTimeSeconds << " s\n"
              << "max wall time: " << result.maxWallTimeSeconds << " s\n"
              << "median step time: " << result.medianWallTimeSeconds * 1000.0 /
                                         static_cast<double>(result.steps)
              << " ms\n"
              << "steps per second: " << result.stepsPerSecond << "\n"
              << "particle updates per second: " << result.particleUpdatesPerSecond << "\n"
              << "state checksum: " << result.stateChecksum << "\n"
              << std::setprecision(0)
              << "OS: " << env.os << "\n"
              << "CPU: " << env.cpu << "\n"
              << "compiler: " << env.compiler << "\n"
              << "build type: " << env.buildType << "\n"
              << "hardware threads: " << env.hardwareThreads << "\n";
    return 0;
}

flux::BenchmarkSuiteResult buildSuite(const Options& options) {
    flux::BenchmarkSuiteConfig config{};
    config.simulation = options.simulation;
    config.steps = options.steps;
    config.warmupSteps = options.warmupSteps;
    config.repetitions = options.repetitions;
    config.historyRuns = options.historyRuns;
    config.spatial.simulation = options.simulation;
    config.spatial.warmupSteps = options.warmupSteps;
    config.spatial.repetitions = options.repetitions;
    return flux::runBenchmarkSuite(config);
}

int runSuiteText(const Options& options) {
    const flux::BenchmarkSuiteResult suite = buildSuite(options);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "RUCYD FLUX benchmark suite (CPU)\n";
    printEnvironment(suite.environment);
    std::cout << "particles: " << suite.simulation.particleCount << "\n"
              << "steps: " << suite.steps << "\n"
              << "warmup steps: " << suite.warmupSteps << "\n"
              << "repetitions: " << suite.repetitions << "\n\n";

    const flux::BenchmarkResult* aosReference = nullptr;
    for (const flux::BenchmarkResult& result : suite.results) {
        if (result.layout == flux::ParticleLayout::AoS && result.threadCount == 1) {
            aosReference = &result;
        }
    }

    std::cout << "Layout and thread comparison (measured):\n"
              << "layout threads median_step_ms median_wall_s median_updates_per_s "
                 "memory_bytes_per_particle speedup_vs_aos_1t\n";
    std::cout << std::setprecision(3);
    for (const flux::BenchmarkResult& result : suite.results) {
        const double medianStepMs =
            result.medianWallTimeSeconds * 1000.0 / static_cast<double>(result.steps);
        const double speedup =
            (aosReference != nullptr && result.medianWallTimeSeconds > 0.0)
                ? aosReference->medianWallTimeSeconds / result.medianWallTimeSeconds
                : 0.0;
        std::cout << layoutName(result.layout) << " " << result.threadCount << " "
                  << medianStepMs << " " << result.medianWallTimeSeconds << " "
                  << std::setprecision(0) << result.particleUpdatesPerSecond << " "
                  << std::setprecision(1) << result.memoryBytesPerParticle << " "
                  << std::setprecision(3) << speedup << "\n";
    }

    std::cout << std::setprecision(6);
    std::cout << "\nSpatial query comparison (measured):\n"
              << "particles: " << suite.spatial.particleCount << "\n"
              << "queries: " << suite.spatial.queryCount << "\n"
              << "cell size: " << suite.spatial.cellSize << "\n"
              << "query radius: " << suite.spatial.queryRadius << "\n"
              << "grid build time: " << suite.spatial.gridBuildSeconds << " s\n"
              << "brute force time: " << suite.spatial.bruteForceSeconds << " s\n"
              << "grid time: " << suite.spatial.gridSeconds << " s\n"
              << "grid speedup: " << suite.spatial.gridSpeedup << "x\n"
              << "results match brute force: "
              << (suite.spatial.resultsMatchBruteForce ? "yes" : "NO") << "\n"
              << "total matches consumed: " << suite.spatial.totalMatches << "\n";

    std::cout << "\nHistory captures (measured, headline config "
              << layoutName(suite.simulation.layout) << "/" << suite.simulation.threadCount
              << " threads):\n";
    for (std::size_t i = 0; i < suite.history.size(); ++i) {
        const flux::BenchmarkResult& result = suite.history[i];
        std::cout << "capture " << (i + 1) << ": median wall "
                  << result.medianWallTimeSeconds << " s, updates/s "
                  << std::setprecision(0) << result.particleUpdatesPerSecond << "\n";
        std::cout << std::setprecision(6);
    }
    return 0;
}

int runSuiteJson(int argc, char** argv, const Options& options) {
    const flux::BenchmarkSuiteResult suite = buildSuite(options);
    std::cout << flux::suiteToJson(suite, commandLine(argc, argv), timestamp());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Options options{};
    bool showHelp = false;
    if (!parseArgs(argc, argv, options, showHelp)) {
        return 2;
    }
    if (showHelp) {
        printUsage(std::cout);
        return 0;
    }

    try {
        if (options.benchmarkAll) {
            return options.json ? runSuiteJson(argc, argv, options) : runSuiteText(options);
        }
        return options.benchmark ? runSingleBenchmark(options) : runSimulation(options);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << "\n";
        return 1;
    }
}
