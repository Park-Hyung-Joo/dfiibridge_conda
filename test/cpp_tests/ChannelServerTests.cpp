#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "globals.hpp"

#include "ChannelServer.hpp"
#include "TestFixtures.hpp"

using ::testing::StartsWith;

using ChannelServerTests = DfiiBrigdeTestFixture;

TEST_F(ChannelServerTests, Constructor)
{
  ChannelServer myServer;

  EXPECT_TRUE( myServer.bind_address.empty());
  EXPECT_EQ(cCurrentHost, myServer.get_hostname());
  EXPECT_THROW(myServer.get_port(), std::exception);
}


TEST_F(ChannelServerTests, Bind)
{
  ChannelServer myServer;

  {
    const auto invalid_addr("Infineon");
    EXPECT_THROW(myServer.bind(invalid_addr), zmq::error_t);
    EXPECT_TRUE(myServer.bind_address.empty());
  }

  {
    const auto valid_addr("tcp://0.0.0.0:8911");
    EXPECT_NO_THROW(myServer.bind("tcp://0.0.0.0:8911");
    EXPECT_EQ(valid_addr, myServer.bind_address));
    EXPECT_EQ(8911, myServer.get_port());
  }
}


TEST_F(ChannelServerTests, BindFreePort)
{
  ChannelServer myServer;

  EXPECT_NO_THROW(myServer.bind_free_port());
  EXPECT_THAT(myServer.bind_address, StartsWith("tcp://"));
  EXPECT_GE(myServer.get_port(), 1);
}


TEST_F(ChannelServerTests, RecvString)
{
  ChannelServer myServer;

  const auto timeout(2);
  std::string msg;

  EXPECT_NE(timeout, -1);
  EXPECT_THROW(msg = myServer.recv_string(timeout), std::runtime_error);
}
