project(graph-flow-io)

add_library(graph-flow-io
        src/GrabCut.cpp
        src/GrabCutIO.cpp)

target_include_directories(graph-flow-io PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(graph-flow-io PUBLIC
        graph-flow-external)

install(DIRECTORY include
        DESTINATION ${CMAKE_INSTALL_PREFIX})

install(TARGETS graph-flow-io
        LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/lib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
