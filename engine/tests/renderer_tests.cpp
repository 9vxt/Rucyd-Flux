#include "test_framework.hpp"

#include "flux/renderer.hpp"

#include <stdexcept>
#include <string>
#include <vector>

FLUX_TEST(null_renderer_accepts_draw_calls) {
    flux::NullRenderer renderer;
    std::vector<flux::Particle> particles(4);
    renderer.beginFrame(80, 40);
    renderer.drawParticles(particles, 1.0, 1.0);
    renderer.endFrame();
}

FLUX_TEST(ascii_renderer_places_particle_in_expected_cell) {
    flux::AsciiRenderer renderer;
    renderer.beginFrame(10, 5);

    flux::Particle particle{};
    particle.position = {0.5, 0.5};
    renderer.drawParticles(std::span<const flux::Particle>(&particle, 1), 1.0, 1.0);
    renderer.endFrame();

    const std::string& frame = renderer.frame();
    // 5 rows, each 10 characters plus a newline.
    REQUIRE_EQ(frame.size(), static_cast<std::size_t>(5 * 11));
    REQUIRE(frame[0] == ' ' || frame[0] == 'o');
    // column = int(0.5 * 10) = 5, row = int(0.5 * 5) = 2
    const std::size_t index = 2 * 11 + 5;
    REQUIRE_EQ(frame[index], 'o');
}

FLUX_TEST(ascii_renderer_clamps_out_of_range_particles) {
    flux::AsciiRenderer renderer;
    renderer.beginFrame(4, 3);

    flux::Particle particle{};
    particle.position = {5.0, -2.0};
    renderer.drawParticles(std::span<const flux::Particle>(&particle, 1), 1.0, 1.0);
    renderer.endFrame();

    const std::string& frame = renderer.frame();
    REQUIRE_EQ(frame.size(), static_cast<std::size_t>(3 * 5));
    // Clamped to column 3, row 0.
    REQUIRE_EQ(frame[3], 'o');
}

FLUX_TEST(ascii_renderer_rejects_invalid_frame_and_order) {
    flux::AsciiRenderer renderer;
    REQUIRE_THROWS(renderer.beginFrame(0, 10), std::invalid_argument);
    REQUIRE_THROWS(renderer.beginFrame(10, 0), std::invalid_argument);
    REQUIRE_THROWS(renderer.endFrame(), std::logic_error);
    REQUIRE_THROWS(renderer.drawParticles({}, 1.0, 1.0), std::logic_error);

    renderer.beginFrame(10, 10);
    REQUIRE_THROWS(renderer.drawParticles({}, 0.0, 1.0), std::invalid_argument);
}
