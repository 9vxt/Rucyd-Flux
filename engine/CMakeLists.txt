add_library(flux_engine STATIC
    src/simulation.cpp
    src/benchmark.cpp
    src/renderer.cpp
)
target_include_directories(flux_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(flux_engine PUBLIC cxx_std_23)
flux_enable_warnings(flux_engine)

add_executable(flux-sim src/main.cpp)
target_link_libraries(flux-sim PRIVATE flux_engine)
flux_enable_warnings(flux-sim)
