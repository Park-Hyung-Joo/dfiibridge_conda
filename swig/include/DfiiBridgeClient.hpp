#pragma once

#include <string>
#include <map>
#include <vector>
#include <thread>
#include <atomic>

#include "globals.hpp"
#include "RemoteCallback.hpp"
#include "ChannelServer.hpp"
#include "ChannelClient.hpp"
#include "CoreSessionManager.hpp"
#include "DfiiBridgeCore.hpp"

/**
 * Client class that can connect to one or multiple DfiiBridge servers
 */
class DfiiBridgeClient : public DfiiBridgeCore
{
private:
    Session origin_session;
    // End points to send an execution requests
    std::vector<ChannelClient*> client_channels;
public:
    DfiiBridgeClient();
    ~DfiiBridgeClient();

    void clear_endpoints();
    void connect_to_endpoints(const SessionVector& sessions);
    void connect_to_endpoint(const nlohmann::json& session);
    void connect_to_endpoint(const Session& session);

    void set_origin_session(const Session& server);
    const Session& get_origin_session() const;

    std::vector<Session> get_connected_sessions() const;

    ExecResultVector execute(
        const std::string& function_name,
        const ExecArgumentVector& args = {},
        bool request_reply = true,
        int timeout = -1);
};
