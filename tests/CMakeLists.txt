set(COZY_GTEST_SOURCE_DIR "" CACHE PATH
    "GoogleTest source tree to build with this project's toolchain (needed with libc++)")

if(COZY_GTEST_SOURCE_DIR)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    add_subdirectory("${COZY_GTEST_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/googletest" EXCLUDE_FROM_ALL SYSTEM)
    if(NOT TARGET GTest::gtest_main)
        add_library(GTest::gtest_main ALIAS gtest_main)
    endif()
else()
    find_package(GTest REQUIRED)
endif()
include(GoogleTest)

add_executable(cozy_builder_tests
    core/camera_feel_test.cpp)
target_link_libraries(cozy_builder_tests PRIVATE cozy_core cozy_build_policy GTest::gtest_main)
gtest_discover_tests(cozy_builder_tests)
