#include <iostream>
#include <DfiiBridgeClient.hpp>
#include <DfiiBridgeServer.hpp>
#include <RemoteCallback.hpp>
#include <Session.hpp>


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
        return args[0] + ws->execute("echo", {"pong"})[0];
    }
};


int main()
{
    std::cout << "Minimal compilation test" << std::endl;

    std::string answer;
    DfiiBridgeServer target_server;
    DfiiBridgeServer origin_server;

    EchoCallBack echoCallback;
    PingPongCallBack pingPongCallback;
    target_server.register_function("echo", &echoCallback);
    origin_server.register_function("echo", &echoCallback);
    target_server.register_function("ping_pong", &pingPongCallback);
    origin_server.register_function("ping_pong", &pingPongCallback);

    target_server.listen_async();
    origin_server.listen_async();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    DfiiBridgeClient aClient;

    aClient.set_origin_session(origin_server.get_session());
    aClient.connect_to_endpoint(target_server.get_session());

    auto ret = aClient.execute("ping_pong", {"ping"});
    answer = ret[0];
    std::cout << "Answer: " << answer << std::endl;

    // Try it a second time to be sure
    ret = aClient.execute("ping_pong", {"ping"});
    answer = ret[0];
    std::cout << "Answer: " << answer << std::endl;

    return 0;
}