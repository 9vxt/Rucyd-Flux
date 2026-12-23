#include "flux/benchmark.hpp"
#include "flux/simulation.hpp"

#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>

namespace {

struct Options {
    flux::SimulationConfig simulation{};
    std::size_t steps{600};
    bool benchmark{false};
};

void printUsage(std::ostream& out) {
    out << "RUCYD FLUX engine CLI\n\n"
        << "Usage: flux-sim [options]\n\n"
        << "Options:\n"
        << "  --particles N     Particle count (default 1024, minimum 1)\n"
        << "  --seed S          Random seed, unsigned 32-bit (default 1337)\n"
        << "  --dt D            Delta time in seconds (default 1/60)\n"
        << "  --steps N         Simulation steps to run (default 600)\n"
        << "  --width W         World width (default 1.0)\n"
        << "  --height H        World height (default 1.0)\n"
        << "  --benchmark       Run the CPU benchmark instead of a normal run\n"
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
    return true;
}

int runSimulation(const Options& options) {
    flux::Simulation simulation(options.simulation);
    for (std::size_t i = 0; i < options.steps; ++i) {
        simulation.step();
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
              << "mean speed: " << simulation.meanSpeed() << " units/s\n"
              << "kinetic energy (mass = 1): " << simulation.kineticEnergy() << "\n";
    return 0;
}

int runBenchmark(const Options& options) {
    flux::BenchmarkConfig config{};
    config.simulation = options.simulation;
    config.steps = options.steps;
    const flux::BenchmarkResult result = flux::runBenchmark(config);

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "RUCYD FLUX benchmark (CPU, single thread)\n"
              << "particles: " << result.particleCount << "\n"
              << "steps: " << result.steps << "\n"
              << "warmup steps: " << result.warmupSteps << "\n"
              << "repetitions: " << result.repetitions << "\n"
              << "best wall time: " << result.bestWallTimeSeconds << " s\n"
              << "steps per second: " << result.stepsPerSecond << "\n"
              << "particle updates per second: "
              << result.particleUpdatesPerSecond << "\n";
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
        return options.benchmark ? runBenchmark(options) : runSimulation(options);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << "\n";
        return 1;
    }
}
