project(gf-segmentation)

find_package(DGtal REQUIRED)
find_package(OpenCV REQUIRED)

add_executable(gf-segmentation
        src/input/InputReader.cpp
        src/utils.cpp
        main.cpp)

add_dependencies(gf-segmentation graph-flow-utils graph-flow-core graph-flow-io graph-flow-contour-correction)

target_include_directories(gf-segmentation PRIVATE
        include
        ${CMAKE_SOURCE_DIR}/modules/core/include
        ${CMAKE_SOURCE_DIR}/modules/utils/include
        ${CMAKE_SOURCE_DIR}/modules/io/seed/include
        ${CMAKE_SOURCE_DIR}/modules/contour-correction/include
        ${DGTAL_INCLUDE_DIRS}
        ${BOOST_INCLUDE_DIRS})

target_link_libraries(gf-segmentation
        -lgraph-flow-utils
        -lgraph-flow-core
        -lgraph-flow-utils
        -lgraph-flow-io
        -lgraph-flow-contour-correction
        -lboost_system
        -lboost_filesystem
        -lpthread
        ${DGTAL_LIBRARIES}
        ${OpenCV_LIBS})

install(TARGETS gf-segmentation
        DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)