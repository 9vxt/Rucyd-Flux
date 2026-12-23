#include "test_framework.hpp"

#include "flux/simulation.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace {

constexpr double kEpsilon = 1e-12;

bool sameState(const flux::Simulation& a, const flux::Simulation& b) {
    const auto pa = a.particles();
    const auto pb = b.particles();
    if (pa.size() != pb.size()) {
        return false;
    }
    for (std::size_t i = 0; i < pa.size(); ++i) {
        if (pa[i].position.x != pb[i].position.x ||
            pa[i].position.y != pb[i].position.y ||
            pa[i].velocity.x != pb[i].velocity.x ||
            pa[i].velocity.y != pb[i].velocity.y) {
            return false;
        }
    }
    return true;
}

}  // namespace

FLUX_TEST(init_count_matches_config) {
    flux::SimulationConfig config{};
    config.particleCount = 257;
    const flux::Simulation simulation(config);
    REQUIRE_EQ(simulation.particles().size(), static_cast<std::size_t>(257));
    REQUIRE_EQ(simulation.stepCount(), static_cast<std::uint64_t>(0));
}

FLUX_TEST(init_positions_and_speeds_are_in_range) {
    flux::SimulationConfig config{};
    config.particleCount = 4096;
    config.boundsWidth = 2.5;
    config.boundsHeight = 1.5;
    config.minSpeed = 0.1;
    config.maxSpeed = 0.9;
    config.particleRadius = 0.02;
    const flux::Simulation simulation(config);

    for (const flux::Particle& particle : simulation.particles()) {
        REQUIRE(particle.position.x >= config.particleRadius - kEpsilon);
        REQUIRE(particle.position.x <= config.boundsWidth - config.particleRadius + kEpsilon);
        REQUIRE(particle.position.y >= config.particleRadius - kEpsilon);
        REQUIRE(particle.position.y <= config.boundsHeight - config.particleRadius + kEpsilon);

        const double speed = std::hypot(particle.velocity.x, particle.velocity.y);
        REQUIRE(speed >= config.minSpeed - 1e-9);
        REQUIRE(speed <= config.maxSpeed + 1e-9);
    }
}

FLUX_TEST(init_is_deterministic_for_same_seed) {
    flux::SimulationConfig config{};
    config.particleCount = 512;
    config.seed = 424242;
    const flux::Simulation a(config);
    const flux::Simulation b(config);
    REQUIRE(sameState(a, b));
}

FLUX_TEST(init_differs_for_different_seed) {
    flux::SimulationConfig config{};
    config.particleCount = 128;
    config.seed = 1;
    const flux::Simulation a(config);
    config.seed = 2;
    const flux::Simulation b(config);
    REQUIRE(!sameState(a, b));
}

FLUX_TEST(step_moves_particles_and_counts_steps) {
    flux::SimulationConfig config{};
    config.particleCount = 64;
    config.minSpeed = 0.2;
    config.maxSpeed = 0.4;
    flux::Simulation simulation(config);
    const auto before = std::vector<flux::Particle>(
        simulation.particles().begin(), simulation.particles().end());

    simulation.step();
    REQUIRE_EQ(simulation.stepCount(), static_cast<std::uint64_t>(1));

    bool moved = false;
    const auto after = simulation.particles();
    for (std::size_t i = 0; i < after.size(); ++i) {
        if (after[i].position.x != before[i].position.x ||
            after[i].position.y != before[i].position.y) {
            moved = true;
        }
    }
    REQUIRE(moved);
}

FLUX_TEST(particles_stay_in_bounds_over_many_steps) {
    flux::SimulationConfig config{};
    config.particleCount = 1024;
    config.minSpeed = 0.05;
    config.maxSpeed = 20.0;
    config.particleRadius = 0.01;
    flux::Simulation simulation(config);

    for (int i = 0; i < 1000; ++i) {
        simulation.step();
        for (const flux::Particle& particle : simulation.particles()) {
            REQUIRE(particle.position.x >= config.particleRadius - kEpsilon);
            REQUIRE(particle.position.x <= config.boundsWidth - config.particleRadius + kEpsilon);
            REQUIRE(particle.position.y >= config.particleRadius - kEpsilon);
            REQUIRE(particle.position.y <= config.boundsHeight - config.particleRadius + kEpsilon);
        }
    }
    REQUIRE_EQ(simulation.stepCount(), static_cast<std::uint64_t>(1000));
}

FLUX_TEST(reflect_axis_reflects_at_upper_bound) {
    double position = 0.9;
    double velocity = 1.0;
    flux::reflectAxis(position, velocity, 0.0, 1.0, 0.2);
    REQUIRE_NEAR(position, 0.9, kEpsilon);
    REQUIRE_NEAR(velocity, -1.0, kEpsilon);
}

