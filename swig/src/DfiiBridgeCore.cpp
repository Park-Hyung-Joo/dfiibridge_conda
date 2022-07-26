#include <iostream>
#include <algorithm>
#include "DfiiBridgeCore.hpp"


DfiiBridgeCore::DfiiBridgeCore(const CoreSessionManager& csm): 
    session_manager(csm)
{

}

CoreSessionManager* DfiiBridgeCore::get_session_manager()
{
    return &this->session_manager;
}


void DfiiBridgeCore::register_logging_function(LoggingCallback_t inst)
{
    loggerCallbacks.insert(inst);
}

void DfiiBridgeCore::unregister_logging_function(LoggingCallback_t inst)
{
    const auto iter = std::find(begin(loggerCallbacks), end(loggerCallbacks), inst);
    if (iter != loggerCallbacks.end())
    {
       loggerCallbacks.erase(iter);
    }
}


void DfiiBridgeCore::logMessage(const LogLevel level, const std::string &message)
{
    if (!message.empty())
    {
        // the client decides what to do with the message and leog level
        for (const auto& cb : loggerCallbacks)
            cb->log(level, message);
    }
}