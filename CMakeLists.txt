cmake_minimum_required(VERSION 3.15)
cmake_policy(SET CMP0135 NEW)

project(TomatoHarvestSDK
    VERSION 0.1.0
    DESCRIPTION "Standalone C++ engine for tomato harvest volume estimation"
    LANGUAGES CXX C
)

# ─── C++ Standard ────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Build options ───────────────────────────────────────────────────────────
option(BUILD_TESTS            "Build unit and integration tests"  ON)
option(BUILD_BENCHMARKS       "Build benchmarks"                  OFF)
option(BUILD_PYTHON_BINDINGS  "Build Python bindings (pybind11)"  OFF)
option(BUILD_EXAMPLES         "Build example programs"            ON)

# ─── Compiler warnings ───────────────────────────────────────────────────────
add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wno-unused-parameter   # Permitido em stubs de Fase 1
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0)
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O3 -DNDEBUG)
endif()

# ─── Dependencies ────────────────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

# ─── OpenCV (opcional na Fase 1 — obrigatório a partir da Fase 2) ─────────────
find_package(OpenCV QUIET)
if(OpenCV_FOUND)
    message(STATUS "OpenCV ${OpenCV_VERSION} found — vision modules will be enabled")
    add_compile_definitions(HARVEST_OPENCV_AVAILABLE=1)
else()
    message(STATUS "OpenCV NOT found — vision modules disabled (Fase 1 OK)")
    add_compile_definitions(HARVEST_OPENCV_AVAILABLE=0)
endif()

# ─── Core SDK library ─────────────────────────────────────────────────────────
add_library(harvest_sdk STATIC
    src/harvest_sdk.cpp
    src/calibration_loader.cpp
    src/weight_estimator.cpp
    src/harvest_projector.cpp
)

target_include_directories(harvest_sdk
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(harvest_sdk PRIVATE nlohmann_json::nlohmann_json)

if(OpenCV_FOUND)
    target_sources(harvest_sdk PRIVATE
        src/image_preprocessor.cpp
        src/fruit_segmentor.cpp
        src/fruit_detector.cpp
    )
    target_link_libraries(harvest_sdk PRIVATE ${OpenCV_LIBS})
endif()

option(BUILD_PYTHON_BINDINGS "Build Python pybind11 module" OFF)
if(BUILD_PYTHON_BINDINGS)
    add_subdirectory(bindings/python)
endif()

set_target_properties(harvest_sdk PROPERTIES
    OUTPUT_NAME "harvest_sdk"
    POSITION_INDEPENDENT_CODE ON
)

# ─── Tests ────────────────────────────────────────────────────────────────────
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()

# ─── Benchmarks ──────────────────────────────────────────────────────────────
if(BUILD_BENCHMARKS)
    find_package(benchmark REQUIRED)
    # benchmark targets added in Fase 2+
    message(STATUS "Benchmarks enabled — targets will be registered in Phase 2+")
endif()

# Python bindings are handled above

# ─── Examples ────────────────────────────────────────────────────────────────
if(BUILD_EXAMPLES)
    add_subdirectory(examples/c_basic)
endif()

# ─── Install rules ────────────────────────────────────────────────────────────
install(FILES include/harvest_sdk.h DESTINATION include)
install(TARGETS harvest_sdk
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

# ─── Summary ──────────────────────────────────────────────────────────────────
message(STATUS "")
message(STATUS "=== Tomato Harvest SDK ${PROJECT_VERSION} ===")
message(STATUS "  Build type      : ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard    : C++${CMAKE_CXX_STANDARD}")
message(STATUS "  Tests           : ${BUILD_TESTS}")
message(STATUS "  Benchmarks      : ${BUILD_BENCHMARKS}")
message(STATUS "  Python bindings : ${BUILD_PYTHON_BINDINGS}")
message(STATUS "  Examples        : ${BUILD_EXAMPLES}")
message(STATUS "  OpenCV          : ${OpenCV_FOUND}")
message(STATUS "")
