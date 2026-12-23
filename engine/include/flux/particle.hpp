#pragma once

namespace flux {

/// A 2D vector in world units. Simple value type with no heap allocation.
struct Vec2 {
    double x{0.0};
    double y{0.0};

    constexpr Vec2 operator+(const Vec2& other) const noexcept {
        return {x + other.x, y + other.y};
    }

    constexpr Vec2 operator-(const Vec2& other) const noexcept {
        return {x - other.x, y - other.y};
    }

    constexpr Vec2 operator*(double scale) const noexcept {
        return {x * scale, y * scale};
    }

    Vec2& operator+=(const Vec2& other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }
};

/// A single CPU-simulated particle.
struct Particle {
    Vec2 position{};
    Vec2 velocity{};
};

}  // namespace flux
