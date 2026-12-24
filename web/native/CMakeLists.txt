# Python binding of graph-flow. It compiles the modules of the repository from
# source, in its own build directory, without modifying them.
cmake_minimum_required(VERSION 3.15)
project(graph-flow-python CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Link graph-flow statically: the result is a single extension module.
set(CREATE_SHARED_LIBRARIES OFF CACHE BOOL "" FORCE)
set(BUILD_APPS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)

# Imported targets are only visible in the directory that finds them, hence
# they are also needed here.
find_package(DGtal REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)
find_package(Python REQUIRED COMPONENTS Interpreter Development)
find_package(pybind11 CONFIG REQUIRED)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. graph-flow EXCLUDE_FROM_ALL)

# The binding exchanges images with Python as arrays. Do not depend on the OpenCV
# modules that read, write or display them, nor on the many libraries they load.
get_target_property(EXTERNAL_LIBRARIES graph-flow-external INTERFACE_LINK_LIBRARIES)
list(FILTER EXTERNAL_LIBRARIES EXCLUDE REGEX "opencv_")
set_property(TARGET graph-flow-external PROPERTY
        INTERFACE_LINK_LIBRARIES ${EXTERNAL_LIBRARIES} opencv_imgproc opencv_core)

pybind11_add_module(_native bindings.cpp no-image-files.cpp)
target_link_libraries(_native PRIVATE
        graph-flow-shape-evolution
        graph-flow-contour-correction
        -Wl,--no-undefined
        Python::Python)
set_target_properties(_native PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../graph_flow_web)
