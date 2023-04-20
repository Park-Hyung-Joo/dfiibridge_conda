#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>
#include "globals.hpp"


#include "DfiiBridgeServer.hpp"
#include "TestFixtures.hpp"

using ::testing::StartsWith;
using ::testing::HasSubstr;

using DfiiBridgeServerTests = DfiiBrigdeTestFixture;

/**
 * Verify the default constructor
 */
TEST_F(DfiiBridgeServerTests, DefaultConstructor)
{
    DfiiBridgeServer myServer;

    EXPECT_NE(nullptr, myServer.get_session_manager());
    EXPECT_GE(myServer.get_port(), 1);
    EXPECT_EQ(cCurrentHost, myServer.get_hostname());
    EXPECT_THAT(myServer.get_session_file_path(), StartsWith(userHomePath.string()));
    EXPECT_THAT(myServer.get_session_file_path(), HasSubstr(cCurrentHost));
    EXPECT_TRUE(myServer.get_session().userdata.empty());

    EXPECT_EQ(-1, myServer.get_session().port);
}


/**
 * Verify that the constructor passes the userdata to the created target session
 */
TEST_F(DfiiBridgeServerTests, ConstructorWithUserData)
{
    const UserDataMap myData({{"userKey", "userData"}});
    DfiiBridgeServer myServer(myData);

    EXPECT_NE(nullptr, myServer.get_session_manager());
    EXPECT_GE(myServer.get_port(), 1);
    EXPECT_EQ(cCurrentHost, myServer.get_hostname());
    auto usrData = myServer.get_session().userdata;

    EXPECT_EQ(size_t(1), myServer.get_session().userdata.size());
    EXPECT_EQ("userData", myServer.get_session().userdata.at("userKey"));
}


TEST_F(DfiiBridgeServerTests, GenRandomKey)
{
    DfiiBridgeServer myServer;
    std::string newKey;

    EXPECT_NO_THROW(newKey = myServer.gen_random_key(0));
    EXPECT_TRUE(newKey.empty());

    EXPECT_NO_THROW(newKey = myServer.gen_random_key(11));
    EXPECT_EQ(size_t(11), newKey.size());
}


/**
 * Verify that the function DfiiBridgeServer::handle_one_request detects wrong or incomplete
 * input data and that the correct error is thrown.
 */
TEST_F(DfiiBridgeServerTests, HandleOneRequest_ErrorHandling)
{
    std::string answer;
    DfiiBridgeServer myServer;

    EXPECT_THROW_MESSAGE(answer = myServer.handle_one_request(nlohmann::json()), std::runtime_error, "Function name is not given.");
    EXPECT_TRUE(answer.empty());

    nlohmann::json myJson;
    myJson["func"] = "myRemoteFunctionName";
    EXPECT_THROW_MESSAGE(answer = myServer.handle_one_request(myJson), std::runtime_error, "Key is not given.");
    EXPECT_TRUE(answer.empty());

    // the passed key is not the key of the target session -> runtime error
    myJson["key"] = "myKey";
    EXPECT_THROW_MESSAGE(answer = myServer.handle_one_request(myJson), std::runtime_error, "Key in the payload is wrong! Expected is the host session key: \"\"");
    EXPECT_TRUE(answer.empty());

    answer.clear();
    myJson["key"] = myServer.get_session().key;
    EXPECT_THROW_MESSAGE(answer = myServer.handle_one_request(myJson), std::runtime_error, "The keyword 'args' in the payload is missing!");
    EXPECT_TRUE(answer.empty());

    answer.clear();
    // the required function isn't registered yet -> runtime error
    myJson["args"] = ExecArgumentVector();
    EXPECT_THROW_MESSAGE(answer = myServer.handle_one_request(myJson), std::runtime_error, "Requested function \"myRemoteFunctionName\" is not defined/registered!");
    EXPECT_TRUE(answer.empty());
}

