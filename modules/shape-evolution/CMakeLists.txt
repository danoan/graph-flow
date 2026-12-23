project(graph-flow-shape-evolution)

add_library(graph-flow-shape-evolution
        src/model/GraphModel.cpp)

target_include_directories(graph-flow-shape-evolution PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(graph-flow-shape-evolution PUBLIC
        graph-flow-core)

install(DIRECTORY include
        DESTINATION ${CMAKE_INSTALL_PREFIX})

install(TARGETS graph-flow-shape-evolution
        LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/lib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
