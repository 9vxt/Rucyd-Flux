#pragma once

#include "flux/particle.hpp"

#include <cstddef>
#include <vector>

namespace flux {

/// Memory layout of the particle data.
enum class ParticleLayout {
    AoS,  ///< Array of Structures: one Particle per array element.
    SoA,  ///< Structure of Arrays: one contiguous array per component.
};

/// Array of Structures storage. Position and velocity of one particle are
/// adjacent in memory.
struct AoSStorage {
    static constexpr ParticleLayout layout = ParticleLayout::AoS;

    std::vector<Particle> particles;

    void resize(std::size_t count) { particles.resize(count); }
    [[nodiscard]] std::size_t size() const noexcept { return particles.size(); }

    /// Bytes used by the particle data (not container overhead).
    [[nodiscard]] std::size_t memoryUsageBytes() const noexcept {
        return particles.size() * sizeof(Particle);
    }

    [[nodiscard]] double& posX(std::size_t i) noexcept { return particles[i].position.x; }
    [[nodiscard]] double& posY(std::size_t i) noexcept { return particles[i].position.y; }
    [[nodiscard]] double& velX(std::size_t i) noexcept { return particles[i].velocity.x; }
    [[nodiscard]] double& velY(std::size_t i) noexcept { return particles[i].velocity.y; }

    [[nodiscard]] double posX(std::size_t i) const noexcept { return particles[i].position.x; }
    [[nodiscard]] double posY(std::size_t i) const noexcept { return particles[i].position.y; }
    [[nodiscard]] double velX(std::size_t i) const noexcept { return particles[i].velocity.x; }
    [[nodiscard]] double velY(std::size_t i) const noexcept { return particles[i].velocity.y; }

    void set(std::size_t i, const Particle& particle) noexcept { particles[i] = particle; }
    [[nodiscard]] Particle get(std::size_t i) const noexcept { return particles[i]; }
};

/// Structure of Arrays storage. Each component has its own contiguous array.
struct SoAStorage {
    static constexpr ParticleLayout layout = ParticleLayout::SoA;

    std::vector<double> posX_;
    std::vector<double> posY_;
    std::vector<double> velX_;
    std::vector<double> velY_;

    void resize(std::size_t count) {
        posX_.resize(count);
        posY_.resize(count);
        velX_.resize(count);
        velY_.resize(count);
    }

    [[nodiscard]] std::size_t size() const noexcept { return posX_.size(); }

    /// Bytes used by the particle data (not container overhead).
    [[nodiscard]] std::size_t memoryUsageBytes() const noexcept {
        return (posX_.size() + posY_.size() + velX_.size() + velY_.size()) * sizeof(double);
    }

    [[nodiscard]] double& posX(std::size_t i) noexcept { return posX_[i]; }
    [[nodiscard]] double& posY(std::size_t i) noexcept { return posY_[i]; }
    [[nodiscard]] double& velX(std::size_t i) noexcept { return velX_[i]; }
    [[nodiscard]] double& velY(std::size_t i) noexcept { return velY_[i]; }

    [[nodiscard]] double posX(std::size_t i) const noexcept { return posX_[i]; }
    [[nodiscard]] double posY(std::size_t i) const noexcept { return posY_[i]; }
    [[nodiscard]] double velX(std::size_t i) const noexcept { return velX_[i]; }
    [[nodiscard]] double velY(std::size_t i) const noexcept { return velY_[i]; }

    void set(std::size_t i, const Particle& particle) noexcept {
        posX_[i] = particle.position.x;
        posY_[i] = particle.position.y;
        velX_[i] = particle.velocity.x;
        velY_[i] = particle.velocity.y;
    }

    [[nodiscard]] Particle get(std::size_t i) const noexcept {
        return Particle{Vec2{posX_[i], posY_[i]}, Vec2{velX_[i], velY_[i]}};
    }
};

}  // namespace flux
