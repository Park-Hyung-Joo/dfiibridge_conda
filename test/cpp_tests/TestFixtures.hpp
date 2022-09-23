#pragma once
#include <iostream>
#include <filesystem>
#include <unistd.h>
#include <limits.h>

#include "DfiiBridgeClient.hpp"
#include "RemoteCallback.hpp"
#include "Session.hpp"

namespace fs = std::filesystem;

/**
 * @brief This class defines the test fixture for the unit tests.
 *        To have a clean and fresh environment for each test execution the class
 *        creates a new test base directory like '/tmp/fileadkEkw' and a new
 *        subdirectory 'home'. Theses directories are used to store and
 *        load session files during the test execution.
 *
 *        The new created directories are removed after the test execution.
 */

class DfiiBrigdeTestFixture : public ::testing::Test
{
  protected:
    std::string cCurrentHost;

    // value of enviroment variable "HOME"
    fs::path userHomePath;

    // a temporary directory with is the root directory for all files the tests will create
    fs::path tmpDirPath;

    // a defined dummy session
    Session dummySession;

  public:

    DfiiBrigdeTestFixture():
      tmpDirPath({fs::temp_directory_path() /= std::tmpnam(nullptr)}),
      dummySession("Dummy", 13, "noKey")
    {
        char hostname[HOST_NAME_MAX];
        int result = gethostname(hostname, HOST_NAME_MAX);
        if (result!=0)
        {
            // In Docker containern gethostname will fail -> we need a fallback solution
            if(const char* hostname_env = std::getenv("HOSTNAME"))
                cCurrentHost = hostname_env;
            else
                throw std::runtime_error("Could not retrieve hostname!");
        }else
            cCurrentHost = hostname;

        if (!fs::exists(tmpDirPath))
        {
           EXPECT_TRUE(fs::create_directory(tmpDirPath));
        }
    }

    ~DfiiBrigdeTestFixture()
    {
        if (fs::exists(tmpDirPath))
        {
            EXPECT_TRUE(fs::remove_all(tmpDirPath));
        }
    }

    /**
     * @brief Create a new subdirectory and assign its name to the "HOME" environment variable.
     *
     */
    void SetUp() override
    {
      auto tmpHomePath = tmpDirPath / "test_home";

      if (!fs::exists(tmpHomePath))
      {
        EXPECT_TRUE(fs::create_directory(tmpHomePath));

        setenv("HOME", tmpHomePath.string().c_str(), 1);
      }

      userHomePath = fs::path(std::getenv("HOME"));
    }
};


/**
 * @brief This class is a simple implementation of the RemoteCallback interface
 *
 */
class DoNothingCallBack : public RemoteCallback
{
    public:

    DoNothingCallBack() = default;

    /**
     * @brief The callback function increment the call counter and returns the string "Nothing to do"
     *        If execution arguments are passed in to the function, their values will be added to the
     *        returned string
     *
     */
    std::string callback(DfiiBridgeClient* ws, ExecArgumentVector args)
    {
        executionCounter++;

        std::string received_args;
        if (!args.empty())
        {
            received_args = " (";
            for (const auto arg :args)
            {
                received_args += arg + ",";
            }
            received_args.resize(received_args.size() - 1);
            received_args += ")";

        }
        return "Nothing to do" + received_args;
    }

    // count the number of function calls
    int executionCounter = 0;

};


/**
 * @brief Simple callback for an echo test
 */
class EchoCallBack : public RemoteCallback
{
    public:
    std::string callback(DfiiBridgeClient* ws, ExecArgumentVector args)
    {
        return args[0];
    }
};

/**
 * @brief Simple callback for a ping pong test
 */
class PingPongCallBack : public RemoteCallback
{
    public:
    std::string callback(DfiiBridgeClient* ws, ExecArgumentVector args)
    {
        EXPECT_TRUE(ws!=nullptr);
        return args[0] + ws->execute("echo", {"pong"})[0];
    }
};



#define EXPECT_THROW_MESSAGE( TRY_BLOCK, EXCEPTION_TYPE, MESSAGE )    \
try                                                                   \
{                                                                     \
    TRY_BLOCK ;                                                       \
    FAIL() << "exception '" << MESSAGE << "' not thrown at all!";     \
}                                                                     \
catch( const EXCEPTION_TYPE& e )                                      \
{                                                                     \
    EXPECT_EQ(MESSAGE, std::string(e.what()))                         \
        << " exception message is incorrect. Expected the following " \
           "message:\n\n"                                             \
        << MESSAGE << "\n";                                           \
}                                                                     \
catch( ... )                                                          \
{                                                                     \
    FAIL() << "exception '" << MESSAGE                                \
           << "' not thrown with expected type '" << #EXCEPTION_TYPE  \
           << "'!";                                                   \
}