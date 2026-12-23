add_executable(flux_tests
    test_main.cpp
    simulation_tests.cpp
    simulation_engine_tests.cpp
    storage_tests.cpp
    spatial_grid_tests.cpp
    benchmark_tests.cpp
    renderer_tests.cpp
)
target_link_libraries(flux_tests PRIVATE flux_engine)
target_include_directories(flux_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
flux_enable_warnings(flux_tests)

add_test(NAME flux_tests COMMAND flux_tests)
