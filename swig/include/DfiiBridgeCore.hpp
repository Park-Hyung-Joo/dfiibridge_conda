#pragma once

#include "LoggingCallback.hpp"
#include "CoreSessionManager.hpp"

/**
 * Abstract base class for DfiiBridge servers and clients.
   The class contains functions to register and unregister a logging callback instance and
   serval functions to log a string message for different levels like logInfo, logError e.g.

 **/
class DfiiBridgeCore
{

protected:

    /**
     * @brief  the registered callback instances are stored in the list
     */
    LoggingCallbackList loggerCallbacks;

    /**
     * @brief The method logs for each registered callback instance the passed level and message.
     *        The callback is called, when the passed log level is higher than the current set level.
     *        An empty messge isn't logged.
     *
     * @param logLevel the log level
     * @param message the log message
     */
    void logMessage(const LogLevel logLevel, const std::string &message);

protected:
    CoreSessionManager session_manager;
protected:
    DfiiBridgeCore() = default;
    DfiiBridgeCore(const CoreSessionManager& csm);

    /**
     * @brief Log a message for different log levels (DEBUG, INFO; ERROR,..)
     *
     * @param message the string message
     */
    void logDebug(const std::string &message) { logMessage(LogLevel::DEBUG, message); }
    void logInfo(const std::string &message) { logMessage(LogLevel::INFO, message); }
    void logError(const std::string &message) { logMessage(LogLevel::ERROR, message); }
    void logWarning(const std::string &message) { logMessage(LogLevel::WARNING, message); }


public:
    virtual ~DfiiBridgeCore(){}; // to make the class abstract

    CoreSessionManager* get_session_manager();


    /**
     * @brief Register a new logging callback instance if the instance isn't stored in the list yet
     *
     * @param inst
     */
    void register_logging_function(LoggingCallback_t inst);


    /**
     * @brief Unregister a new logging callback instance if the instance is stored in the list
     *
     * @param inst
     */
    void unregister_logging_function(LoggingCallback_t inst);


};
