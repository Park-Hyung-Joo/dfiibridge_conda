message( "-------------------------------" )
message( "GCC: ${CMAKE_C_COMPILER}" )
message( "G++: ${CMAKE_CXX_COMPILER}" )
message( "-------------------------------\n" )


project(DfiiBridgeCore C CXX)
set(PROJECT_DESCRIPTION   "Core of the DfiiBridge")
set(PROJECT_AUTHOR        "Infineon Technology AG")


if(NOT GCC_LIB_DIR)
    execute_process(COMMAND "which gcc" OUTPUT_VARIABLE GCC_LIB_DIR)
    get_filename_component(TMP ${CMAKE_CXX_COMPILER} DIRECTORY)
    set(GCC_LIB_DIR "${TMP}/../lib64")
    message( "GCC_LIB_DIR = ${GCC_LIB_DIR}" )
endif()

###########################################################################
# See https://gitlab.kitware.com/cmake/community/-/wikis/doc/cmake/RPATH-handling
# use, i.e. don't skip the full RPATH for the build tree
set(CMAKE_SKIP_BUILD_RPATH FALSE)
# when building, don't use the install RPATH already
# (but later on when installing)
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_INSTALL_RPATH "./:${GCC_LIB_DIR}")
# add the automatically determined parts of the RPATH
# which point to directories outside the build tree to the install RPATH
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
###########################################################################

# ---------------------------------------------------------
# Features
# ---------------------------------------------------------
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wfatal-errors -fPIC")

set(CMAKE_CXX_STANDARD 17)

cmake_minimum_required(VERSION 3.14)
project(DfiiBridgeCore C CXX)

include_directories("swig/include/")
include_directories("ext_packages/libzmq-4.3.4/install/include")
link_directories("ext_packages/libzmq-4.3.4/install/lib")


include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)

FetchContent_MakeAvailable(googletest)

include_directories("${CMAKE_CURRENT_BINARY_DIR}/_deps/googletest-src/googlemock/include")
include_directories("${CMAKE_CURRENT_BINARY_DIR}/_deps/googletest-src/googletest/include")
link_directories("${CMAKE_CURRENT_BINARY_DIR}/lib")

add_subdirectory(test/cpp_tests)