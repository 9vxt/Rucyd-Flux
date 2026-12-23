#include "test_framework.hpp"

#include "flux/simulation_engine.hpp"
#include "flux/spatial_grid.hpp"

#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

flux::Particle makeParticle(double x, double y) {
    flux::Particle p{};
    p.position = {x, y};
    return p;
}

flux::SimulationConfig gridConfig() {
    flux::SimulationConfig config{};
    config.particleCount = 1500;
    config.seed = 5150;
    config.boundsWidth = 1.0;
    config.boundsHeight = 1.0;
    config.particleRadius = 0.005;
    return config;
}

}  // namespace

FLUX_TEST(grid_constructor_validates_sizes) {
    REQUIRE_THROWS(flux::UniformGrid(0.0, 1.0, 0.1), std::invalid_argument);
    REQUIRE_THROWS(flux::UniformGrid(1.0, -1.0, 0.1), std::invalid_argument);
    REQUIRE_THROWS(flux::UniformGrid(1.0, 1.0, 0.0), std::invalid_argument);
    REQUIRE_THROWS(flux::UniformGrid(1.0, 1.0, -0.1), std::invalid_argument);
    REQUIRE_THROWS(flux::UniformGrid(std::numeric_limits<double>::quiet_NaN(), 1.0, 0.1),
                   std::invalid_argument);
    REQUIRE_THROWS(flux::UniformGrid(1.0, 1.0, std::numeric_limits<double>::infinity()),
                   std::invalid_argument);
    REQUIRE_THROWS(flux::UniformGrid(1.0, 1.0, 1e-9), std::invalid_argument);
}

FLUX_TEST(grid_dimensions_use_ceiling) {
    flux::UniformGrid grid(1.0, 1.0, 0.3);
    REQUIRE_EQ(grid.columns(), static_cast<std::size_t>(4));
    REQUIRE_EQ(grid.rows(), static_cast<std::size_t>(4));
    REQUIRE_EQ(grid.cellCount(), static_cast<std::size_t>(16));

    flux::UniformGrid exact(2.0, 1.0, 0.5);
    REQUIRE_EQ(exact.columns(), static_cast<std::size_t>(4));
    REQUIRE_EQ(exact.rows(), static_cast<std::size_t>(2));
    REQUIRE_EQ(exact.cellCount(), static_cast<std::size_t>(8));
}

FLUX_TEST(grid_cell_index_clamps_boundaries) {
    flux::UniformGrid grid(1.0, 1.0, 0.25);
    REQUIRE_EQ(grid.cellIndex(0.0, 0.0), static_cast<std::size_t>(0));
    REQUIRE_EQ(grid.cellIndex(0.24, 0.24), static_cast<std::size_t>(0));
    REQUIRE_EQ(grid.cellIndex(0.25, 0.0), static_cast<std::size_t>(1));
    REQUIRE_EQ(grid.cellIndex(1.0, 1.0), static_cast<std::size_t>(15));
    REQUIRE_EQ(grid.cellIndex(0.99, 0.99), static_cast<std::size_t>(15));
    // Out-of-world positions clamp to the nearest border cell.
    REQUIRE_EQ(grid.cellIndex(-5.0, -5.0), static_cast<std::size_t>(0));
    REQUIRE_EQ(grid.cellIndex(5.0, 5.0), static_cast<std::size_t>(15));
    REQUIRE_EQ(grid.cellIndex(-5.0, 5.0), static_cast<std::size_t>(12));
    REQUIRE_THROWS(grid.cellIndex(std::numeric_limits<double>::quiet_NaN(), 0.0),
                   std::invalid_argument);
}

