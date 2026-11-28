# Locates the quat-3d engine and sets COZY_HAVE_ENGINE.
#
# Order: QUAT3D_SOURCE_DIR (add_subdirectory, development only), then
# find_package(quat3d <engine.lock version> CONFIG). The engine must export
# quat3d::engine either way (quat-3d P8). quat_add_game() comes from the
# SDK's Quat3dGame.cmake (quat-3d G17.1); COZY_HAVE_QUAT_ADD_GAME records it.

set(COZY_HAVE_ENGINE OFF)
set(COZY_HAVE_QUAT_ADD_GAME OFF)

file(STRINGS "${PROJECT_SOURCE_DIR}/engine.lock" _cozy_lock_version REGEX "^version[ \t]*=")
string(REGEX REPLACE "^version[ \t]*=[ \t]*\"([^\"]*)\".*$" "\\1" COZY_ENGINE_VERSION "${_cozy_lock_version}")

if(QUAT3D_SOURCE_DIR)
    if(NOT EXISTS "${QUAT3D_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "QUAT3D_SOURCE_DIR=${QUAT3D_SOURCE_DIR} has no CMakeLists.txt")
    endif()
    set(QUAT_BUILD_SAMPLES OFF)
    add_subdirectory("${QUAT3D_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/quat3d" EXCLUDE_FROM_ALL)
    if(TARGET quat3d::engine)
        set(COZY_HAVE_ENGINE ON)
        message(STATUS "cozy: engine from source checkout ${QUAT3D_SOURCE_DIR}")
        # P8: assumes the checkout's top-level project() carries the engine version.
        get_directory_property(_cozy_src_version DIRECTORY "${QUAT3D_SOURCE_DIR}" DEFINITION PROJECT_VERSION)
        if(COZY_ENGINE_VERSION AND _cozy_src_version)
            string(REGEX MATCH "^[0-9]+\\.[0-9]+" _cozy_lock_minor "${COZY_ENGINE_VERSION}")
            string(REGEX MATCH "^[0-9]+\\.[0-9]+" _cozy_src_minor "${_cozy_src_version}")
            if(NOT _cozy_lock_minor STREQUAL _cozy_src_minor)
                message(WARNING "cozy: checkout is quat-3d ${_cozy_src_version} but engine.lock pins "
                                "${COZY_ENGINE_VERSION}; 0.x minors are API-incompatible")
            endif()
        elseif(COZY_ENGINE_VERSION)
            message(WARNING "cozy: cannot read the checkout's version to compare with engine.lock "
                            "${COZY_ENGINE_VERSION}")
        endif()
    else()
        message(WARNING "cozy: ${QUAT3D_SOURCE_DIR} does not define quat3d::engine (needs quat-3d P8)")
    endif()
elseif(COZY_ENGINE_VERSION)
    find_package(quat3d ${COZY_ENGINE_VERSION} CONFIG)
    if(quat3d_FOUND)
        set(COZY_HAVE_ENGINE ON)
        message(STATUS "cozy: quat-3d SDK ${quat3d_VERSION} from ${quat3d_DIR}")
    endif()
else()
    find_package(quat3d CONFIG QUIET)
    if(quat3d_FOUND)
        set(COZY_HAVE_ENGINE ON)
        message(WARNING "cozy: engine.lock pins no version; using quat-3d SDK ${quat3d_VERSION} from ${quat3d_DIR}")
    endif()
endif()

if(COZY_HAVE_ENGINE AND COMMAND quat_add_game)
    set(COZY_HAVE_QUAT_ADD_GAME ON)
endif()

if(NOT COZY_HAVE_ENGINE)
    if(COZY_REQUIRE_ENGINE)
        message(FATAL_ERROR "cozy: quat-3d SDK not found (engine.lock version: '${COZY_ENGINE_VERSION}'). "
                            "Set CMAKE_PREFIX_PATH to an SDK or QUAT3D_SOURCE_DIR to a checkout.")
    endif()
    message(NOTICE "cozy: quat-3d SDK not found; building only the engine-free targets (cozy_core, tests)")
endif()
