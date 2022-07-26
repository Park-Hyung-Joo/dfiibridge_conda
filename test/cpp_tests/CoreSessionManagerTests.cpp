#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

#include "ChannelServer.hpp"
#include "CoreSessionManager.hpp"
#include "TestFixtures.hpp"


namespace fs = std::filesystem;

using CoreSessionManagerTests = DfiiBrigdeTestFixture;

TEST_F(CoreSessionManagerTests, Constructor)
{
  CoreSessionManager sManager;

  const auto expectedRootDir = userHomePath / ".dfiiBridge";
  EXPECT_EQ(expectedRootDir.string(), sManager.default_root_directory());
  EXPECT_EQ(expectedRootDir.string(), sManager.get_root_directory());
  EXPECT_TRUE(sManager.find_sessions().empty());
}


TEST_F(CoreSessionManagerTests, SetRootDirectory)
{
  CoreSessionManager sManager;

  {
    EXPECT_NO_THROW(sManager.set_root_directory(tmpDirPath.u8string()));
    EXPECT_EQ(tmpDirPath.u8string(), sManager.get_root_directory());
  }

  {
    // using an empty directory name must raise a runtime error
    EXPECT_THROW(sManager.set_root_directory(""), std::runtime_error);
    EXPECT_EQ(tmpDirPath.u8string(), sManager.get_root_directory());
  }

  {
    // try to set the root directory to an non existisng directory must raise a runtime error
    const fs::path nonExistingDir = {tmpDirPath /= std::tmpnam(nullptr)};
    EXPECT_FALSE(fs::exists(nonExistingDir));
    EXPECT_THROW(sManager.set_root_directory(nonExistingDir.string()), fs::filesystem_error);
  }
}

TEST_F(CoreSessionManagerTests, GetSessionFilePath)
{
  CoreSessionManager sManager;

  {
    const auto expectedFilePath = userHomePath / ".dfiiBridge" / "Infineon_718.json";
    EXPECT_EQ(expectedFilePath.string(), sManager.get_session_file_path("Infineon", 718, false));
  }

  {
    // using an empty or not reachable host name should raise a runtime error
    // when the check flag is set
    EXPECT_NO_THROW(sManager.get_session_file_path("", 981, false));
    EXPECT_THROW(sManager.get_session_file_path("", 981, true), std::runtime_error);
  }

  {
    const auto expectedFilePath = userHomePath / ".dfiiBridge" / "Dummy_13.json";
    EXPECT_EQ(expectedFilePath.string(), sManager.get_session_file_path(dummySession, false));

    EXPECT_NO_THROW(sManager.write_as_json(dummySession));
    EXPECT_EQ(expectedFilePath.string(), sManager.get_session_file_path(dummySession, true));
  }
}

/**
 * @brief Verify that the error in CoreSessionManager::get_session works, especially the check
 *        for the required keywords
 */
TEST_F(CoreSessionManagerTests, GetSession_ErrorHandling)
{
  CoreSessionManager sManager;

  {
    // try to get a non existing session
    EXPECT_THROW(sManager.get_session("", 17, false), std::runtime_error);

    Session result;
    const auto aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_13.json";
    EXPECT_THROW_MESSAGE(sManager.get_session(aSessionFile.string()), std::runtime_error, "Path to the session does not exist!");
    EXPECT_EQ(-1, result.port);

    const auto aSessionFileWithError = userHomePath / ".dfiiBridge" / "Error.json";
    nlohmann::json myJson;

    {
      std::ofstream o(aSessionFileWithError.string());
      o << std::setw(4) << myJson << std::endl;

      EXPECT_THROW_MESSAGE(result = sManager.get_session(aSessionFileWithError.string()), std::runtime_error,
                           "Hostname is not defined in " + aSessionFileWithError.string());
      EXPECT_EQ(-1, result.port);
    }

    {
      myJson["hostname"] = "theHost";
      std::ofstream o(aSessionFileWithError.string());
      o << std::setw(4) << myJson << std::endl;

      EXPECT_THROW_MESSAGE(result = sManager.get_session(aSessionFileWithError.string()), std::runtime_error,
                           "Port is not defined in " + aSessionFileWithError.string());
      EXPECT_EQ(-1, result.port);
    }

    {
      myJson["port"] = 815;
      std::ofstream o(aSessionFileWithError.string());
      o << std::setw(4) << myJson << std::endl;

      EXPECT_THROW_MESSAGE(result = sManager.get_session(aSessionFileWithError.string()), std::runtime_error,
                           "Version is not defined in " + aSessionFileWithError.string());
      EXPECT_EQ(-1, result.port);
    }

    {
      myJson["version"] = "4711";
      std::ofstream o(aSessionFileWithError.string());
      o << std::setw(4) << myJson << std::endl;

      EXPECT_THROW_MESSAGE(result = sManager.get_session(aSessionFileWithError.string()), std::runtime_error,
                           "Key is not defined in " + aSessionFileWithError.string());
      EXPECT_EQ(-1, result.port);
    }

    {
      myJson["key"] = "hole";
      std::ofstream o(aSessionFileWithError.string());
      o << std::setw(4) << myJson << std::endl;

      EXPECT_THROW_MESSAGE(result = sManager.get_session(aSessionFileWithError.string()), std::runtime_error,
                           "Version of the session: 4711 did not match with DFIIBRIDGE version: 0.4.0");
      EXPECT_EQ(-1, result.port);
    }
  }
}