FLUX_TEST(grid_build_maps_particles_and_tracks_occupancy) {
    flux::UniformGrid grid(1.0, 1.0, 0.5);  // 2x2 cells
    std::vector<flux::Particle> particles{
        makeParticle(0.1, 0.1),  // cell 0 (row 0, col 0)
        makeParticle(0.2, 0.2),  // cell 0
        makeParticle(0.9, 0.1),  // cell 1 (row 0, col 1)
        makeParticle(0.1, 0.9),  // cell 2 (row 1, col 0)
    };
    grid.build(particles);

    REQUIRE_EQ(grid.particleCount(), static_cast<std::size_t>(4));
    REQUIRE_EQ(grid.nonEmptyCellCount(), static_cast<std::size_t>(3));
    REQUIRE_EQ(grid.maxCellOccupancy(), static_cast<std::size_t>(2));

    const auto cell0 = grid.cellParticles(0);
    REQUIRE_EQ(cell0.size(), static_cast<std::size_t>(2));
    REQUIRE_EQ(cell0[0], static_cast<std::uint32_t>(0));
    REQUIRE_EQ(cell0[1], static_cast<std::uint32_t>(1));

    const auto cell1 = grid.cellParticles(1);
    REQUIRE_EQ(cell1.size(), static_cast<std::size_t>(1));
    REQUIRE_EQ(cell1[0], static_cast<std::uint32_t>(2));

    const auto cell3 = grid.cellParticles(3);  // empty cell
    REQUIRE_EQ(cell3.size(), static_cast<std::size_t>(0));

    REQUIRE_THROWS(grid.cellParticles(4), std::out_of_range);

    // Out-of-world particles clamp into border cells.
    particles.push_back(makeParticle(9.0, 9.0));  // cell 3
    grid.build(particles);
    REQUIRE_EQ(grid.cellParticles(3).size(), static_cast<std::size_t>(1));
    REQUIRE_EQ(grid.nonEmptyCellCount(), static_cast<std::size_t>(4));
}

FLUX_TEST(grid_build_validates_positions_and_empty_input) {
    flux::UniformGrid grid(1.0, 1.0, 0.5);
    grid.build({});
    REQUIRE_EQ(grid.particleCount(), static_cast<std::size_t>(0));
    REQUIRE_EQ(grid.nonEmptyCellCount(), static_cast<std::size_t>(0));
    REQUIRE_EQ(grid.maxCellOccupancy(), static_cast<std::size_t>(0));
    REQUIRE(grid.queryRadius(0.5, 0.5, 1.0).empty());

    std::vector<flux::Particle> bad{makeParticle(std::numeric_limits<double>::infinity(), 0.5)};
    REQUIRE_THROWS(grid.build(bad), std::invalid_argument);
}

FLUX_TEST(grid_query_handles_radius_zero_and_boundaries) {
    flux::UniformGrid grid(1.0, 1.0, 0.25);
    std::vector<flux::Particle> particles{
        makeParticle(0.0, 0.0),
        makeParticle(1.0, 1.0),
        makeParticle(0.5, 0.5),
    };
    grid.build(particles);

    auto exact = grid.queryRadius(0.5, 0.5, 0.0);
    REQUIRE_EQ(exact.size(), static_cast<std::size_t>(1));
    REQUIRE_EQ(exact[0], static_cast<std::uint32_t>(2));

    auto none = grid.queryRadius(0.25, 0.25, 0.0);
    REQUIRE_EQ(none.size(), static_cast<std::size_t>(0));

    auto corners = grid.queryRadius(0.0, 0.0, 0.01);
    REQUIRE_EQ(corners.size(), static_cast<std::size_t>(1));
    REQUIRE_EQ(corners[0], static_cast<std::uint32_t>(0));

    auto all = grid.queryRadius(0.5, 0.5, 10.0);
    REQUIRE_EQ(all.size(), static_cast<std::size_t>(3));
    REQUIRE_EQ(all[0], static_cast<std::uint32_t>(0));
    REQUIRE_EQ(all[1], static_cast<std::uint32_t>(1));
    REQUIRE_EQ(all[2], static_cast<std::uint32_t>(2));

    REQUIRE_THROWS(grid.queryRadius(0.5, 0.5, -0.01), std::invalid_argument);
    REQUIRE_THROWS(grid.queryRadius(0.5, 0.5, std::numeric_limits<double>::quiet_NaN()),
                   std::invalid_argument);
    REQUIRE_THROWS(grid.queryRadius(std::numeric_limits<double>::infinity(), 0.5, 0.1),
                   std::invalid_argument);
}

