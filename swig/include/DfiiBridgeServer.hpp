#pragma once

#include <atomic>
#include <map>
#include <string>
#include <thread>


#include "ChannelServer.hpp"
#include "Session.hpp"
#include "RemoteCallback.hpp"
#include "DfiiBridgeCore.hpp"

/**
 * Endpoint (Receiver/Server) of a dfiiBridge network
 * It listens for remote function calls.
 */
class DfiiBridgeServer : public DfiiBridgeCore
{
private:
    ChannelServer* channel;
    std::thread* thread;
    Session host_session;
    std::map<std::string, RemoteCallback*> known_functions;
    std::atomic<bool> listening; // thread safe flag
    bool bound;

private:
    void bind_free_port();

public:
    DfiiBridgeServer();
    DfiiBridgeServer(const UserDataMap& userdata);
    DfiiBridgeServer(const CoreSessionManager& csm,
                        const UserDataMap& userdata = {});

    ~DfiiBridgeServer();

    void stop();
    void listen(int timeout = -1);
    void listen_async();

    std::string gen_random_key(int len) const;
    std::string handle_one_request(const nlohmann::json& payload);
    void register_function(const std::string& name, RemoteCallback* func);

    const Session& get_session() const;
    std::string get_hostname() const;
    std::string get_session_file_path() const;
    int get_port() const;
};
