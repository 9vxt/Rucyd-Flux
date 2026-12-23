#include "flux/simulation_engine.hpp"

#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>
#include <utility>

namespace flux {

namespace {

/// Below this particle count the synchronization cost outweighs the gain.
constexpr std::size_t kParallelThreshold = 256;

}  // namespace

SimulationEngine::SimulationEngine(SimulationConfig config) : config_(config) {
    validateConfig(config_);
    if (config_.layout == ParticleLayout::AoS) {
        storage_.emplace<AoSStorage>();
    } else {
        storage_.emplace<SoAStorage>();
    }
    pool_ = std::make_unique<WorkerPool>(config_.threadCount);
    reset();
}

void SimulationEngine::reset() {
    std::visit([this](auto& storage) { initializeStorage(storage); }, storage_);
    stepCount_ = 0;
}

template <typename Storage>
void SimulationEngine::initializeStorage(Storage& storage) {
    storage.resize(config_.particleCount);

    std::mt19937 rng(config_.seed);
    // Same mapping as the Phase 0 reference: raw MT19937 output, no
    // implementation-defined distribution.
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

    for (std::size_t i = 0; i < config_.particleCount; ++i) {
        Particle particle{};
        particle.position.x = lowX + nextUnit() * (highX - lowX);
        particle.position.y = lowY + nextUnit() * (highY - lowY);

        const double angle = nextUnit() * 2.0 * std::numbers::pi;
        const double speed = config_.minSpeed + nextUnit() * speedRange;
        particle.velocity.x = std::cos(angle) * speed;
        particle.velocity.y = std::sin(angle) * speed;
        storage.set(i, particle);
    }
}

template <typename Storage>
void SimulationEngine::stepRange(Storage& storage,
                                 std::size_t begin,
                                 std::size_t end,
                                 double deltaTime,
                                 double lowX,
                                 double highX,
                                 double lowY,
                                 double highY) noexcept {
    for (std::size_t i = begin; i < end; ++i) {
        reflectAxis(storage.posX(i), storage.velX(i), lowX, highX, deltaTime);
        reflectAxis(storage.posY(i), storage.velY(i), lowY, highY, deltaTime);
    }
}

void SimulationEngine::step() {
    const double dt = config_.deltaTime;
    const double lowX = config_.particleRadius;
    const double highX = config_.boundsWidth - config_.particleRadius;
    const double lowY = config_.particleRadius;
    const double highY = config_.boundsHeight - config_.particleRadius;
    const std::size_t count = config_.particleCount;

    auto runRange = [&](std::size_t begin, std::size_t end, std::size_t /*workerIndex*/) {
        std::visit(
            [&](auto& storage) {
                stepRange(storage, begin, end, dt, lowX, highX, lowY, highY);
            },
            storage_);
    };

    if (config_.threadCount <= 1 || count < kParallelThreshold) {
        runRange(0, count, 0);
    } else {
        pool_->parallelFor(count, runRange);
    }
    ++stepCount_;
}

const SimulationConfig& SimulationEngine::config() const noexcept {
    return config_;
}

std::uint64_t SimulationEngine::stepCount() const noexcept {
    return stepCount_;
}

ParticleLayout SimulationEngine::layout() const noexcept {
    return config_.layout;
}

std::size_t SimulationEngine::threadCount() const noexcept {
    return config_.threadCount;
}

std::size_t SimulationEngine::particleCount() const noexcept {
    return config_.particleCount;
}

std::size_t SimulationEngine::memoryUsageBytes() const noexcept {
    return std::visit(
        [](const auto& storage) { return storage.memoryUsageBytes(); }, storage_);
}

Particle SimulationEngine::particle(std::size_t index) const {
    if (index >= config_.particleCount) {
        throw std::out_of_range("particle index out of range");
    }
    return std::visit([index](const auto& storage) { return storage.get(index); }, storage_);
}

std::vector<Particle> SimulationEngine::snapshot() const {
    return std::visit(
        [this](const auto& storage) {
            std::vector<Particle> result;
            result.reserve(config_.particleCount);
            for (std::size_t i = 0; i < config_.particleCount; ++i) {
                result.push_back(storage.get(i));
            }
            return result;
        },
        storage_);
}

template <typename Storage>
double SimulationEngine::energyOf(const Storage& storage) const noexcept {
    double energy = 0.0;
    const std::size_t count = storage.size();
    for (std::size_t i = 0; i < count; ++i) {
        const double vx = storage.velX(i);
        const double vy = storage.velY(i);
        energy += 0.5 * (vx * vx + vy * vy);
    }
    return energy;
}

template <typename Storage>
double SimulationEngine::meanSpeedOf(const Storage& storage) const noexcept {
    const std::size_t count = storage.size();
    if (count == 0) {
        return 0.0;
    }
    double total = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        total += std::hypot(storage.velX(i), storage.velY(i));
    }
    return total / static_cast<double>(count);
}

template <typename Storage>
double SimulationEngine::checksumOf(const Storage& storage) const noexcept {
    double sum = 0.0;
    const std::size_t count = storage.size();
    for (std::size_t i = 0; i < count; ++i) {
        sum += storage.posX(i) + storage.posY(i) + storage.velX(i) + storage.velY(i);
    }
    return sum;
}

double SimulationEngine::kineticEnergy() const noexcept {
    return std::visit([this](const auto& storage) { return energyOf(storage); }, storage_);
}

double SimulationEngine::meanSpeed() const noexcept {
    return std::visit([this](const auto& storage) { return meanSpeedOf(storage); }, storage_);
}

double SimulationEngine::stateChecksum() const noexcept {
    return std::visit([this](const auto& storage) { return checksumOf(storage); }, storage_);
}

}  // namespace flux