FLUX_TEST(grid_query_matches_brute_force_reference) {
    const flux::SimulationConfig config = gridConfig();
    flux::SimulationEngine engine(config);
    for (int i = 0; i < 20; ++i) {
        engine.step();
    }
    const std::vector<flux::Particle> particles = engine.snapshot();

    flux::UniformGrid grid(config.boundsWidth, config.boundsHeight, 0.04);
    grid.build(particles);

    std::mt19937 rng(777);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    const double radii[] = {0.0, 0.005, 0.02, 0.05, 0.2, 5.0};
    for (const double radius : radii) {
        for (int q = 0; q < 100; ++q) {
            // Include points slightly outside the world.
            const double x = unit(rng) * 1.2 - 0.1;
            const double y = unit(rng) * 1.2 - 0.1;
            std::vector<std::uint32_t> fromGrid;
            std::vector<std::uint32_t> fromReference;
            grid.queryRadius(x, y, radius, fromGrid);
            flux::bruteForceRadiusQuery(particles, x, y, radius, fromReference);
            REQUIRE(fromGrid == fromReference);
            for (std::size_t i = 1; i < fromGrid.size(); ++i) {
                REQUIRE(fromGrid[i - 1] < fromGrid[i]);
            }
        }
    }
}

FLUX_TEST(grid_rebuild_replaces_previous_contents) {
    flux::UniformGrid grid(1.0, 1.0, 0.5);
    const std::vector<flux::Particle> first{makeParticle(0.1, 0.1), makeParticle(0.2, 0.2)};
    grid.build(first);
    REQUIRE_EQ(grid.particleCount(), static_cast<std::size_t>(2));

    const std::vector<flux::Particle> second{makeParticle(0.9, 0.9)};
    grid.build(second);
    REQUIRE_EQ(grid.particleCount(), static_cast<std::size_t>(1));
    REQUIRE_EQ(grid.cellParticles(0).size(), static_cast<std::size_t>(0));
    REQUIRE_EQ(grid.cellParticles(3).size(), static_cast<std::size_t>(1));
    REQUIRE_EQ(grid.cellParticles(3)[0], static_cast<std::uint32_t>(0));
}

FLUX_TEST(grid_large_workload_matches_reference) {
    flux::SimulationConfig config = gridConfig();
    config.particleCount = 20000;
    config.layout = flux::ParticleLayout::SoA;
    config.threadCount = 2;
    flux::SimulationEngine engine(config);
    const std::vector<flux::Particle> particles = engine.snapshot();

    flux::UniformGrid grid(config.boundsWidth, config.boundsHeight, 0.05);
    grid.build(particles);
    REQUIRE_EQ(grid.particleCount(), config.particleCount);
    REQUIRE(grid.nonEmptyCellCount() > 0);

    std::mt19937 rng(4242);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    std::vector<std::uint32_t> fromGrid;
    std::vector<std::uint32_t> fromReference;
    for (int q = 0; q < 60; ++q) {
        const double x = unit(rng);
        const double y = unit(rng);
        const double radius = unit(rng) * 0.3;
        grid.queryRadius(x, y, radius, fromGrid);
        flux::bruteForceRadiusQuery(particles, x, y, radius, fromReference);
        REQUIRE(fromGrid == fromReference);
    }
}

FLUX_TEST(brute_force_query_basics) {
    std::vector<flux::Particle> particles{
        makeParticle(0.0, 0.0),
        makeParticle(0.1, 0.0),
        makeParticle(0.5, 0.5),
    };
    std::vector<std::uint32_t> out;
    flux::bruteForceRadiusQuery(particles, 0.0, 0.0, 0.1, out);
    REQUIRE_EQ(out.size(), static_cast<std::size_t>(2));
    REQUIRE_EQ(out[0], static_cast<std::uint32_t>(0));
    REQUIRE_EQ(out[1], static_cast<std::uint32_t>(1));

    flux::bruteForceRadiusQuery(particles, 99.0, 99.0, 1.0, out);
    REQUIRE(out.empty());
    flux::bruteForceRadiusQuery({}, 0.0, 0.0, 1.0, out);
    REQUIRE(out.empty());
    REQUIRE_THROWS(flux::bruteForceRadiusQuery(particles, 0.0, 0.0, -1.0, out),
                   std::invalid_argument);
    REQUIRE_THROWS(
        flux::bruteForceRadiusQuery(particles, std::numeric_limits<double>::quiet_NaN(), 0.0, 1.0,
                                    out),
        std::invalid_argument);
}
