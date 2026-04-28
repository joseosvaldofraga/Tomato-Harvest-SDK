cmake_minimum_required(VERSION 3.15)

# ─── Unit tests ───────────────────────────────────────────────────────────────

add_executable(harvest_unit_tests
    unit/test_structures.cpp
    unit/test_version.cpp
    unit/test_vision_pipeline.cpp
    unit/test_estimation.cpp
)

target_link_libraries(harvest_unit_tests
    PRIVATE
        harvest_sdk
        GTest::GTest
        GTest::Main
)

if(OpenCV_FOUND)
    target_link_libraries(harvest_unit_tests PRIVATE ${OpenCV_LIBS})
endif()

target_include_directories(harvest_unit_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/src
)

include(GoogleTest)
gtest_discover_tests(harvest_unit_tests)

# ─── Integration tests (Phase 2+) ────────────────────────────────────────────
# add_executable(harvest_integration_tests integration/...)
# Will be enabled in Phase 2 when vision pipeline is complete.

# ─── Benchmarks ───────────────────────────────────────────────────────────────

include(FetchContent)
FetchContent_Declare(
    googlebenchmark
    URL https://github.com/google/benchmark/archive/v1.8.3.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Disable benchmark tests" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "Disable benchmark install" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

add_executable(harvest_benchmark
    benchmark/harvest_benchmark.cpp
)

target_include_directories(harvest_benchmark
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(harvest_benchmark
    PRIVATE
        harvest_sdk
        benchmark::benchmark
)

if(OpenCV_FOUND)
    target_link_libraries(harvest_benchmark PRIVATE ${OpenCV_LIBS})
endif()
