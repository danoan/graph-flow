project(seed-selector)

add_executable(seed-selector
        seed-selector.cpp
        src/GUIControl.cpp
        src/GUIData.cpp
        src/InputData.cpp
        src/MaskSelector.cpp
        src/RectSelector.cpp)

target_include_directories(seed-selector PRIVATE
        include)

target_link_libraries(seed-selector PRIVATE
        graph-flow-utils)

install(TARGETS seed-selector
        DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)
