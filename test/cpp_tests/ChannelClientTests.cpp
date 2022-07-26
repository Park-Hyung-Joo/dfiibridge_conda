#include <chrono>
#include <condition_variable>
#include <thread>
#include <gtest/gtest.h>


#include "ChannelClient.hpp"
#include "ChannelServer.hpp"
#include "TestFixtures.hpp"


/**
 * @brief This class implements the test fixture for the ChannelClient tests.
 *        The class offers a dummy server as a class member, which can be used for
 *        tests which whats to verify the connection or the sending behavior.
 *        The setup method connects the server to a free port and the teadown method
 *        disconnects the server. Therefore each call of a test method has a fresh new
 *        server instance.
 */
class ChannelClientTests : public DfiiBrigdeTestFixture
{
  public:

    ChannelClientTests():
        dummyServer()
    {
    }

    /**
     * @brief Initialize and connect the dummy server to a new free port an
     *
     */
    void SetUp() override
    {
      EXPECT_NO_THROW(dummyServer.bind_free_port());
    }

    /**
     * @brief close the server connection
     *
     */
    void TearDown() override
    {
      EXPECT_NO_THROW(dummyServer.close());
    }

  protected:

    // some tests need a server to establish a connection
    ChannelServer dummyServer;
};


/**
 * @brief This template class implements a relay channel which can be used to ChannelClient
 *        and ChannelServer tesst to verify the send and recieve functionality.
 *        The class constructor starts thread function, which creates a new channel instance.
 *        Afterwards the thread function tries to get some data out of the channel and sends this
 *        data back.
 *        The started thread is active until the class instance is deleted.
 */

class AsyncDummyServer
{
public:

  /**
   * @brief Construct a new Async Dummy Server object
   *        Start a new thread and wait until der channel instance is created
   */
  AsyncDummyServer()
  {
    thread = new std::thread(&AsyncDummyServer::threadFunction, this);

    std::unique_lock<std::mutex> lck(mutex_);
    condVar.wait(lck);
  }

  ~AsyncDummyServer()
  {
    listening = false;
    if (thread != nullptr)
    {
      thread->join();
      delete thread;
    }
  }

   // the public channel instance
  std::shared_ptr<ChannelServer> serverInstance;

private:

  /**
   * @brief The function create a new channel instance, starts this instance and enter a endlees loop.
   *        Inside this loop the channel reads data from his socket and send the recieved data back to
   *        the sender.
   */
  void threadFunction()
  {

    serverInstance = std::make_shared<ChannelServer>();

    listening = true;
    EXPECT_NO_THROW(serverInstance->bind_free_port());
    condVar.notify_one();

    while (listening)
    {
      try
      {
        auto msg = serverInstance->recv_string(100);

        if (!msg.empty())
        {
          serverInstance->send_string(msg.c_str());
          continue;
        }
      }
      catch(const std::exception& e)
      {
        // Ignore timeouts
      }

    }
  };

  // flag to keep the thread function alive
  std::atomic<bool>  listening = false;

  std::thread* thread = nullptr;

  // the condition variable is used to wait until the thread function is started and
  // channel instance is created and bind to a free port.
  std::condition_variable condVar;
  std::mutex mutex_;
};

TEST_F(ChannelClientTests, Constructor)
{
  {
    ChannelClient myClient;

    EXPECT_FALSE(myClient.connected);
    EXPECT_TRUE(myClient.endpoint.empty());
    EXPECT_EQ(cCurrentHost, myClient.get_hostname());
    EXPECT_EQ(myClient.get_port(), 0);

    EXPECT_TRUE(myClient.get_target_hostname().empty());
    EXPECT_TRUE(myClient.get_target_key().empty());
    EXPECT_EQ(myClient.get_target_port(), -1);
  }

  {
    ChannelClient myClient(dummySession);

    EXPECT_FALSE(myClient.connected);
    EXPECT_EQ("Dummy", myClient.get_target_hostname());
    EXPECT_EQ(13, myClient.get_target_port());

    EXPECT_EQ(dummySession, myClient.get_target_session());
  }
}

TEST_F(ChannelClientTests, BadConnect)
{
  {
    ChannelClient myClient;

    EXPECT_THROW(myClient.connect(), std::runtime_error);
    EXPECT_FALSE(myClient.connected);
    EXPECT_TRUE(myClient.endpoint.empty());
    EXPECT_TRUE(myClient.get_target_key().empty());
    EXPECT_EQ(myClient.get_target_port(), -1);
  }

  {
    const auto connect_str = "tcp://veryverybadstringEXawDrZVC:93029";
    ChannelClient myClient;

    EXPECT_THROW(myClient.connect(connect_str), std::runtime_error);
    EXPECT_FALSE(myClient.connected);
    EXPECT_TRUE(myClient.endpoint.empty());
    EXPECT_TRUE(myClient.get_target_key().empty());
    EXPECT_EQ(myClient.get_target_port(), -1);
  }
}

TEST_F(ChannelClientTests, Connect)
{
    Session aSession(dummyServer.get_hostname(), dummyServer.get_port(), "myKey");

    ChannelClient myClient(aSession);

    EXPECT_FALSE(myClient.connected);
    EXPECT_NO_THROW(myClient.connect());
    EXPECT_TRUE(myClient.connected);
    EXPECT_FALSE(myClient.endpoint.empty());

    EXPECT_EQ(dummyServer.get_hostname(), myClient.get_target_hostname());
    EXPECT_EQ(dummyServer.get_port(), myClient.get_target_port());
    EXPECT_EQ("myKey", myClient.get_target_key());

    // a second connect should change anything
    EXPECT_NO_THROW(myClient.connect());
    EXPECT_TRUE(myClient.connected);
    EXPECT_EQ("myKey", myClient.get_target_key());
}

