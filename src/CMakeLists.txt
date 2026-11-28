add_library(cozy_core STATIC
    cozy/camera_feel.cpp)
target_include_directories(cozy_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cozy_core PRIVATE cozy_build_policy)

if(NOT COZY_HAVE_ENGINE)
    return()
endif()

set(COZY_MODULE_SOURCES cozy/register.cpp)

if(COZY_HAVE_QUAT_ADD_GAME)
    # quat-3d G17.1 (Quat3dGame.cmake in the SDK).
    quat_add_game_module(cozy_builder_module
        SOURCES ${COZY_MODULE_SOURCES}
        REGISTER cozy::register_module)
    target_link_libraries(cozy_builder_module PRIVATE cozy_core cozy_build_policy)
    quat_add_game(cozy-builder
        PROJECT_DIR ${PROJECT_SOURCE_DIR}
        MODULES cozy_builder_module)
else()
    # SDK without G17.1: link the module and a hand-written entry point.
    add_library(cozy_builder_module STATIC ${COZY_MODULE_SOURCES})
    target_link_libraries(cozy_builder_module PUBLIC cozy_core quat3d::engine PRIVATE cozy_build_policy)
    add_executable(cozy-builder main.cpp)
    target_link_libraries(cozy-builder PRIVATE cozy_builder_module cozy_build_policy)
endif()
