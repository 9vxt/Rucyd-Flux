#include "test_framework.hpp"

#include "flux/simulation.hpp"
#include "flux/simulation_engine.hpp"
#include "flux/worker_pool.hpp"

#include <atomic>
#include <cmath>
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <vector>

namespace {

constexpr double kEpsilon = 1e-12;

bool sameParticles(const std::vector<flux::Particle>& a,
                   const std::vector<flux::Particle>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].position.x != b[i].position.x || a[i].position.y != b[i].position.y ||
            a[i].velocity.x != b[i].velocity.x || a[i].velocity.y != b[i].velocity.y) {
            return false;
        }
    }
    return true;
}

std::vector<flux::Particle> engineParticles(const flux::SimulationEngine& engine) {
    return engine.snapshot();
}

flux::SimulationConfig baseConfig() {
    flux::SimulationConfig config{};
    config.particleCount = 300;
    config.seed = 12345;
    config.deltaTime = 0.02;
    config.boundsWidth = 2.0;
    config.boundsHeight = 1.25;
    config.minSpeed = 0.1;
    config.maxSpeed = 5.0;
    config.particleRadius = 0.01;
    return config;
}

}  // namespace

FLUX_TEST(engine_initial_state_matches_reference_for_aos_and_soa) {
    const flux::SimulationConfig config = baseConfig();
    const flux::Simulation reference(config);

    flux::SimulationConfig aosConfig = config;
    aosConfig.layout = flux::ParticleLayout::AoS;
    flux::SimulationEngine aos(aosConfig);

    flux::SimulationConfig soaConfig = config;
    soaConfig.layout = flux::ParticleLayout::SoA;
    flux::SimulationEngine soa(soaConfig);

    const std::vector<flux::Particle> ref(reference.particles().begin(),
                                          reference.particles().end());
    REQUIRE(sameParticles(aos.snapshot(), ref));
    REQUIRE(sameParticles(soa.snapshot(), ref));
    REQUIRE_EQ(aos.memoryUsageBytes(),
               static_cast<std::size_t>(config.particleCount * sizeof(flux::Particle)));
    REQUIRE_EQ(soa.memoryUsageBytes(), aos.memoryUsageBytes());
}

FLUX_TEST(engine_single_thread_matches_reference_after_steps) {
    const flux::SimulationConfig config = baseConfig();
    flux::Simulation reference(config);
    flux::SimulationEngine aos(config);
    flux::SimulationConfig soaConfig = config;
    soaConfig.layout = flux::ParticleLayout::SoA;
    flux::SimulationEngine soa(soaConfig);

    for (int i = 0; i < 150; ++i) {
        reference.step();
        aos.step();
        soa.step();
    }

    const std::vector<flux::Particle> ref(reference.particles().begin(),
                                          reference.particles().end());
    REQUIRE(sameParticles(aos.snapshot(), ref));
    REQUIRE(sameParticles(soa.snapshot(), ref));
    REQUIRE_EQ(aos.stepCount(), static_cast<std::uint64_t>(150));
    REQUIRE_EQ(soa.stepCount(), static_cast<std::uint64_t>(150));
    REQUIRE_NEAR(aos.meanSpeed(), reference.meanSpeed(), 0.0);
    REQUIRE_NEAR(soa.kineticEnergy(), reference.kineticEnergy(), 0.0);
}

FLUX_TEST(multithread_matches_single_thread_bit_exact) {
    flux::SimulationConfig config = baseConfig();
    config.particleCount = 4096;
    config.maxSpeed = 15.0;

    flux::SimulationEngine aos1(config);
    flux::SimulationConfig aos4Config = config;
    aos4Config.threadCount = 4;
    flux::SimulationEngine aos4(aos4Config);
    flux::SimulationConfig soa1Config = config;
    soa1Config.layout = flux::ParticleLayout::SoA;
    flux::SimulationEngine soa1(soa1Config);
    flux::SimulationConfig soa4Config = soa1Config;
    soa4Config.threadCount = 4;
    flux::SimulationEngine soa4(soa4Config);

    const double initialEnergy = aos1.kineticEnergy();
    for (int i = 0; i < 120; ++i) {
        aos1.step();
        aos4.step();
        soa1.step();
        soa4.step();
    }

    REQUIRE(sameParticles(aos1.snapshot(), aos4.snapshot()));
    REQUIRE(sameParticles(aos1.snapshot(), soa1.snapshot()));
    REQUIRE(sameParticles(aos1.snapshot(), soa4.snapshot()));
    REQUIRE_NEAR(aos1.stateChecksum(), aos4.stateChecksum(), 0.0);
    REQUIRE_NEAR(soa1.stateChecksum(), soa4.stateChecksum(), 0.0);
    REQUIRE_NEAR(aos4.kineticEnergy(), initialEnergy, 1e-9);
    REQUIRE_NEAR(soa4.kineticEnergy(), initialEnergy, 1e-9);
}

