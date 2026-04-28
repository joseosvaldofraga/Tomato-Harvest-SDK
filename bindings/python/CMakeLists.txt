# bindings/python/CMakeLists.txt

cmake_minimum_required(VERSION 3.15)
project(harvest_sdk_python)

# We assume pybind11 is downloaded via FetchContent or find_package by the parent project.
# We will use FetchContent here to be standalone/safe.
include(FetchContent)
FetchContent_Declare(
    pybind11
    URL https://github.com/pybind/pybind11/archive/refs/tags/v2.11.1.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(pybind11)

pybind11_add_module(harvest_sdk_python harvest_sdk_py.cpp)

# Link the static C++ SDK library built in the root
target_link_libraries(harvest_sdk_python PRIVATE harvest_sdk)
