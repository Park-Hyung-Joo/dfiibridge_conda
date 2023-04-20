project(Example C CXX)
set(PROJECT_DESCRIPTION   "Example C++")
set(PROJECT_AUTHOR        "Infineon Technologies AG")
set(CMAKE_CXX_STANDARD 17)

cmake_minimum_required(VERSION 3.14)

file(GLOB SOURCES main.cpp)

add_subdirectory(../../../languages/cpp/ cpp_core)

add_executable(example ${SOURCES})

target_link_libraries(example DfiiBridgeCore_lib)