FLUX_TEST(engine_boundary_conditions_hold_for_all_layouts_and_threads) {
    flux::SimulationConfig config = baseConfig();
    config.particleCount = 2000;
    config.maxSpeed = 25.0;
    config.deltaTime = 0.05;

    for (const auto layout : {flux::ParticleLayout::AoS, flux::ParticleLayout::SoA}) {
        for (const std::size_t threads : {std::size_t{1}, std::size_t{3}}) {
            config.layout = layout;
            config.threadCount = threads;
            flux::SimulationEngine engine(config);
            for (int step = 0; step < 200; ++step) {
                engine.step();
                for (std::size_t i = 0; i < config.particleCount; ++i) {
                    const flux::Particle p = engine.particle(i);
                    REQUIRE(p.position.x >= config.particleRadius - kEpsilon);
                    REQUIRE(p.position.x <= config.boundsWidth - config.particleRadius + kEpsilon);
                    REQUIRE(p.position.y >= config.particleRadius - kEpsilon);
                    REQUIRE(p.position.y <= config.boundsHeight - config.particleRadius + kEpsilon);
                }
            }
        }
    }
}

FLUX_TEST(engine_reset_is_reproducible_for_all_backends) {
    flux::SimulationConfig config = baseConfig();
    config.particleCount = 700;
    config.layout = flux::ParticleLayout::SoA;
    config.threadCount = 3;
    flux::SimulationEngine engine(config);

    for (int i = 0; i < 40; ++i) {
        engine.step();
    }
    const std::vector<flux::Particle> expected = engineParticles(engine);
    const std::uint64_t expectedStepCount = engine.stepCount();
    REQUIRE_EQ(expectedStepCount, static_cast<std::uint64_t>(40));

    engine.reset();
    REQUIRE_EQ(engine.stepCount(), static_cast<std::uint64_t>(0));
    for (int i = 0; i < 40; ++i) {
        engine.step();
    }
    REQUIRE(sameParticles(engine.snapshot(), expected));
}

FLUX_TEST(engine_particle_access_and_snapshot) {
    const flux::SimulationConfig config = baseConfig();
    flux::SimulationEngine engine(config);
    const std::vector<flux::Particle> snapshot = engine.snapshot();
    REQUIRE_EQ(snapshot.size(), config.particleCount);
    for (std::size_t i = 0; i < snapshot.size(); ++i) {
        const flux::Particle p = engine.particle(i);
        REQUIRE_EQ(p.position.x, snapshot[i].position.x);
        REQUIRE_EQ(p.position.y, snapshot[i].position.y);
        REQUIRE_EQ(p.velocity.x, snapshot[i].velocity.x);
        REQUIRE_EQ(p.velocity.y, snapshot[i].velocity.y);
    }
    REQUIRE_THROWS(engine.particle(config.particleCount), std::out_of_range);
    REQUIRE_THROWS(engine.particle(999999), std::out_of_range);
}

FLUX_TEST(engine_and_reference_validate_layout_and_threads) {
    flux::SimulationConfig config = baseConfig();
    config.threadCount = 0;
    REQUIRE_THROWS(flux::SimulationEngine(config), std::invalid_argument);

    config = baseConfig();
    config.threadCount = 1025;
    REQUIRE_THROWS(flux::SimulationEngine(config), std::invalid_argument);

    config = baseConfig();
    config.layout = flux::ParticleLayout::SoA;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = baseConfig();
    config.threadCount = 2;
    REQUIRE_THROWS(flux::Simulation(config), std::invalid_argument);

    config = baseConfig();
    config.layout = flux::ParticleLayout::SoA;
    config.threadCount = 2;
    flux::SimulationEngine engine(config);
    REQUIRE(engine.layout() == flux::ParticleLayout::SoA);
    REQUIRE_EQ(engine.threadCount(), static_cast<std::size_t>(2));
}

