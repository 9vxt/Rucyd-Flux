#include "flux/renderer.hpp"

#include <algorithm>
#include <stdexcept>

namespace flux {

void NullRenderer::beginFrame(int /*width*/, int /*height*/) {}

void NullRenderer::drawParticles(std::span<const Particle> /*particles*/,
                                 double /*worldWidth*/,
                                 double /*worldHeight*/) {}

void NullRenderer::endFrame() {}

void AsciiRenderer::beginFrame(int width, int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("AsciiRenderer frame size must be positive");
    }
    width_ = width;
    height_ = height;
    cells_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), ' ');
    frame_.clear();
    frameReady_ = false;
}

void AsciiRenderer::drawParticles(std::span<const Particle> particles,
                                  double worldWidth,
                                  double worldHeight) {
    if (width_ <= 0 || height_ <= 0) {
        throw std::logic_error("AsciiRenderer::drawParticles called before beginFrame");
    }
    if (worldWidth <= 0.0 || worldHeight <= 0.0) {
        throw std::invalid_argument("world size must be positive");
    }

    for (const Particle& particle : particles) {
        const double u = particle.position.x / worldWidth;
        const double v = particle.position.y / worldHeight;
        int column = static_cast<int>(u * width_);
        int row = static_cast<int>(v * height_);
        column = std::clamp(column, 0, width_ - 1);
        row = std::clamp(row, 0, height_ - 1);
        cells_[static_cast<std::size_t>(row) * static_cast<std::size_t>(width_) +
               static_cast<std::size_t>(column)] = 'o';
    }
}

void AsciiRenderer::endFrame() {
    if (width_ <= 0 || height_ <= 0) {
        throw std::logic_error("AsciiRenderer::endFrame called before beginFrame");
    }
    frame_.clear();
    frame_.reserve(static_cast<std::size_t>(height_) *
                   (static_cast<std::size_t>(width_) + 1));
    for (int row = 0; row < height_; ++row) {
        const std::size_t offset = static_cast<std::size_t>(row) *
                                   static_cast<std::size_t>(width_);
        frame_.append(&cells_[offset], static_cast<std::size_t>(width_));
        frame_.push_back('\n');
    }
    frameReady_ = true;
}

const std::string& AsciiRenderer::frame() const noexcept {
    return frame_;
}

}  // namespace flux
