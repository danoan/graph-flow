project(graph-flow-contour-correction)

add_library(graph-flow-contour-correction
        src/model/graph/GraphModel.cpp
        src/model/image/DataDistribution.cpp
        src/model/image/GMM.cpp)

target_include_directories(graph-flow-contour-correction PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(graph-flow-contour-correction PUBLIC
        graph-flow-core
        graph-flow-io)

install(DIRECTORY include
        DESTINATION ${CMAKE_INSTALL_PREFIX})

install(TARGETS graph-flow-contour-correction
        LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/lib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
