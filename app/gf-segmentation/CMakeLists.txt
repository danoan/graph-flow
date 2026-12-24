project(gf-segmentation)

add_executable(gf-segmentation
        src/input/InputReader.cpp
        src/utils.cpp
        main.cpp)

target_include_directories(gf-segmentation PRIVATE
        include)

target_link_libraries(gf-segmentation PRIVATE
        graph-flow-contour-correction)

install(TARGETS gf-segmentation
        DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)
