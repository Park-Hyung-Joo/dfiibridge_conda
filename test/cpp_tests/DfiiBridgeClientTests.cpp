#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>
#include "globals.hpp"

#include "DfiiBridgeClient.hpp"
#include "DfiiBridgeServer.hpp"
#include "TestFixtures.hpp"

using DfiiBridgeClientTests = DfiiBrigdeTestFixture;

TEST_F(DfiiBridgeClientTests, Constructor)
{
    DfiiBridgeClient aClient;

    EXPECT_FALSE(aClient.get_origin_session().is_valid());
}

TEST_F(DfiiBridgeClientTests, SetOriginSession)
{
    DfiiBridgeClient aClient;

    EXPECT_FALSE(aClient.get_origin_session().is_valid());

    EXPECT_NO_THROW(aClient.set_origin_session(dummySession));
    EXPECT_EQ(dummySession , aClient.get_origin_session());

}

/**
 * Verify that error handling for DfiiBridgeClient::execute.
 */
TEST_F(DfiiBridgeClientTests, Execute_ErrorHandling)
{
    DfiiBridgeServer aServer;
    EXPECT_NO_THROW(aServer.listen_async());

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    DfiiBridgeClient aClient;

    ExecResultVector results;
    EXPECT_THROW_MESSAGE(results = aClient.execute(""), std::runtime_error, "No endpoints attached.");
    EXPECT_TRUE(results.empty());

    CoreSessionManager sessionManager;
    auto aSession = sessionManager.get_session(aServer.get_hostname(), aServer.get_port());
    EXPECT_NO_THROW(aClient.connect_to_endpoint(aSession));

    EXPECT_THROW_MESSAGE(results = aClient.execute(""), std::runtime_error, "Function name can't be empty.");
    EXPECT_TRUE(results.empty());

    // verify that the server returns the correct error message when the client tries to execute
    // a function, which sin't registered in the server yet.
    EXPECT_NO_THROW(results = aClient.execute("notRegistered"));
    EXPECT_EQ(size_t(1), results.size());
    EXPECT_EQ("failure Requested function \"notRegistered\" is not defined/registered!", results[0]);
}

TEST_F(DfiiBridgeClientTests, Execute_WithReply)
{
    DfiiBridgeServer aServer;

    EXPECT_NO_THROW(aServer.listen_async());

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    DoNothingCallBack theCallback;
    EXPECT_NO_THROW(aServer.register_function("myCallbackName", &theCallback));

    CoreSessionManager sessionManager;
    auto aSession = sessionManager.get_session(aServer.get_hostname(), aServer.get_port());

    DfiiBridgeClient aClient;
    EXPECT_NO_THROW(aClient.connect_to_endpoint(aSession));

    ExecResultVector results;
    EXPECT_NO_THROW(results = aClient.execute("myCallbackName", {}, true));
    EXPECT_EQ(size_t(1), results.size());
    EXPECT_EQ("Nothing to do", results[0]);

    // we must wait until the server has processed the callback to access the counter
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    EXPECT_EQ(1, theCallback.executionCounter);

    EXPECT_NO_THROW(results = aClient.execute("myCallbackName", ExecArgumentVector({"a1", "a2"}), true));
    EXPECT_EQ(size_t(1), results.size());
    EXPECT_EQ("Nothing to do (a1,a2)", results[0]);
}



TEST_F(DfiiBridgeClientTests, ConnectToEndpoint)
{
    DfiiBridgeServer aServer;
    EXPECT_NO_THROW(aServer.listen_async());
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    CoreSessionManager sessionManager;
    auto aSession = sessionManager.get_session(aServer.get_hostname(), aServer.get_port());

    aSession.userdata = UserDataMap({{"key1", "value1"}, {"key2", "value2"}});

    DfiiBridgeClient aClient;
    {
        // use the json data to connect the session
        EXPECT_NO_THROW(aClient.connect_to_endpoint(aSession.get_json()));
    }

    {
        EXPECT_NO_THROW(aClient.clear_endpoints());
        EXPECT_NO_THROW(aClient.connect_to_endpoints(SessionVector({aSession})));
    }
}
