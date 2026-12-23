#pragma once

#include "flux/particle.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace flux {

/// Uniform spatial grid over [0, worldWidth] x [0, worldHeight].
///
/// Particles are stored in compressed row form: one contiguous index array
/// grouped by cell, with offsets into it. The grid is an optional index; the
/// simulation core does not require it. Positions outside the world are
/// clamped to the nearest border cell, and empty cells cost only one offset.
class UniformGrid {
public:
    /// Guard against accidental huge allocations (for example a tiny cellSize).
    static constexpr std::size_t kMaxCells = 16'777'216;

    /// Throws std::invalid_argument for non-positive or non-finite sizes, or
    /// when the cell count would exceed kMaxCells.
    UniformGrid(double worldWidth, double worldHeight, double cellSize);

    /// Replace the cell contents with the given particles. Particle positions
    /// must be finite. Throws std::invalid_argument otherwise, and
    /// std::length_error when particles.size() exceeds 32-bit indices.
    void build(std::span<const Particle> particles);

    [[nodiscard]] double worldWidth() const noexcept;
    [[nodiscard]] double worldHeight() const noexcept;
    [[nodiscard]] double cellSize() const noexcept;
    [[nodiscard]] std::size_t columns() const noexcept;
    [[nodiscard]] std::size_t rows() const noexcept;
    [[nodiscard]] std::size_t cellCount() const noexcept;
    [[nodiscard]] std::size_t particleCount() const noexcept;
    [[nodiscard]] std::size_t nonEmptyCellCount() const noexcept;
    [[nodiscard]] std::size_t maxCellOccupancy() const noexcept;

    /// Cell index for a position. Coordinates outside the world clamp to the
    /// nearest border cell. Non-finite values throw std::invalid_argument.
    [[nodiscard]] std::size_t cellIndex(double x, double y) const;

    /// Particle indices in one cell. Throws std::out_of_range for a bad cell.
    [[nodiscard]] std::span<const std::uint32_t> cellParticles(std::size_t cell) const;

    /// Fill out with indices of particles whose center is within distance
    /// <= radius of (x, y), sorted ascending. Throws std::invalid_argument for
    /// non-finite inputs or a negative radius.
    void queryRadius(double x,
                     double y,
                     double radius,
                     std::vector<std::uint32_t>& out) const;

    /// Convenience version of queryRadius that returns a new vector.
    [[nodiscard]] std::vector<std::uint32_t> queryRadius(double x,
                                                         double y,
                                                         double radius) const;

private:
    [[nodiscard]] std::size_t axisCell(double value, double span, std::size_t count) const;

    double worldWidth_;
    double worldHeight_;
    double cellSize_;
    std::size_t columns_;
    std::size_t rows_;
    std::vector<std::uint32_t> offsets_;  // size cellCount + 1
    std::vector<std::uint32_t> indices_;
    std::vector<double> posX_;  // copied at build time for distance checks
    std::vector<double> posY_;
    std::uint32_t particleCount_{0};
    std::size_t nonEmptyCellCount_{0};
    std::size_t maxCellOccupancy_{0};
};

/// Simple O(N) reference query with the same contract as UniformGrid::queryRadius.
/// Used to check the grid and as the brute-force baseline in benchmarks.
void bruteForceRadiusQuery(std::span<const Particle> particles,
                           double x,
                           double y,
                           double radius,
                           std::vector<std::uint32_t>& out);

}  // namespace flux
