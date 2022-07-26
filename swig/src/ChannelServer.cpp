#include "ChannelServer.hpp"

ChannelServer::ChannelServer()
: Channel(ZMQ_REP)
{}

ChannelServer::~ChannelServer()
{
    close();
}

void ChannelServer::bind(const std::string& bind_address)
{
    socket.bind(bind_address);
    this->bind_address = bind_address;
}

void ChannelServer::bind_free_port()
{
    std::string conn_str = "tcp://*:*";

    std::string address_buf(1024, ' '); // make this sufficiently large, 
                                        // otherwise an error will be thrown because of invalid argument.
    socket.bind(conn_str);
    
    auto size = socket.get(zmq::sockopt::last_endpoint, zmq::buffer(address_buf));
    address_buf.resize(size);

    bind_address = address_buf;
}

int ChannelServer::get_port()
{
    return parse_port_from_address(bind_address);
}