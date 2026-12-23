#include "flux/spatial_grid.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace flux {

namespace {

bool finite(double value) {
    return std::isfinite(value);
}

}  // namespace

UniformGrid::UniformGrid(double worldWidth, double worldHeight, double cellSize)
    : worldWidth_(worldWidth), worldHeight_(worldHeight), cellSize_(cellSize) {
    if (!finite(worldWidth_) || !finite(worldHeight_) || !finite(cellSize_)) {
        throw std::invalid_argument("grid sizes must be finite");
    }
    if (worldWidth_ <= 0.0 || worldHeight_ <= 0.0) {
        throw std::invalid_argument("grid world size must be positive");
    }
    if (cellSize_ <= 0.0) {
        throw std::invalid_argument("grid cellSize must be positive");
    }

    const double cols = std::ceil(worldWidth_ / cellSize_);
    const double rows = std::ceil(worldHeight_ / cellSize_);
    if (!finite(cols) || !finite(rows) || cols < 1.0 || rows < 1.0) {
        throw std::invalid_argument("grid cell size is not usable");
    }
    if (cols > static_cast<double>(kMaxCells) || rows > static_cast<double>(kMaxCells) ||
        cols * rows > static_cast<double>(kMaxCells)) {
        throw std::invalid_argument("grid cell count exceeds the allowed maximum");
    }
    columns_ = static_cast<std::size_t>(cols);
    rows_ = static_cast<std::size_t>(rows);
    offsets_.assign(cellCount() + 1, 0);
}

void UniformGrid::build(std::span<const Particle> particles) {
    if (particles.size() > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
        throw std::length_error("too many particles for 32-bit grid indices");
    }

    // Validate positions and count particles per cell.
    std::vector<std::uint32_t> counts(cellCount(), 0);
    for (const Particle& particle : particles) {
        if (!finite(particle.position.x) || !finite(particle.position.y)) {
            throw std::invalid_argument("particle position must be finite");
        }
        const std::size_t cell = cellIndex(particle.position.x, particle.position.y);
        ++counts[cell];
    }

    offsets_.assign(cellCount() + 1, 0);
    for (std::size_t cell = 0; cell < cellCount(); ++cell) {
        offsets_[cell + 1] = offsets_[cell] + counts[cell];
    }

    indices_.resize(particles.size());
    posX_.resize(particles.size());
    posY_.resize(particles.size());
    std::vector<std::uint32_t> cursor(offsets_.begin(), offsets_.end() - 1);
    for (std::size_t i = 0; i < particles.size(); ++i) {
        const Particle& particle = particles[i];
        posX_[i] = particle.position.x;
        posY_[i] = particle.position.y;
        const std::size_t cell = cellIndex(particle.position.x, particle.position.y);
        indices_[cursor[cell]++] = static_cast<std::uint32_t>(i);
    }

    particleCount_ = static_cast<std::uint32_t>(particles.size());
    nonEmptyCellCount_ = 0;
    maxCellOccupancy_ = 0;
    for (std::size_t cell = 0; cell < cellCount(); ++cell) {
        const std::size_t occupancy = offsets_[cell + 1] - offsets_[cell];
        if (occupancy > 0) {
            ++nonEmptyCellCount_;
        }
        maxCellOccupancy_ = std::max(maxCellOccupancy_, occupancy);
    }
}

double UniformGrid::worldWidth() const noexcept { return worldWidth_; }
double UniformGrid::worldHeight() const noexcept { return worldHeight_; }
double UniformGrid::cellSize() const noexcept { return cellSize_; }
std::size_t UniformGrid::columns() const noexcept { return columns_; }
std::size_t UniformGrid::rows() const noexcept { return rows_; }
std::size_t UniformGrid::cellCount() const noexcept { return columns_ * rows_; }
std::size_t UniformGrid::particleCount() const noexcept { return particleCount_; }
std::size_t UniformGrid::nonEmptyCellCount() const noexcept { return nonEmptyCellCount_; }
std::size_t UniformGrid::maxCellOccupancy() const noexcept { return maxCellOccupancy_; }

