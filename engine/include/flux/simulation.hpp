#pragma once

#include "flux/particle.hpp"
#include "flux/storage.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace flux {

/// Configuration for a deterministic CPU particle simulation.
struct SimulationConfig {
    std::size_t particleCount{1024};
    std::uint32_t seed{1337};
    double deltaTime{1.0 / 60.0};
    double boundsWidth{1.0};
    double boundsHeight{1.0};
    double minSpeed{0.05};
    double maxSpeed{0.5};
    double particleRadius{0.005};
    /// Used by SimulationEngine. Simulation is the AoS single-thread reference.
    ParticleLayout layout{ParticleLayout::AoS};
    /// Total worker threads including the calling thread. Used by SimulationEngine.
    std::size_t threadCount{1};
};

/// Throws std::invalid_argument when the configuration is not usable.
void validateConfig(const SimulationConfig& config);

/// Advance one axis of a particle with elastic reflection at [low, high].
///
/// Exposed so that reflection behaviour can be tested directly.
void reflectAxis(double& position,
                 double& velocity,
                 double low,
                 double high,
                 double deltaTime);

/// Deterministic particle simulation: the single-threaded AoS reference.
///
/// The same configuration always produces the same initial state and the
/// same sequence of states. Random input comes from std::mt19937 only, so
/// results do not depend on library floating-point distributions.
///
/// Use SimulationEngine for SoA storage or multiple worker threads.
class Simulation {
public:
    /// Throws std::invalid_argument for an invalid configuration, and also if
    /// layout is not AoS or threadCount is not 1.
    explicit Simulation(SimulationConfig config);

    /// Recreate the initial state from the configured seed and reset stepCount.
    void reset();

    /// Advance the simulation by one configured delta time.
    void step();

    [[nodiscard]] std::span<const Particle> particles() const noexcept;
    [[nodiscard]] const SimulationConfig& config() const noexcept;
    [[nodiscard]] std::uint64_t stepCount() const noexcept;

    /// Sum of 0.5 * speed^2 over all particles. Mass is treated as 1.
    [[nodiscard]] double kineticEnergy() const noexcept;

    /// Arithmetic mean of particle speeds. Returns 0 for an empty span.
    [[nodiscard]] double meanSpeed() const noexcept;

private:
    void initialize();

    SimulationConfig config_;
    std::vector<Particle> particles_;
    std::uint64_t stepCount_{0};
};

}  // namespace flux
