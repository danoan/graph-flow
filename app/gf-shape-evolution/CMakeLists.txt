project(gf-shape-evolution)

add_executable(gf-shape-evolution
        src/input/InputReader.cpp
        src/utils.cpp
        main.cpp)

target_include_directories(gf-shape-evolution PRIVATE
        include)

target_link_libraries(gf-shape-evolution PRIVATE
        graph-flow-shape-evolution)

install(TARGETS gf-shape-evolution
        DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)
