cmake_minimum_required(VERSION 3.17)
project(AionEngine VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Set build type to Release by default for performance
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Include directories
include_directories(include)

# Find Dependencies
find_package(Threads REQUIRED)

# Source Files Globbing (Automatic discovery for now to speed up modularity)
file(GLOB_RECURSE SOURCES "src/aion/*.cpp")

# Core Library
add_library(aion_core ${SOURCES})
target_link_libraries(aion_core Threads::Threads)

# Main Executable
add_executable(aion_server src/main.cpp)
target_link_libraries(aion_server aion_core)

# Tests
enable_testing()
add_executable(aion_tests tests/test_aion_core.cpp)
target_link_libraries(aion_tests aion_core)
