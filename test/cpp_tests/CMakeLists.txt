message( "------------------------------------" )
message( "Compilation of the CPP Tests started" )
message( "-------------------------------------\n" )

project(DfiiBridgeCore_test C CXX)
set(PROJECT_DESCRIPTION   "Tests of the DfiiBridgeCore")
set(PROJECT_AUTHOR        "Infineon Technology AG")

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wfatal-errors -fPIC")
set(CMAKE_CXX_STANDARD 17)

cmake_minimum_required(VERSION 3.14)

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)

FetchContent_MakeAvailable(googletest)

find_package(Threads REQUIRED)

enable_testing()

set(TEST_SOURCES
      ../../swig/src/DfiiBridgeClient.cpp
      ../../swig/src/DfiiBridgeCore.cpp
     ../../swig/src/DfiiBridgeServer.cpp
     ../../swig/src/Session.cpp
     ../../swig/src/CoreSessionManager.cpp
     ../../swig/src/Channel.cpp
     ../../swig/src/ChannelServer.cpp
     ../../swig/src/ChannelClient.cpp
      ChannelClientTests.cpp
      ChannelServerTests.cpp
      CoreSessionManagerTests.cpp
      DfiiBridgeClientTests.cpp
      DfiiBridgeServerTests.cpp
      main.cpp
      SessionTests.cpp)

add_executable(DfiiBridgeCore_test ${TEST_SOURCES})

include(GoogleTest)

target_include_directories(DfiiBridgeCore_test PUBLIC "../../swig/include/")
target_link_libraries(DfiiBridgeCore_test zmq)
target_link_libraries(DfiiBridgeCore_test gtest gmock Threads::Threads)
target_link_libraries(DfiiBridgeCore_test stdc++fs)

gtest_discover_tests(DfiiBridgeCore_test)
