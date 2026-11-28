cmake_minimum_required(VERSION 3.28)
project(cozy_builder VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(COZY_BUILD_TESTS "Build cozy_builder_tests" ON)
option(COZY_REQUIRE_ENGINE "Fail configuration when the quat-3d SDK is not found" OFF)
option(COZY_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
set(QUAT3D_SOURCE_DIR "$ENV{QUAT3D_SOURCE_DIR}" CACHE PATH
    "quat-3d checkout to add_subdirectory() instead of find_package (development only)")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CozyBuildPolicy)
include(CozyEngine)

add_subdirectory(src)

if(COZY_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
