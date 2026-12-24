cmake_minimum_required(VERSION 3.10)
project(graph-flow)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE release CACHE STRING "Build type (release, debug)." FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_Swift_NUM_THREADS 2)

add_definitions(-DMY_MAIN_DIR="${CMAKE_SOURCE_DIR}")

message("Build directory: ${CMAKE_BINARY_DIR}")

set(LEMON_INCLUDE_DIRS ${CMAKE_PREFIX_PATH}/include CACHE PATH "Lemon include location path.")
set(LEMON_LIBS_DIR ${CMAKE_PREFIX_PATH}/lib CACHE PATH "Lemon libraries location path.")

set(BOOST_INCLUDE_DIRS /usr/local/include/boost CACHE PATH "Boost include location path." )
set(BOOST_LIBS_DIR /usr/local/lib CACHE PATH "Boost libraries location path.")

set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/install" CACHE PATH "graph-flow binaries and libraries install location." )
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib:${BOOST_LIBS_DIR}:${LEMON_LIBS_DIR}")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

set(CREATE_SHARED_LIBRARIES ON CACHE BOOL "Create shared libraries. If off, create static libraries.")
set(BUILD_SHARED_LIBS ${CREATE_SHARED_LIBRARIES})

set(BUILD_TESTS OFF CACHE BOOL "Build tests.")
set(BUILD_APPS ON CACHE BOOL "Build applications.")

# External dependencies, available to every target linked to graph-flow-external
find_package(DGtal REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)

find_library(LEMON_LIBRARY emon HINTS ${LEMON_LIBS_DIR})
find_library(BOOST_SYSTEM_LIBRARY boost_system HINTS ${BOOST_LIBS_DIR})
find_library(BOOST_FILESYSTEM_LIBRARY boost_filesystem HINTS ${BOOST_LIBS_DIR})
foreach(library LEMON_LIBRARY BOOST_SYSTEM_LIBRARY BOOST_FILESYSTEM_LIBRARY)
    if(NOT ${library})
        message(FATAL_ERROR "${library} not found. Set LEMON_LIBS_DIR and BOOST_LIBS_DIR.")
    endif()
endforeach()

add_library(graph-flow-external INTERFACE)
target_include_directories(graph-flow-external INTERFACE
        ${DGTAL_INCLUDE_DIRS}
        ${LEMON_INCLUDE_DIRS}
        ${BOOST_INCLUDE_DIRS})
target_link_libraries(graph-flow-external INTERFACE
        ${LEMON_LIBRARY}
        ${BOOST_FILESYSTEM_LIBRARY}
        ${BOOST_SYSTEM_LIBRARY}
        ${DGTAL_LIBRARIES}
        ${OpenCV_LIBS}
        Threads::Threads)

add_subdirectory(modules/utils)
add_subdirectory(modules/core)
add_subdirectory(modules/io/seed)
add_subdirectory(modules/shape-evolution)
add_subdirectory(modules/contour-correction)

if(${BUILD_APPS})
    add_subdirectory(app/gf-shape-evolution)
    add_subdirectory(app/gf-segmentation)
    add_subdirectory(app/seed-selector)
    add_subdirectory(app/grabcut)
    add_subdirectory(app/summary-flow)
endif()

if(${BUILD_TESTS})
    add_subdirectory(lab/test/coverage)
endif()
