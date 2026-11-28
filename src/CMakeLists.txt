add_library(cozy_core STATIC
    cozy/camera_feel.cpp)
target_include_directories(cozy_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cozy_core PRIVATE cozy_build_policy)

if(NOT COZY_HAVE_ENGINE)
    return()
endif()

# Game code against the released SDK API (src/cozy/engine_api.hpp).
add_library(cozy_sdk STATIC
    cozy/data_check.cpp)
target_link_libraries(cozy_sdk PUBLIC cozy_core quat3d::engine PRIVATE cozy_build_policy)

if(COZY_HAVE_GAME_MODULES)
    # quat-3d G17.1: quat_add_game_module() and its arguments are the design's
    # (§3.6) and unchecked until an SDK ships them; quat_add_game()'s are v0.1.0's.
    quat_add_game_module(cozy_builder_module
        SOURCES cozy/register.cpp
        REGISTER cozy::register_module)
    target_link_libraries(cozy_builder_module PRIVATE cozy_sdk cozy_build_policy)
    quat_add_game(cozy-builder
        SOURCES main.cpp
        ASSETS ${PROJECT_SOURCE_DIR}/assets
        LIBRARIES cozy_builder_module cozy_build_policy)
endif()
