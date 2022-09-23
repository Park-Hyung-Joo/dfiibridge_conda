#include <regex>
#include <unistd.h>
#include <zmq.hpp>
#include <iostream>

#include "globals.hpp"
#include "Channel.hpp"

//#define CHANNEL_LOGINFO(i) std::cout << "[INFO] CHANNEL-> " << i << std::endl;
#define CHANNEL_LOGINFO(i) if(0){}


Channel::Channel(int socktype)
{
    socket = create_socket(socktype);
}

/**
 * Parse the port number grom the bind adress. Bind adress is in
 * the format of tcp://0.0.0.0:00000
 */
int Channel::parse_port_from_address(const std::string& address)
{
    // parse the last 4 integer which is the port number.
    std::string s = address;
    std::regex rgx("(.*):(\\d+)");
    std::smatch matches;
    std::regex_search(s, matches, rgx);

    auto m = matches.end() - 1;
    return std::stoi(*m);
}

zmq::socket_t Channel::create_socket(int socktype)
{
    auto s = zmq::socket_t{zmq_context, socktype};
    s.set(zmq::sockopt::linger, 0);
    return s;
}

void Channel::close()
{
    socket.close();
}

void Channel::send_string(const char* data, zmq::send_flags flags)
{
    CHANNEL_LOGINFO("Sending data " + std::string(data));
    if(data == nullptr)
    {
        throw std::runtime_error("E: Client can't send a nullptr!");
    }

    const auto dataSize = strlen(data); // Assuming your char* is NULL-terminated
    zmq::message_t message(dataSize);
    std::memcpy ((void *) message.data(), data, dataSize);

    const auto res = socket.send(message, flags);

    if (res.value() != dataSize)
    {
        throw std::runtime_error("Client can't send all data, only " +std::to_string(res.value()) + "are send") ;
    }
    CHANNEL_LOGINFO("Sending data done");
}

std::string Channel::recv_string(int timeout, zmq::recv_flags flags)
{
    zmq::message_t message;
    if(timeout == -1) // infinite timeout, blocking
    {
        CHANNEL_LOGINFO("Starting blocking receiving...");
        const auto result = socket.recv(message, flags); // blocking
        if (!result)
        {
            throw std::runtime_error("Client can't receive data from server");
        }
        CHANNEL_LOGINFO("Has received a message..." + message.to_string());
        return message.to_string();
    }
    else
    {
        CHANNEL_LOGINFO("Starting polling based receiving with timeout: " << timeout << "(msec)");
        //  Process messages from both sockets
        zmq::pollitem_t items [] = {
            { socket, 0, ZMQ_POLLIN, 0 },
        };
        zmq::poll(&items[0], 1, std::chrono::milliseconds(timeout));

        if (items[0].revents & ZMQ_POLLIN)
        {
            const auto result = socket.recv(message, flags);
            if (!result)
            {
                throw std::runtime_error("Client can't receive all data in non-blocking mode");
            }
            CHANNEL_LOGINFO("Has received a message..." + message.to_string());
            return message.to_string();
        }
        else
        {
            CHANNEL_LOGINFO("Nothing received. Quitting...");
            throw std::runtime_error("Timeout error");
        }

    }
}

/**
 * Get Hostname of this machine by calling gethostname()
 */
std::string Channel::get_hostname()
{
    char hostname[DFIIBRIDGE_HOST_NAME_MAX];
    int result = gethostname(hostname, DFIIBRIDGE_HOST_NAME_MAX);
    if (result!=0)
    {
        // In Docker containern gethostname will fail -> we need a fallback solution
        if(const char* hostname_env = std::getenv("HOSTNAME"))
            return hostname_env;

        throw std::runtime_error("Could not retrieve hostname!");
    }

    return hostname;
}

int Channel::get_port()
{
    return 0;
}