FLUX_TEST(worker_pool_visits_every_index_once_and_reuses_threads) {
    flux::WorkerPool pool(4);
    REQUIRE_EQ(pool.threadCount(), static_cast<std::size_t>(4));

    for (int run = 0; run < 3; ++run) {
        std::vector<int> visits(1000, 0);
        std::mutex mutex;
        std::vector<std::size_t> workerIndices;
        pool.parallelFor(1000, [&](std::size_t begin, std::size_t end, std::size_t worker) {
            std::lock_guard<std::mutex> lock(mutex);
            workerIndices.push_back(worker);
            for (std::size_t i = begin; i < end; ++i) {
                ++visits[i];
            }
        });
        for (const int count : visits) {
            REQUIRE_EQ(count, 1);
        }
        bool sawMain = false;
        for (const std::size_t worker : workerIndices) {
            REQUIRE(worker < 4);
            if (worker == 0) {
                sawMain = true;
            }
        }
        REQUIRE(sawMain);
    }
}

FLUX_TEST(worker_pool_handles_small_and_empty_work) {
    flux::WorkerPool pool(3);
    int calls = 0;
    pool.parallelFor(0, [&](std::size_t, std::size_t, std::size_t) { ++calls; });
    REQUIRE_EQ(calls, 0);

    std::vector<int> seen(2, 0);
    pool.parallelFor(2, [&](std::size_t begin, std::size_t end, std::size_t worker) {
        REQUIRE_EQ(worker, static_cast<std::size_t>(0));
        for (std::size_t i = begin; i < end; ++i) {
            ++seen[i];
        }
    });
    REQUIRE_EQ(seen[0], 1);
    REQUIRE_EQ(seen[1], 1);

    flux::WorkerPool single(1);
    int serialCalls = 0;
    single.parallelFor(10, [&](std::size_t begin, std::size_t end, std::size_t worker) {
        REQUIRE_EQ(worker, static_cast<std::size_t>(0));
        REQUIRE_EQ(begin, static_cast<std::size_t>(0));
        REQUIRE_EQ(end, static_cast<std::size_t>(10));
        ++serialCalls;
    });
    REQUIRE_EQ(serialCalls, 1);

    REQUIRE_THROWS(flux::WorkerPool(0), std::invalid_argument);
}

FLUX_TEST(worker_pool_propagates_exceptions) {
    flux::WorkerPool pool(4);
    int attempts = 0;
    bool caught = false;
    try {
        pool.parallelFor(200, [&](std::size_t begin, std::size_t end, std::size_t) {
            for (std::size_t i = begin; i < end; ++i) {
                if (i == 150) {
                    ++attempts;
                    throw std::runtime_error("task failure");
                }
            }
        });
    } catch (const std::runtime_error&) {
        caught = true;
    }
    REQUIRE(caught);
    REQUIRE(attempts >= 1);

    // The pool must stay usable after an exception.
    std::vector<int> seen(100, 0);
    pool.parallelFor(100, [&](std::size_t begin, std::size_t end, std::size_t) {
        for (std::size_t i = begin; i < end; ++i) {
            ++seen[i];
        }
    });
    for (const int count : seen) {
        REQUIRE_EQ(count, 1);
    }
}

FLUX_TEST(engine_large_workload_stays_deterministic) {
    flux::SimulationConfig config = baseConfig();
    config.particleCount = 50000;
    config.layout = flux::ParticleLayout::SoA;
    config.threadCount = 2;
    flux::SimulationEngine engine(config);
    flux::SimulationConfig singleConfig = config;
    singleConfig.threadCount = 1;
    flux::SimulationEngine single(singleConfig);

    for (int i = 0; i < 10; ++i) {
        engine.step();
        single.step();
    }
    REQUIRE(sameParticles(engine.snapshot(), single.snapshot()));
    REQUIRE_EQ(engine.memoryUsageBytes(),
               static_cast<std::size_t>(config.particleCount * 4 * sizeof(double)));
}
