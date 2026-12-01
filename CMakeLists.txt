cmake_minimum_required(VERSION 3.16)
project(MiniGC LANGUAGES CXX)

add_library(minigc INTERFACE)
target_include_directories(minigc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(minigc INTERFACE cxx_std_17)

add_executable(minigc_demo examples/demo.cpp)
target_link_libraries(minigc_demo PRIVATE minigc)

add_executable(minigc_managed_graph examples/managed_graph.cpp)
target_link_libraries(minigc_managed_graph PRIVATE minigc)

add_executable(minigc_simple_program examples/simple_program.cpp)
target_link_libraries(minigc_simple_program PRIVATE minigc)

include(CTest)
if(BUILD_TESTING)
    add_executable(minigc_tests tests/test_gc.cpp)
    target_link_libraries(minigc_tests PRIVATE minigc)
    add_test(NAME minigc_tests COMMAND minigc_tests)
endif()
