#pragma once

#include "flux/simulation.hpp"
#include "flux/storage.hpp"
#include "flux/worker_pool.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

namespace flux {

/// Simulation backend with configurable memory layout and worker threads.
///
/// Initialization uses the same RNG sequence and mapping as Simulation, so for
/// the same configuration the initial state is bit-identical to the reference.
/// Each particle is updated independently. Partitioning particles across
/// threads therefore does not change any per-particle arithmetic: the state
/// after any number of steps is bit-identical for AoS and SoA, and for every
/// thread count. threadCount only changes speed, not results.
class SimulationEngine {
public:
    /// Throws std::invalid_argument for an invalid configuration. Creates the
    /// worker pool once; no threads are created per step.
    explicit SimulationEngine(SimulationConfig config);

    /// Recreate the initial state from the configured seed and reset stepCount.
    void reset();

    /// Advance the simulation by one configured delta time.
    void step();

    [[nodiscard]] const SimulationConfig& config() const noexcept;
    [[nodiscard]] std::uint64_t stepCount() const noexcept;
    [[nodiscard]] ParticleLayout layout() const noexcept;
    [[nodiscard]] std::size_t threadCount() const noexcept;
    [[nodiscard]] std::size_t particleCount() const noexcept;

    /// Bytes used by the particle data arrays (container overhead excluded).
    [[nodiscard]] std::size_t memoryUsageBytes() const noexcept;

    /// Throws std::out_of_range when index >= particleCount().
    [[nodiscard]] Particle particle(std::size_t index) const;

    /// Copy all particles to an AoS vector in index order.
    [[nodiscard]] std::vector<Particle> snapshot() const;

    /// Sum of 0.5 * speed^2 over all particles. Mass is treated as 1.
    [[nodiscard]] double kineticEnergy() const noexcept;

    /// Arithmetic mean of particle speeds. Returns 0 for no particles.
    [[nodiscard]] double meanSpeed() const noexcept;

    /// Sum of position and velocity components over all particles, in index
    /// order. Used to consume results so benchmarks cannot be optimized away.
    [[nodiscard]] double stateChecksum() const noexcept;

private:
    template <typename Storage>
    void initializeStorage(Storage& storage);

    template <typename Storage>
    void stepRange(Storage& storage,
                   std::size_t begin,
                   std::size_t end,
                   double deltaTime,
                   double lowX,
                   double highX,
                   double lowY,
                   double highY) noexcept;

    template <typename Storage>
    double energyOf(const Storage& storage) const noexcept;

    template <typename Storage>
    double meanSpeedOf(const Storage& storage) const noexcept;

    template <typename Storage>
    double checksumOf(const Storage& storage) const noexcept;

    SimulationConfig config_;
    std::variant<AoSStorage, SoAStorage> storage_;
    std::unique_ptr<WorkerPool> pool_;
    std::uint64_t stepCount_{0};
};

}  // namespace flux
