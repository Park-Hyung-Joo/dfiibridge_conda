#pragma once

#include <string>

#include "Channel.hpp"
#include "Session.hpp"


class ChannelClient : public Channel
{
private:
    Session target_session;
public:
    std::string endpoint;  // tcp://127.0.0.1:9999
    bool connected;
public:
    ChannelClient();
    ChannelClient(const Session& session);
    ChannelClient(const nlohmann::json&);
    ChannelClient(const ChannelClient&) = delete;
    ChannelClient& operator=(const ChannelClient& rhs) = delete;
    ~ChannelClient();

    void connect();
    void connect(const std::string& conn_str, const int maxConnectionsAttempts = 3);
    void reconnect();

    std::string recv_string(int timeout = -1, zmq::recv_flags flags = zmq::recv_flags::none) override;
    void send_string(const char *data, zmq::send_flags flags = zmq::send_flags::none) override;

    void set_target_session(Session session);
    const Session& get_target_session() const;

    std::string get_target_hostname() const;
    int get_target_port() const ;
    std::string get_target_key() const ;
};
