project(summary-flow)

add_executable(summary-flow
        summary-flow.cpp
        src/control/OneImageFlow.cpp
        src/input/InputReader.cpp
        src/model/ColorScheme.cpp
        src/model/DrawingBuffer.cpp
        src/utils.cpp)

target_compile_features(summary-flow PRIVATE cxx_auto_type)
target_compile_options(summary-flow PRIVATE -fext-numeric-literals)

target_include_directories(summary-flow PRIVATE
        include)

target_link_libraries(summary-flow PRIVATE
        graph-flow-utils)

install(TARGETS summary-flow
        DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)
