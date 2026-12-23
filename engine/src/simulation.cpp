#include "flux/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>
#include <string>

namespace flux {

namespace {

bool isFinite(double value) {
    return std::isfinite(value);
}

void requireFinite(double value, const char* name) {
    if (!isFinite(value)) {
        throw std::invalid_argument(std::string(name) + " must be finite");
    }
}

}  // namespace

void validateConfig(const SimulationConfig& config) {
    if (config.particleCount == 0) {
        throw std::invalid_argument("particleCount must be at least 1");
    }
    requireFinite(config.deltaTime, "deltaTime");
    requireFinite(config.boundsWidth, "boundsWidth");
    requireFinite(config.boundsHeight, "boundsHeight");
    requireFinite(config.minSpeed, "minSpeed");
    requireFinite(config.maxSpeed, "maxSpeed");
    requireFinite(config.particleRadius, "particleRadius");

    if (config.deltaTime <= 0.0) {
        throw std::invalid_argument("deltaTime must be greater than 0");
    }
    if (config.boundsWidth <= 0.0 || config.boundsHeight <= 0.0) {
        throw std::invalid_argument("bounds must be greater than 0");
    }
    if (config.minSpeed < 0.0) {
        throw std::invalid_argument("minSpeed must not be negative");
    }
    if (config.maxSpeed < config.minSpeed) {
        throw std::invalid_argument("maxSpeed must be >= minSpeed");
    }
    if (config.particleRadius < 0.0) {
        throw std::invalid_argument("particleRadius must not be negative");
    }
    if (config.boundsWidth <= 2.0 * config.particleRadius ||
        config.boundsHeight <= 2.0 * config.particleRadius) {
        throw std::invalid_argument("bounds must be larger than 2 * particleRadius");
    }
    if (config.layout != ParticleLayout::AoS && config.layout != ParticleLayout::SoA) {
        throw std::invalid_argument("layout must be AoS or SoA");
    }
    if (config.threadCount == 0) {
        throw std::invalid_argument("threadCount must be at least 1");
    }
    if (config.threadCount > 1024) {
        throw std::invalid_argument("threadCount must be at most 1024");
    }
}

void reflectAxis(double& position,
                 double& velocity,
                 double low,
                 double high,
                 double deltaTime) {
    // Move with elastic reflections at low and high. This loop also handles a
    // distance larger than the span (several reflections in one step).
    double remaining = velocity * deltaTime;
    for (int guard = 0; guard < 100000; ++guard) {
        if (remaining == 0.0) {
            return;
        }
        const double next = position + remaining;
        if (next >= low && next <= high) {
            position = next;
            return;
        }
        if (next > high) {
            const double overshoot = next - high;
            position = high;
            velocity = -velocity;
            remaining = -overshoot;
        } else {
            const double overshoot = low - next;
            position = low;
            velocity = -velocity;
            remaining = overshoot;
        }
    }
    // Unreachable for valid bounds (span > 0). Clamp as a last line of defense.
    position = std::clamp(position, low, high);
}

Simulation::Simulation(SimulationConfig config) : config_(config) {
    validateConfig(config_);
    if (config_.layout != ParticleLayout::AoS || config_.threadCount != 1) {
        throw std::invalid_argument(
            "Simulation is the single-threaded AoS reference; use SimulationEngine");
    }
    initialize();
}

void Simulation::reset() {
    initialize();
}

void Simulation::initialize() {
    particles_.assign(config_.particleCount, Particle{});
    stepCount_ = 0;

    std::mt19937 rng(config_.seed);
    // Map raw 32-bit MT19937 output to [0, 1) with 53 bits of precision.
    // std::uniform_real_distribution is implementation-defined, so avoid it
    // to keep results identical across compilers and platforms.
    auto nextUnit = [&rng]() -> double {
        const std::uint64_t value =
            (static_cast<std::uint64_t>(rng()) << 32) ^ static_cast<std::uint64_t>(rng());
        return static_cast<double>(value >> 11) * (1.0 / 9007199254740992.0);
    };

    const double lowX = config_.particleRadius;
    const double highX = config_.boundsWidth - config_.particleRadius;
    const double lowY = config_.particleRadius;
    const double highY = config_.boundsHeight - config_.particleRadius;
    const double speedRange = config_.maxSpeed - config_.minSpeed;

    for (Particle& particle : particles_) {
        particle.position.x = lowX + nextUnit() * (highX - lowX);
        particle.position.y = lowY + nextUnit() * (highY - lowY);

        const double angle = nextUnit() * 2.0 * std::numbers::pi;
        const double speed = config_.minSpeed + nextUnit() * speedRange;
        particle.velocity.x = std::cos(angle) * speed;
        particle.velocity.y = std::sin(angle) * speed;
    }
}

void Simulation::step() {
    const double dt = config_.deltaTime;
    const double lowX = config_.particleRadius;
    const double highX = config_.boundsWidth - config_.particleRadius;
    const double lowY = config_.particleRadius;
    const double highY = config_.boundsHeight - config_.particleRadius;

    for (Particle& particle : particles_) {
        reflectAxis(particle.position.x, particle.velocity.x, lowX, highX, dt);
        reflectAxis(particle.position.y, particle.velocity.y, lowY, highY, dt);
    }
    ++stepCount_;
}

std::span<const Particle> Simulation::particles() const noexcept {
    return particles_;
}

const SimulationConfig& Simulation::config() const noexcept {
    return config_;
}

std::uint64_t Simulation::stepCount() const noexcept {
    return stepCount_;
}

double Simulation::kineticEnergy() const noexcept {
    double energy = 0.0;
    for (const Particle& particle : particles_) {
        energy += 0.5 * (particle.velocity.x * particle.velocity.x +
                         particle.velocity.y * particle.velocity.y);
    }
    return energy;
}

double Simulation::meanSpeed() const noexcept {
    if (particles_.empty()) {
        return 0.0;
    }
    double total = 0.0;
    for (const Particle& particle : particles_) {
        total += std::hypot(particle.velocity.x, particle.velocity.y);
    }
    return total / static_cast<double>(particles_.size());
}

}  // namespace flux
