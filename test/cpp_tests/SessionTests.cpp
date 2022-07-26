#include <gtest/gtest.h>

#include "Session.hpp"
#include "TestFixtures.hpp"

using SessionTests = DfiiBrigdeTestFixture;

TEST(SessionTests, DefaultConstructor) 
{
   Session aSession;
   
   EXPECT_TRUE(aSession.key.empty());
   EXPECT_TRUE(aSession.hostname.empty());
   EXPECT_TRUE(aSession.userdata.empty());
   EXPECT_FALSE(aSession.version.empty());
   EXPECT_EQ(-1, aSession.port);
}

TEST(SessionTests, Constructor) 
{
   {
        // user data and version are optional
        Session aSession("myHost", 4711, "ourKey");
        
        EXPECT_EQ("ourKey", aSession.key);
        EXPECT_EQ("myHost", aSession.hostname);
        EXPECT_EQ(4711, aSession.port);
        EXPECT_EQ("0.4.0", aSession.version);
        EXPECT_TRUE(aSession.userdata.empty());
   }

   {
        Session aSession("myHost", 4711, "ourKey", "myVersion", 
            {{"userKey", "userData"},{"globalKey", "globalData"} } );
    
        EXPECT_EQ("ourKey", aSession.key);
        EXPECT_EQ("myHost", aSession.hostname);
        EXPECT_EQ("myVersion", aSession.version);
        EXPECT_EQ(4711, aSession.port);
        EXPECT_EQ(size_t(2), aSession.userdata.size());
        EXPECT_EQ("userData", aSession.userdata["userKey"]);
        EXPECT_EQ("globalData", aSession.userdata["globalKey"]);
   }
}

TEST(SessionTests, Operators) 
{
    Session aSession("myHost", 2022, "ourKey", "myVersion",
                     {{"userKey", "userData"}, {"globalKey", "globalData"}});

    Session bSession = aSession;
    EXPECT_EQ(aSession, aSession);
    EXPECT_EQ(aSession, bSession);

    {
        bSession.port = 17;
        EXPECT_NE(aSession, bSession);
    }

    {
        bSession.port = 2022;
        bSession.hostname = "MyHorst";
        EXPECT_NE(aSession, bSession);
    }

    {
        bSession.version = "today";
        bSession.hostname = "myHost";
        EXPECT_NE(aSession, bSession);
    }

    {
        // userdata isn't part of the comparsion operator!
        bSession.version = "myVersion";
        bSession.userdata.clear();
        EXPECT_EQ(aSession, bSession);
    }
}

TEST(SessionTests, FromStringThrowsExpection)
{
    // Session aSession;

    {
        nlohmann::json myJson;
        // no required keyword "hostname"
        EXPECT_THROW(Session::from_string(myJson.dump()), std::runtime_error);
        
    }

    {
        nlohmann::json myJson;
        myJson["hostname"] = "YourHost";
        // no required keyword "port"
        EXPECT_THROW_MESSAGE(Session::from_string(myJson.dump()), std::runtime_error, "Port is not defined in json string.");
    }

    {
        nlohmann::json myJson;
        myJson["hostname"] = "YourHost";
        myJson["port"] = 718;
        // no required keyword "key"
        EXPECT_THROW_MESSAGE(Session::from_string(myJson.dump()), std::runtime_error, "Key is not defined in json string.");
    }
}

TEST(SessionTests, FromString)
{
    Session aSession;

    // create a valid json object and set the session menbers
    nlohmann::json myJson;
    myJson["version"] = "NewVersion";
    myJson["hostname"] = "YourHost";
    myJson["key"] = "myKey";
    myJson["port"] = 718;

    EXPECT_NO_THROW(aSession = Session::from_string(myJson.dump()));

    EXPECT_EQ("NewVersion", aSession.version);
    EXPECT_EQ("myKey", aSession.key);
    EXPECT_EQ("YourHost", aSession.hostname);
    EXPECT_EQ(718, aSession.port);
    EXPECT_TRUE(aSession.userdata.empty());

    myJson["userdata"] = {{ "key", "value"}};

    EXPECT_NO_THROW(aSession = Session::from_string(myJson.dump()));
    EXPECT_EQ(size_t(1), aSession.userdata.size());
    EXPECT_EQ("value", aSession.userdata["key"]);

 }

TEST(SessionTests, SetUserData)
{
    {
        Session aSession;

        UserDataMap myUserData({{"k1", "val1"}, {"k2", "val2"}});
        EXPECT_NO_THROW(aSession.set_userdata(myUserData));
        EXPECT_EQ(size_t(2), aSession.userdata.size());
        EXPECT_EQ("val1", aSession.userdata["k1"]);
    }

    {
        Session aSession;

        nlohmann::json myJson;
        myJson = {{"key", "value"}, {"anotherKey", "anotherVal"}};

        EXPECT_NO_THROW(aSession.set_userdata(myJson));

        EXPECT_EQ(size_t(2), aSession.userdata.size());
        EXPECT_EQ("anotherVal", aSession.userdata["anotherKey"]);
    }
}

TEST(SessionTests, GetJson)
{

    Session aSession("myHost", 4711, "ourKey");

    auto aJson = aSession.get_json();

    EXPECT_FALSE(aJson.empty());
    EXPECT_EQ(4711, aJson["port"]);
    EXPECT_EQ("myHost", aJson["hostname"]);
    EXPECT_EQ("ourKey", aJson["key"]);

    aSession.version = "newVersion";
    aSession.userdata = {{"userKey", "userData"}, {"globalKey", "globalData"}};

    aJson = aSession.get_json();

    EXPECT_EQ("newVersion", aJson["version"]);
    EXPECT_EQ(size_t(2), aSession.userdata.size());
    EXPECT_EQ("userData", aSession.userdata["userKey"]);
    EXPECT_EQ("globalData", aSession.userdata["globalKey"]);
}
