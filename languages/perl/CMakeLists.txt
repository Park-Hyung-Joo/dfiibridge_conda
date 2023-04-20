
cmake_minimum_required(VERSION 3.14.5)

# The module name has been changed to dfiibridge_core, which conforms to the python naming convention.
# For the perl module, we'd like to stick with DfiiBridgeCore. Therefore we set the module name explicitly.
# For this we need to enable the cmake policy CMP0086.
cmake_policy(SET CMP0086 NEW)

project(DfiiBridgeCore C CXX)
set(PROJECT_DESCRIPTION   "Perl package of the DfiiBridge")
set(PROJECT_AUTHOR        "Infineon Technologies AG")

find_package(SWIG REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC -static-libgcc -static-libstdc++ -std=c++11 -fpermissive -DHAS_BOOL -Wno-pedantic -Wno-register -Wno-literal-suffix -D_REENTRANT -D_GNU_SOURCE -DTHREADS_HAVE_PIDS -fno-strict-aliasing -pipe -I/usr/local/include -D_LARGEFILE_SOURCE -D_FILE_OFFSET_BITS=64 -I/usr/include/gdbm -DPERL_USE_SAFE_PUTENV")


add_subdirectory(../../languages/cpp/ cpp_core)


include(${SWIG_USE_FILE})
include_directories(../../swig/include)
include_directories(/opt/perl_5.18.2/linux50_64/lib/CORE)

set_source_files_properties(../../swig/src/DfiiBridge.i PROPERTIES CPLUSPLUS ON SWIG_MODULE_NAME DfiiBridgeCore)

set_property(SOURCE ./../swig/src/DfiiBridge.i.i PROPERTY SWIG_MODULE_NAME DfiiBridgeCore)
swig_add_library(DfiiBridgeCore LANGUAGE perl5 SOURCES ../../swig/src/DfiiBridge.i)

SWIG_LINK_LIBRARIES(DfiiBridgeCore DfiiBridgeCore_lib)
