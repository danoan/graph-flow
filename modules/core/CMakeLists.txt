project(graph-flow-core)

add_library(graph-flow-core
        src/FlowGraph.cpp
        src/OptimizationBand.cpp
        src/neighborhood/MorphologyNeighborhood.cpp
        src/neighborhood/RandomNeighborhood.cpp)

target_include_directories(graph-flow-core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(graph-flow-core PUBLIC
        graph-flow-utils)

install(DIRECTORY include
        DESTINATION ${CMAKE_INSTALL_PREFIX})

install(TARGETS graph-flow-core
        LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/lib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
