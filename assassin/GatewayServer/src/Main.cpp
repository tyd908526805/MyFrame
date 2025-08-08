#include "Config.h"
#include "WebSocketServer.h"
#include "World.h"
#include "Log.h"

#include <csignal>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>
#include <string>

int main(int argc, char* argv[])
{
    try {
        LOG_INFO("Starting GatewayServer and World...");
        Config::getInstance().getServerConfig("config.ini");

        WebSocketServer& server = WebSocketServer::getInstance();
        World& world = World::getInstance();

        std::vector<std::thread> lobbyThreads;
        std::set<std::string> lobbyAddress = Config::getInstance().getLobbyServerAddress();
        for (const auto& address : lobbyAddress)
        {
            lobbyThreads.emplace_back([&server, address]() {
                    server.connectLobbyServer(address);
                    });
        }

        uint16_t listenPort = Config::getInstance().getServerPort(); 

        // 启动 WebSocketServer 的线程
        std::thread serverThread([&server, listenPort]() {
                server.run(listenPort);
                });

        LOG_INFO("WebSocketServer is running. Listening on port %d.", listenPort);
        LOG_DEBUG("World event loop is starting.");

        // 启动 World 的事件循环线程
        std::thread worldThread([&world]() {
                world.run();
                });

        // 等待所有线程结束
        if (serverThread.joinable()) {
            serverThread.join();
        }

        for (auto& t : lobbyThreads)
        {
            if (t.joinable())
                t.join();
        }

        if (worldThread.joinable()) {
            worldThread.join();
        }

        LOG_DEBUG("GatewayServer and World have been shut down.");
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("Exception in main: %s", e.what());
        return EXIT_FAILURE;
    }
    catch (...)
    {
        LOG_ERROR("Unknown exception in main.");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
