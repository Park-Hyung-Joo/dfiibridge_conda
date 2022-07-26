#pragma once

#include <zmq.hpp>
#include <string>

class Channel
{
protected:
    zmq::context_t zmq_context;
    zmq::socket_t socket;

protected:
    Channel(int socktype);
    int parse_port_from_address(const std::string& address);
    zmq::socket_t create_socket(int socktype);

public:
    void close();
    virtual void send_string(const char* data, zmq::send_flags flags = zmq::send_flags::none);
    virtual std::string recv_string(int timeout = -1, zmq::recv_flags flags = zmq::recv_flags::none);
    virtual ~Channel(){};

    std::string get_hostname();
    int get_port();
};