std::size_t UniformGrid::axisCell(double value, double span, std::size_t count) const {
    const double clamped = std::clamp(value, 0.0, span);
    const double scaled = std::floor(clamped / cellSize_);
    if (scaled <= 0.0) {
        return 0;
    }
    if (scaled >= static_cast<double>(count)) {
        return count - 1;
    }
    return static_cast<std::size_t>(scaled);
}

std::size_t UniformGrid::cellIndex(double x, double y) const {
    if (!finite(x) || !finite(y)) {
        throw std::invalid_argument("cell index coordinates must be finite");
    }
    const std::size_t column = axisCell(x, worldWidth_, columns_);
    const std::size_t row = axisCell(y, worldHeight_, rows_);
    return row * columns_ + column;
}

std::span<const std::uint32_t> UniformGrid::cellParticles(std::size_t cell) const {
    if (cell >= cellCount()) {
        throw std::out_of_range("grid cell index out of range");
    }
    if (indices_.empty()) {
        return {};
    }
    const std::size_t begin = offsets_[cell];
    const std::size_t end = offsets_[cell + 1];
    return std::span<const std::uint32_t>(indices_.data() + begin, end - begin);
}

void UniformGrid::queryRadius(double x,
                              double y,
                              double radius,
                              std::vector<std::uint32_t>& out) const {
    out.clear();
    if (!finite(x) || !finite(y)) {
        throw std::invalid_argument("query position must be finite");
    }
    if (!finite(radius) || radius < 0.0) {
        throw std::invalid_argument("query radius must be finite and non-negative");
    }
    if (particleCount_ == 0) {
        return;
    }

    const std::size_t columnBegin = axisCell(x - radius, worldWidth_, columns_);
    const std::size_t columnEnd = axisCell(x + radius, worldWidth_, columns_);
    const std::size_t rowBegin = axisCell(y - radius, worldHeight_, rows_);
    const std::size_t rowEnd = axisCell(y + radius, worldHeight_, rows_);
    const double radiusSquared = radius * radius;

    for (std::size_t row = rowBegin; row <= rowEnd; ++row) {
        for (std::size_t column = columnBegin; column <= columnEnd; ++column) {
            const std::size_t cell = row * columns_ + column;
            const std::uint32_t begin = offsets_[cell];
            const std::uint32_t end = offsets_[cell + 1];
            for (std::uint32_t pos = begin; pos < end; ++pos) {
                const std::uint32_t index = indices_[pos];
                const double dx = posX_[index] - x;
                const double dy = posY_[index] - y;
                if (dx * dx + dy * dy <= radiusSquared) {
                    out.push_back(index);
                }
            }
        }
    }
    std::sort(out.begin(), out.end());
}

std::vector<std::uint32_t> UniformGrid::queryRadius(double x,
                                                    double y,
                                                    double radius) const {
    std::vector<std::uint32_t> out;
    queryRadius(x, y, radius, out);
    return out;
}

void bruteForceRadiusQuery(std::span<const Particle> particles,
                           double x,
                           double y,
                           double radius,
                           std::vector<std::uint32_t>& out) {
    out.clear();
    if (!finite(x) || !finite(y)) {
        throw std::invalid_argument("query position must be finite");
    }
    if (!finite(radius) || radius < 0.0) {
        throw std::invalid_argument("query radius must be finite and non-negative");
    }
    if (particles.size() > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
        throw std::length_error("too many particles for 32-bit query indices");
    }
    const double radiusSquared = radius * radius;
    for (std::size_t i = 0; i < particles.size(); ++i) {
        const double dx = particles[i].position.x - x;
        const double dy = particles[i].position.y - y;
        if (dx * dx + dy * dy <= radiusSquared) {
            out.push_back(static_cast<std::uint32_t>(i));
        }
    }
}

}  // namespace flux
