project(graph-flow-core)

set(LIBRARY_ACTION "STATIC")
if(${CREATE_SHARED_LIBRARIES})
    set(LIBRARY_ACTION "SHARED")
endif()


add_library(graph-flow-core ${LIBRARY_ACTION}
        src/FlowGraph.cpp
        src/OptimizationBand.cpp
        src/neighborhood/MorphologyNeighborhood.cpp
        src/neighborhood/RandomNeighborhood.cpp)

add_dependencies(graph-flow-core graph-flow-utils)

set_target_properties(graph-flow-core PROPERTIES
        COMPILE_FLAGS -fPIC
        )

target_include_directories(graph-flow-core PRIVATE
        include
        ${CMAKE_SOURCE_DIR}/modules/utils/include
        ${BOOST_INCLUDE_DIRS}
        ${DGTAL_INCLUDE_DIRS})

target_link_libraries(graph-flow-core
        -lgraph-flow-utils
        -lboost_system
        -lemon
        ${DGTAL_LIBRARIES})

install(DIRECTORY include
        DESTINATION ${CMAKE_INSTALL_PREFIX})

install(TARGETS graph-flow-core
        DESTINATION ${CMAKE_INSTALL_PREFIX}/lib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)