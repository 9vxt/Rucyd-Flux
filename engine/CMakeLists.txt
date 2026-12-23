find_package(Threads REQUIRED)

add_library(flux_engine STATIC
    src/simulation.cpp
    src/simulation_engine.cpp
    src/worker_pool.cpp
    src/spatial_grid.cpp
    src/benchmark.cpp
    src/renderer.cpp
)
target_include_directories(flux_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(flux_engine PUBLIC cxx_std_23)
target_compile_definitions(flux_engine PRIVATE FLUX_BUILD_TYPE="$<CONFIG>")
target_link_libraries(flux_engine PUBLIC Threads::Threads)
flux_enable_warnings(flux_engine)

add_executable(flux-sim src/main.cpp)
target_link_libraries(flux-sim PRIVATE flux_engine)
flux_enable_warnings(flux-sim)
