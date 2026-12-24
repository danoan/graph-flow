project(graph-flow-utils)

add_library(graph-flow-utils
        src/digital/morphology.cpp
        src/digital/representation.cpp
        src/digital/shapes.cpp
        src/digital/contour.cpp
        src/digital/transform.cpp
        src/digital/set-operations.cpp
        src/digital/misc.cpp
        src/digital/types/BeanShape.cpp
        src/digital/types/Neighborhood.cpp
        src/energy.cpp
        src/display.cpp
        src/string.cpp
        src/image.cpp
        src/timer.cpp)

target_include_directories(graph-flow-utils PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(graph-flow-utils PUBLIC
        graph-flow-external)

install(DIRECTORY include
        DESTINATION ${CMAKE_INSTALL_PREFIX})

install(TARGETS graph-flow-utils
        LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}/lib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