TEST_F(CoreSessionManagerTests, GetSession)
{
  CoreSessionManager sManager;

  {
    EXPECT_NO_THROW(sManager.write_as_json(dummySession));

    Session aSession;
    const auto aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_13.json";
    EXPECT_NO_THROW(aSession = sManager.get_session(aSessionFile.string(), false));
    EXPECT_EQ(dummySession, aSession);

    // the dummy session isn't reachable!
    EXPECT_THROW(sManager.get_session(aSessionFile.string(), true), std::runtime_error);
  }
}


TEST_F(CoreSessionManagerTests, Contains)
{
  CoreSessionManager sManager;

  {
    EXPECT_FALSE(sManager.contains(dummySession));
    EXPECT_FALSE(sManager.contains("", 4711));
  }

  {
    EXPECT_NO_THROW(sManager.write_as_json(dummySession));

    EXPECT_TRUE(sManager.contains(dummySession));
    EXPECT_FALSE(sManager.contains("", 4711));
  }
}

TEST_F(CoreSessionManagerTests, DeleteSessionFile)
{
  CoreSessionManager sManager;

  {
    bool retValue = true;

    EXPECT_NO_THROW(retValue = sManager.delete_session_file("Infineon", 718));
    EXPECT_FALSE(retValue);
    EXPECT_NO_THROW(retValue = sManager.delete_session_file(dummySession));
    EXPECT_FALSE(retValue);
    EXPECT_NO_THROW(sManager.delete_session_files(SessionVector({dummySession})));

  }

  {
    // save the dummy session and try to delete the session again
    bool retValue = true;
    const auto aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_13.json";

    EXPECT_NO_THROW(sManager.write_as_json(dummySession));

    EXPECT_TRUE(fs::exists(aSessionFile));
    EXPECT_NO_THROW(retValue = sManager.delete_session_file(dummySession));
    EXPECT_TRUE(retValue);

    // the session must be removed
    EXPECT_NO_THROW(!fs::exists(aSessionFile));
  }

  {
    // change and save the dummy session so that an other session file can be writen
    dummySession.port = 14;
    const auto aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_14.json";
    EXPECT_NO_THROW(sManager.write_as_json(dummySession));

    EXPECT_TRUE(fs::exists(aSessionFile));
    bool retValue = true;
    EXPECT_NO_THROW(retValue = sManager.delete_session_files(SessionVector({dummySession})));
    EXPECT_TRUE(retValue);

    // the session must be removed
    EXPECT_NO_THROW(!fs::exists(aSessionFile));
  }
}

TEST_F(CoreSessionManagerTests, PingSession)
{
  CoreSessionManager sManager;

  {
    bool retValue = true;

    // the dummy session is not reachable now
    EXPECT_NO_THROW(retValue = sManager.ping_session(dummySession));
    EXPECT_FALSE(retValue);
  }

  // create a server which is used for the ping
  ChannelServer aServer;
  aServer.bind_free_port();

  bool retValue = true;

  {
    Session aSession(aServer.get_hostname(), aServer.get_port(), "myKey");

    EXPECT_NO_THROW(sManager.write_as_json(aSession));
    EXPECT_NO_THROW(retValue = sManager.ping_session(aSession));
    EXPECT_TRUE(retValue);
  }

  {
    Session aSession(aServer.get_hostname(), aServer.get_port(), "myKey");

    EXPECT_NO_THROW(sManager.write_as_json(aSession));
    EXPECT_NO_THROW(retValue = sManager.ping_session(aServer.get_hostname(), aServer.get_port()));
    EXPECT_TRUE(retValue);
  }
}

TEST_F(CoreSessionManagerTests, FindSessions)
{
  CoreSessionManager sManager;

  SessionVector results;

  EXPECT_NO_THROW(results = sManager.find_sessions());
  EXPECT_TRUE(results.empty());

  EXPECT_NO_THROW(results = sManager.find_sessions(UserDataMap()));
  EXPECT_TRUE(results.empty());

   const auto aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_13.json";
   EXPECT_NO_THROW(sManager.write_as_json(dummySession));

  {
    EXPECT_TRUE(results.empty());
  }

  {
    // let's create 2 different session files
    auto aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_13.json";
    dummySession.userdata = UserDataMap({{"akey", "val_a"}, {"bkey", "val_b"}});
    EXPECT_NO_THROW(sManager.write_as_json(dummySession));

    auto dupSession = dummySession;
    dupSession.port = 14;
    dupSession.userdata = UserDataMap({{"key1", "value1"}, {"key2", "value2"}});

    aSessionFile = userHomePath / ".dfiiBridge" / "Dummy_14.json";
    EXPECT_NO_THROW(sManager.write_as_json(dupSession));

    EXPECT_NO_THROW(results = sManager.find_sessions());
    EXPECT_EQ(size_t(2), results.size());
    EXPECT_NE(std::find(begin(results), end(results), dummySession), results.end());

    EXPECT_NO_THROW(results = sManager.find_sessions(UserDataMap()));
    EXPECT_EQ(size_t(2), results.size());
    EXPECT_NE(std::find(begin(results), end(results), dupSession), results.end());

    // let's try to limit the search criteria to one of these sessions
    auto search_crit = UserDataMap({{"key2", "value2"}});
    EXPECT_NO_THROW(results = sManager.find_sessions(search_crit));
    EXPECT_EQ(size_t(1), results.size());
    EXPECT_NE(std::find(begin(results), end(results), dupSession), results.end());

    // we are searching for a different value for "key2" and
    // we expect that we can't find any session
    search_crit = UserDataMap({{"key2", "Value2"}});
    EXPECT_NO_THROW(results = sManager.find_sessions(search_crit));
    EXPECT_TRUE(results.empty());
  }
}