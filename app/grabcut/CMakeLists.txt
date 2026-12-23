project(grabcut)

add_executable(grabcut
        GrabCut.cpp
        src/InputData.cpp)

target_include_directories(grabcut PRIVATE
        include)

target_link_libraries(grabcut PRIVATE
        graph-flow-io)

install(TARGETS grabcut
        DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)
