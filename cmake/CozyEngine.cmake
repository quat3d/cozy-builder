# Locates the quat-3d engine and sets:
#   COZY_HAVE_ENGINE        the quat3d:: targets exist (quat-3d P8)
#   COZY_HAVE_GAME_MODULES  the SDK defines quat_add_game_module() (quat-3d
#                           G17.1: Registrar, native game modules); v0.1.0 does not
#
# Order: QUAT3D_SOURCE_DIR (add_subdirectory, development only), then
# find_package(quat3d <MAJOR.MINOR of engine.lock> CONFIG). The SDK's version
# file accepts only the same minor (0.x minors break the API); a different
# patch than engine.lock pins is reported.

set(COZY_HAVE_ENGINE OFF)
set(COZY_HAVE_GAME_MODULES OFF)

file(STRINGS "${PROJECT_SOURCE_DIR}/engine.lock" _cozy_lock_version REGEX "^version[ \t]*=")
string(REGEX REPLACE "^version[ \t]*=[ \t]*\"([^\"]*)\".*$" "\\1" COZY_ENGINE_VERSION "${_cozy_lock_version}")
string(REGEX MATCH "^[0-9]+\\.[0-9]+" COZY_ENGINE_MINOR "${COZY_ENGINE_VERSION}")

if(QUAT3D_SOURCE_DIR)
    if(NOT EXISTS "${QUAT3D_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "QUAT3D_SOURCE_DIR=${QUAT3D_SOURCE_DIR} has no CMakeLists.txt")
    endif()
    set(QUAT_BUILD_SAMPLES OFF)
    add_subdirectory("${QUAT3D_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/quat3d" EXCLUDE_FROM_ALL)
    if(TARGET quat3d::engine)
        set(COZY_HAVE_ENGINE ON)
        message(STATUS "cozy: engine from source checkout ${QUAT3D_SOURCE_DIR}")
        get_directory_property(_cozy_src_version DIRECTORY "${QUAT3D_SOURCE_DIR}" DEFINITION PROJECT_VERSION)
        string(REGEX MATCH "^[0-9]+\\.[0-9]+" _cozy_src_minor "${_cozy_src_version}")
        if(COZY_ENGINE_MINOR AND NOT _cozy_src_minor STREQUAL COZY_ENGINE_MINOR)
            message(WARNING "cozy: checkout is quat-3d ${_cozy_src_version} but engine.lock pins "
                            "${COZY_ENGINE_VERSION}; 0.x minors are API-incompatible")
        endif()
    else()
        message(WARNING "cozy: ${QUAT3D_SOURCE_DIR} does not define quat3d::engine (needs quat-3d P8)")
    endif()
elseif(COZY_ENGINE_MINOR)
    find_package(quat3d ${COZY_ENGINE_MINOR} CONFIG)
    if(quat3d_FOUND)
        set(COZY_HAVE_ENGINE ON)
        message(STATUS "cozy: quat-3d SDK ${quat3d_VERSION} from ${quat3d_DIR}")
        if(NOT quat3d_VERSION VERSION_EQUAL COZY_ENGINE_VERSION)
            message(WARNING "cozy: SDK ${quat3d_VERSION} is not the ${COZY_ENGINE_VERSION} "
                            "engine.lock pins; CI builds against the pinned one")
        endif()
    endif()
else()
    message(NOTICE "cozy: engine.lock pins no quat-3d version")
endif()

# G17.1 is detected by what it adds to the SDK, not by version number.
if(COZY_HAVE_ENGINE AND COMMAND quat_add_game_module)
    set(COZY_HAVE_GAME_MODULES ON)
endif()

if(NOT COZY_HAVE_ENGINE)
    if(COZY_REQUIRE_ENGINE)
        message(FATAL_ERROR "cozy: quat-3d SDK not found (engine.lock version: '${COZY_ENGINE_VERSION}'). "
                            "Run scripts/sdk-fetch.sh and pass -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/cmake/quat3d/quat3d-toolchain.cmake, "
                            "or set QUAT3D_SOURCE_DIR to a checkout.")
    endif()
    message(NOTICE "cozy: quat-3d SDK not found; building only the engine-free targets (cozy_core, tests)")
elseif(NOT COZY_HAVE_GAME_MODULES)
    message(STATUS "cozy: the SDK has no game modules (quat-3d G17.1); the native module and "
                   "player are not built, the game runs on the SDK's quat-player")
endif()
