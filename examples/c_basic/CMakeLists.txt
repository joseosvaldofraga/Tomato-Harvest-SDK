cmake_minimum_required(VERSION 3.15)

add_executable(harvest_example main.c)

target_include_directories(harvest_example
    PRIVATE ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(harvest_example PRIVATE harvest_sdk)

# C99 is sufficient for the example
set_property(TARGET harvest_example PROPERTY C_STANDARD 99)
