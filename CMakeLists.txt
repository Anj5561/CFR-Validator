cmake_minimum_required(VERSION 3.20)
project(CFR-Validator
    VERSION 2.0.0
    LANGUAGES CXX
    DESCRIPTION "Layer 2: Iterative Refinement & Constraint Validation"
)

# C++20 standard, required for structured bindings and ranges
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")

# Options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_EXAMPLES "Build example executables" ON)

# Dependencies
find_package(nlohmann_json 3.2.0 REQUIRED)

# Enable testing if requested
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
endif()

# Main library
add_library(cfr_validator INTERFACE)
target_include_directories(cfr_validator INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(cfr_validator INTERFACE nlohmann_json::nlohmann_json)
target_compile_features(cfr_validator INTERFACE cxx_std_20)

# Subdirectories
add_subdirectory(src)
if(BUILD_TESTS)
    add_subdirectory(tests)
endif()
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Installation
install(DIRECTORY include/ DESTINATION include)
