
cmake_minimum_required(VERSION 3.1)

project(dfiibridge_core C CXX)
set(PROJECT_DESCRIPTION   "Perl package of the DfiiBridge")
set(PROJECT_AUTHOR        "Infineon Technologies AG")

find_package(SWIG REQUIRED)
FIND_PACKAGE(PythonLibs REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC -static-libgcc -static-libstdc++ -std=c++11 -fpermissive")


add_subdirectory(../../languages/cpp/ cpp_core)


include(${SWIG_USE_FILE})
SET(CMAKE_SWIG_FLAGS "-threads")
include_directories(../../swig/include)
include_directories(${PYTHON_INCLUDE_PATH})

set_source_files_properties(../../swig/src/DfiiBridge.i PROPERTIES CPLUSPLUS ON)
set_property(SOURCE ../../swig/src/DfiiBridge.i PROPERTY SWIG_FLAGS "-py3" "-threads")

swig_add_library(dfiibridge_core LANGUAGE python SOURCES ../../swig/src/DfiiBridge.i)


SWIG_LINK_LIBRARIES(dfiibridge_core DfiiBridgeCore_lib)