FLUX_TEST(reflect_axis_reflects_at_lower_bound) {
    double position = 0.1;
    double velocity = -1.0;
    flux::reflectAxis(position, velocity, 0.0, 1.0, 0.2);
    REQUIRE_NEAR(position, 0.1, kEpsilon);
    REQUIRE_NEAR(velocity, 1.0, kEpsilon);
}

FLUX_TEST(reflect_axis_handles_multiple_reflections_in_one_step) {
    double position = 0.5;
    double velocity = 1.0;
    // Travel 3.0 units in a [0, 1] span: 3 reflections -> velocity flips.
    flux::reflectAxis(position, velocity, 0.0, 1.0, 3.0);
    REQUIRE_NEAR(position, 0.5, kEpsilon);
    REQUIRE_NEAR(velocity, -1.0, kEpsilon);

    position = 0.5;
    velocity = 1.0;
    // Travel 4.0 units: 4 reflections -> velocity keeps sign.
    flux::reflectAxis(position, velocity, 0.0, 1.0, 4.0);
    REQUIRE_NEAR(position, 0.5, kEpsilon);
    REQUIRE_NEAR(velocity, 1.0, kEpsilon);
}

FLUX_TEST(huge_delta_time_keeps_particles_in_bounds) {
    flux::SimulationConfig config{};
    config.particleCount = 16;
    config.deltaTime = 100.0;
    config.minSpeed = 0.5;
    config.maxSpeed = 0.5;
    config.particleRadius = 0.005;
    flux::Simulation simulation(config);
    simulation.step();

    for (const flux::Particle& particle : simulation.particles()) {
        REQUIRE(particle.position.x >= config.particleRadius - kEpsilon);
        REQUIRE(particle.position.x <= config.boundsWidth - config.particleRadius + kEpsilon);
        REQUIRE(particle.position.y >= config.particleRadius - kEpsilon);
        REQUIRE(particle.position.y <= config.boundsHeight - config.particleRadius + kEpsilon);
    }
}

FLUX_TEST(simulation_is_deterministic_after_steps_and_reset) {
    flux::SimulationConfig config{};
    config.particleCount = 300;
    config.seed = 998877;
    flux::Simulation a(config);
    flux::Simulation b(config);

    for (int i = 0; i < 120; ++i) {
        a.step();
        b.step();
    }
    REQUIRE(sameState(a, b));

    const auto stateAfter120 = std::vector<flux::Particle>(a.particles().begin(), a.particles().end());
    a.reset();
    REQUIRE_EQ(a.stepCount(), static_cast<std::uint64_t>(0));
    REQUIRE(sameState(a, b) == false);

    for (int i = 0; i < 120; ++i) {
        a.step();
    }
    // Same seed and same steps must reproduce the same state exactly.
    for (std::size_t i = 0; i < a.particles().size(); ++i) {
        REQUIRE_EQ(a.particles()[i].position.x, stateAfter120[i].position.x);
        REQUIRE_EQ(a.particles()[i].position.y, stateAfter120[i].position.y);
        REQUIRE_EQ(a.particles()[i].velocity.x, stateAfter120[i].velocity.x);
        REQUIRE_EQ(a.particles()[i].velocity.y, stateAfter120[i].velocity.y);
    }
}

FLUX_TEST(zero_speed_simulation_has_zero_energy_and_no_motion) {
    flux::SimulationConfig config{};
    config.particleCount = 8;
    config.minSpeed = 0.0;
    config.maxSpeed = 0.0;
    flux::Simulation simulation(config);
    const auto before = std::vector<flux::Particle>(
        simulation.particles().begin(), simulation.particles().end());
    simulation.step();

    REQUIRE_NEAR(simulation.meanSpeed(), 0.0, kEpsilon);
    REQUIRE_NEAR(simulation.kineticEnergy(), 0.0, kEpsilon);
    for (std::size_t i = 0; i < before.size(); ++i) {
        REQUIRE_NEAR(simulation.particles()[i].position.x, before[i].position.x, kEpsilon);
        REQUIRE_NEAR(simulation.particles()[i].position.y, before[i].position.y, kEpsilon);
    }
}

FLUX_TEST(config_validation_rejects_invalid_values) {
    flux::SimulationConfig config{};
    config.particleCount = 0;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.deltaTime = 0.0;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.deltaTime = -1.0;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.deltaTime = std::numeric_limits<double>::quiet_NaN();
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.boundsWidth = 0.0;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.boundsHeight = -1.0;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.minSpeed = -0.1;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.minSpeed = 0.5;
    config.maxSpeed = 0.1;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.particleRadius = 0.5;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = flux::SimulationConfig{};
    config.particleRadius = -0.01;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);
}