TEST_F(DfiiBridgeServerTests, HandleOneRequest)
{
    DfiiBridgeServer myServer;

    DoNothingCallBack theCallback;
    EXPECT_NO_THROW(myServer.register_function("noNothing", &theCallback));

    nlohmann::json myJson;

    {
        myJson["func"] = "noNothing";
        myJson["key"] = myServer.get_session().key;
        myJson["args"] = ExecArgumentVector();

        std::string answer;
        EXPECT_NO_THROW(answer = myServer.handle_one_request(myJson));
        EXPECT_EQ("Nothing to do", answer);
        EXPECT_EQ(1, theCallback.executionCounter);
    }

    {
        std::string answer;
        // for the second call we will add some data to the execution arguments
        myJson["args"] = ExecArgumentVector({"a1", "a2"});

        EXPECT_NO_THROW(answer = myServer.handle_one_request(myJson));
        EXPECT_EQ("Nothing to do (a1,a2)", answer);
        EXPECT_EQ(2, theCallback.executionCounter);
    }

    {
        std::string answer;

        ChannelServer origServer;
        EXPECT_NO_THROW(origServer.bind_free_port());

        CoreSessionManager csm;
        Session origSession(origServer.get_hostname(), origServer.get_port(), "origSessionKey");
        csm.write_as_json(origSession);

        // set the origin properties and call the remote callback with different arguements
        myJson["origin_hostname"] = origSession.hostname;
        myJson["origin_port"] = origSession.port;
        myJson["args"] = ExecArgumentVector({"x", "z", "y"});

        EXPECT_NO_THROW(answer = myServer.handle_one_request(myJson));
        EXPECT_EQ("Nothing to do (x,z,y)", answer);
        EXPECT_EQ(3, theCallback.executionCounter);
    }

}

TEST_F(DfiiBridgeServerTests, RegisterFunction)
{
    std::string answer;
    DfiiBridgeServer myServer;

    // a nullpter isn't allowed to register
    EXPECT_THROW_MESSAGE(myServer.register_function("myCallbackName", nullptr), std::runtime_error, "Can't register a nullptr as a callback!");

    DoNothingCallBack theCallback;

    EXPECT_THROW_MESSAGE(myServer.register_function("", &theCallback), std::runtime_error, "A non empty register name is needed!");

    EXPECT_NO_THROW(myServer.register_function("myFunKey", &theCallback));
    EXPECT_EQ(0, theCallback.executionCounter);

    {
        // try to registed the same name twice -> runtime error
        EXPECT_THROW_MESSAGE(myServer.register_function("myFunKey", &theCallback), std::runtime_error, "The used name is already registered yet!");
        EXPECT_EQ(0, theCallback.executionCounter);

        DoNothingCallBack anotherCB;
        EXPECT_THROW_MESSAGE(myServer.register_function("myFunKey", &anotherCB), std::runtime_error, "The used name is already registered yet!");
    }
}

TEST_F(DfiiBridgeServerTests, PingPong)
{
    std::string answer;
    DfiiBridgeServer target_server;
    DfiiBridgeServer origin_server;

    EchoCallBack echoCallback;
    PingPongCallBack pingPongCallback;
    EXPECT_NO_THROW(target_server.register_function("echo", &echoCallback));
    EXPECT_NO_THROW(origin_server.register_function("echo", &echoCallback));
    EXPECT_NO_THROW(target_server.register_function("ping_pong", &pingPongCallback));
    EXPECT_NO_THROW(origin_server.register_function("ping_pong", &pingPongCallback));

    EXPECT_NO_THROW(target_server.listen_async());
    EXPECT_NO_THROW(origin_server.listen_async());

    EXPECT_GE(target_server.get_port(), 1);

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    DfiiBridgeClient aClient;

    aClient.set_origin_session(origin_server.get_session());
    EXPECT_NO_THROW(aClient.connect_to_endpoint(target_server.get_session()));

    {
        auto ret = aClient.execute("ping_pong", {"ping"});
        EXPECT_FALSE(ret.empty());
        answer = ret[0];
        EXPECT_EQ("pingpong", answer);

        // Try it a second time to be sure
        ret = aClient.execute("ping_pong", {"ping"});
        EXPECT_FALSE(ret.empty());
        answer = ret[0];
        EXPECT_EQ("pingpong", answer);
    }
}