TEST_F(ChannelClientTests, Reconnect)
{
  ChannelClient myClient;
  {
    // verify that an exception is thrown, when the client wasn't connected before
    EXPECT_FALSE(myClient.connected);
    EXPECT_THROW(myClient.reconnect(), zmq::error_t);
    EXPECT_FALSE(myClient.connected);
  }

  {
    // connect the client to the dummy server and verify that the client is connected.
    Session aSession(dummyServer.get_hostname(), dummyServer.get_port(), "myKey");
    ChannelClient myClient(aSession);

    EXPECT_NO_THROW(myClient.connect());
    EXPECT_TRUE(myClient.connected);

    const auto endpoint_after_first_connect = myClient.endpoint;
    EXPECT_FALSE(myClient.endpoint.empty());

    // verify that the client is connected to to the same endpoint when we call reconnect
    EXPECT_NO_THROW(myClient.reconnect());
    EXPECT_TRUE(myClient.connected);
    EXPECT_EQ(endpoint_after_first_connect, myClient.endpoint);
  }
}

TEST_F(ChannelClientTests, SetTargetSession)
{
  ChannelClient myClient;

  EXPECT_TRUE(myClient.get_target_hostname().empty());
  EXPECT_TRUE(myClient.get_target_key().empty());
  EXPECT_EQ(myClient.get_target_port(), -1);

  Session tSession("myTestHost", 7171, "goodTesting");

  EXPECT_NO_THROW(myClient.set_target_session(tSession));
  EXPECT_EQ(tSession, myClient.get_target_session());
  EXPECT_FALSE(myClient.connected);
  EXPECT_TRUE(myClient.endpoint.empty());
}

TEST_F(ChannelClientTests, SendString)
{
  {
    Session aSession;
    ChannelClient myClient;

    // we expect that an exception is thrown when the channel client isn't connected
    EXPECT_FALSE(myClient.connected);
    EXPECT_THROW(myClient.send_string("you have mail"), std::runtime_error);
  }


  {
    // a not connected session shouldn't fail when a message is send
    Session aSession(dummyServer.get_hostname(), dummyServer.get_port(), "myKey");
    ChannelClient myClient(aSession);
    EXPECT_NO_THROW(myClient.connect());

    EXPECT_TRUE(myClient.connected);
    EXPECT_THROW(myClient.send_string(nullptr), std::runtime_error);
  }


  {
    // verify that the multiple sending of messages to a ChannelServer instance
    // the asncServer ist started in this own thread and sends the recieved message
    // back to the sender
    AsyncDummyServer asyncServer;

    EXPECT_TRUE(asyncServer.serverInstance);
    Session aSession(asyncServer.serverInstance->get_hostname(), asyncServer.serverInstance->get_port(), "myKey");

    ChannelClient myClient(aSession);
    EXPECT_NO_THROW(myClient.connect());
    EXPECT_TRUE(myClient.connected);

    EXPECT_NO_THROW(myClient.send_string("you have mail"));

    EXPECT_TRUE(myClient.connected);

    EXPECT_EQ("you have mail", myClient.recv_string());
  }

}

TEST_F(ChannelClientTests, SendRecv)
{

  {
    Session aSession;
    ChannelClient myClient;

    // we expect that an exception is thrown when the channel client isn't connected
    EXPECT_FALSE(myClient.connected);
    EXPECT_THROW(myClient.send_string("you have mail"), std::runtime_error);
  }

  {
    // a not connected session shouldn't fail when a message is send
    Session aSession(dummyServer.get_hostname(), dummyServer.get_port(), "myKey");
    ChannelClient myClient(aSession);
    EXPECT_NO_THROW(myClient.connect());

    EXPECT_TRUE(myClient.connected);

    EXPECT_THROW(myClient.send_string(nullptr), std::runtime_error);
  }

  {
    Session aSession(dummyServer.get_hostname(), dummyServer.get_port(), "myKey");
    ChannelClient myClient(aSession);
    EXPECT_NO_THROW(myClient.connect());
    EXPECT_TRUE(myClient.connected);

    std::string answer;

    EXPECT_NO_THROW(myClient.send_string("Infineon AG"));
    EXPECT_THROW(answer = myClient.recv_string(100), std::runtime_error);
  }


  {
    // We use a AyncDummerServer to send the recieved message back to the calling client.
    AsyncDummyServer asyncServer;

    EXPECT_TRUE(asyncServer.serverInstance);
    Session aSession(asyncServer.serverInstance->get_hostname(), asyncServer.serverInstance->get_port(), "myKey");

    ChannelClient myClient(aSession);
    EXPECT_NO_THROW(myClient.connect());
    EXPECT_TRUE(myClient.connected);

    std::string answer;
    EXPECT_NO_THROW(myClient.send_string("Qualcomm"));
    EXPECT_NO_THROW(answer = myClient.recv_string());
    EXPECT_EQ("Qualcomm", answer);


    const auto used_timeout(1000);
    EXPECT_NO_THROW(myClient.send_string("Qualcomm"));
    EXPECT_NO_THROW(answer = myClient.recv_string(used_timeout));
    EXPECT_EQ("Qualcomm", answer);
  }
}