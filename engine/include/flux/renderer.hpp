#pragma once

#include "flux/particle.hpp"

#include <span>
#include <string>
#include <vector>

namespace flux {

/// Backend-independent renderer interface.
///
/// Future GPU backends (D3D11, Vulkan, OpenGL, bgfx) implement this interface.
/// The engine core never depends on a specific graphics API.
class Renderer {
public:
    virtual ~Renderer() = default;

    /// Start a frame with a pixel grid of width x height cells.
    virtual void beginFrame(int width, int height) = 0;

    /// Submit particles for drawing. Positions are in [0, worldWidth] x
    /// [0, worldHeight].
    virtual void drawParticles(std::span<const Particle> particles,
                               double worldWidth,
                               double worldHeight) = 0;

    /// Finish the frame and make it available to the caller.
    virtual void endFrame() = 0;
};

/// Headless renderer that discards all draw calls.
class NullRenderer final : public Renderer {
public:
    void beginFrame(int width, int height) override;
    void drawParticles(std::span<const Particle> particles,
                       double worldWidth,
                       double worldHeight) override;
    void endFrame() override;
};

/// Terminal renderer that rasterizes particles into a character grid.
class AsciiRenderer final : public Renderer {
public:
    void beginFrame(int width, int height) override;
    void drawParticles(std::span<const Particle> particles,
                       double worldWidth,
                       double worldHeight) override;
    void endFrame() override;

    /// Return the last completed frame. Row 0 is world y = 0.
    [[nodiscard]] const std::string& frame() const noexcept;

private:
    int width_{0};
    int height_{0};
    std::vector<char> cells_;
    std::string frame_;
    bool frameReady_{false};
};

}  // namespace flux
