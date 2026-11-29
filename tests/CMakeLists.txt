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
    # With the SDK's toolchain file this is the GoogleTest in <sdk>/deps.
    find_package(GTest REQUIRED)
endif()
include(GoogleTest)

add_executable(cozy_builder_tests
    core/camera_feel_test.cpp)
target_link_libraries(cozy_builder_tests PRIVATE cozy_core cozy_build_policy GTest::gtest_main)

if(COZY_HAVE_ENGINE)
    target_sources(cozy_builder_tests PRIVATE
        sdk/meadow_project_test.cpp
        sdk/rig_feel_test.cpp)
    target_link_libraries(cozy_builder_tests PRIVATE cozy_sdk)
    if(COZY_HAVE_GAME_MODULES)
        target_sources(cozy_builder_tests PRIVATE sdk/module_test.cpp)
        target_link_libraries(cozy_builder_tests PRIVATE cozy_builder_module)
    endif()
    target_compile_definitions(cozy_builder_tests PRIVATE
        COZY_PROJECT_DIR="${PROJECT_SOURCE_DIR}")
    quat_copy_runtime_dlls(cozy_builder_tests)
endif()

gtest_discover_tests(cozy_builder_tests DISCOVERY_MODE PRE_TEST)
