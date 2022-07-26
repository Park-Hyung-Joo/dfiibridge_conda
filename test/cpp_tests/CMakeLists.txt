project(DfiiBridgeCore_test  LANGUAGES CXX)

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

target_link_libraries(DfiiBridgeCore_test zmq)
target_link_libraries(DfiiBridgeCore_test gtest gmock Threads::Threads)
target_link_libraries(DfiiBridgeCore_test stdc++fs)

gtest_discover_tests(DfiiBridgeCore_test)
