#pragma once

#include "Channel.hpp"

class ChannelServer : public Channel
{
public:
    std::string bind_address;
public:
    ChannelServer();
    ChannelServer(const ChannelServer&) = delete;
    ChannelServer& operator=(const ChannelServer& rhs) = delete;
    ~ChannelServer();

    void bind(const std::string& bind_address);
    void bind_free_port();

    int get_port();
};
