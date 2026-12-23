#include "test_framework.hpp"

#include "flux/storage.hpp"

#include <cstddef>

FLUX_TEST(aos_storage_roundtrip_and_memory) {
    flux::AoSStorage storage;
    REQUIRE_EQ(storage.size(), static_cast<std::size_t>(0));
    REQUIRE_EQ(storage.memoryUsageBytes(), static_cast<std::size_t>(0));

    storage.resize(3);
    REQUIRE_EQ(storage.size(), static_cast<std::size_t>(3));
    REQUIRE_EQ(storage.memoryUsageBytes(),
               static_cast<std::size_t>(3 * sizeof(flux::Particle)));

    for (std::size_t i = 0; i < 3; ++i) {
        flux::Particle p{};
        p.position = {static_cast<double>(i) + 0.25, static_cast<double>(i) + 0.5};
        p.velocity = {-static_cast<double>(i), static_cast<double>(i) * 2.0};
        storage.set(i, p);
    }
    for (std::size_t i = 0; i < 3; ++i) {
        const flux::Particle p = storage.get(i);
        REQUIRE_EQ(p.position.x, static_cast<double>(i) + 0.25);
        REQUIRE_EQ(p.position.y, static_cast<double>(i) + 0.5);
        REQUIRE_EQ(p.velocity.x, -static_cast<double>(i));
        REQUIRE_EQ(p.velocity.y, static_cast<double>(i) * 2.0);
    }

    storage.posX(1) = 9.0;
    storage.velY(2) = -4.0;
    REQUIRE_EQ(storage.get(1).position.x, 9.0);
    REQUIRE_EQ(storage.get(2).velocity.y, -4.0);

    storage.resize(1);
    REQUIRE_EQ(storage.size(), static_cast<std::size_t>(1));
    REQUIRE_EQ(storage.memoryUsageBytes(),
               static_cast<std::size_t>(sizeof(flux::Particle)));
}

FLUX_TEST(soa_storage_roundtrip_and_memory) {
    flux::SoAStorage storage;
    REQUIRE_EQ(storage.size(), static_cast<std::size_t>(0));
    REQUIRE_EQ(storage.memoryUsageBytes(), static_cast<std::size_t>(0));

    storage.resize(4);
    REQUIRE_EQ(storage.size(), static_cast<std::size_t>(4));
    REQUIRE_EQ(storage.memoryUsageBytes(),
               static_cast<std::size_t>(4 * 4 * sizeof(double)));

    for (std::size_t i = 0; i < 4; ++i) {
        flux::Particle p{};
        p.position = {static_cast<double>(i) + 0.125, static_cast<double>(i) + 0.75};
        p.velocity = {static_cast<double>(i) * 3.0, -static_cast<double>(i)};
        storage.set(i, p);
    }
    storage.posY(0) = 42.0;
    storage.velX(3) = -7.5;
    for (std::size_t i = 0; i < 4; ++i) {
        const flux::Particle p = storage.get(i);
        REQUIRE_EQ(p.position.x, static_cast<double>(i) + 0.125);
        REQUIRE_EQ(p.velocity.y, -static_cast<double>(i));
        if (i == 0) {
            REQUIRE_EQ(p.position.y, 42.0);
        } else {
            REQUIRE_EQ(p.position.y, static_cast<double>(i) + 0.75);
        }
        if (i == 3) {
            REQUIRE_EQ(p.velocity.x, -7.5);
        } else {
            REQUIRE_EQ(p.velocity.x, static_cast<double>(i) * 3.0);
        }
    }

    storage.resize(0);
    REQUIRE_EQ(storage.size(), static_cast<std::size_t>(0));
    REQUIRE_EQ(storage.memoryUsageBytes(), static_cast<std::size_t>(0));
}

FLUX_TEST(storage_layout_traits_match_types) {
    REQUIRE(flux::AoSStorage::layout == flux::ParticleLayout::AoS);
    REQUIRE(flux::SoAStorage::layout == flux::ParticleLayout::SoA);
    REQUIRE(flux::AoSStorage::layout != flux::SoAStorage::layout);
}
