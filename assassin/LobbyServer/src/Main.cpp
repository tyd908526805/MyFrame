#include "World.h"
#include "Log.h"
#include "Config.h"
#include "WebSocketServer.h"
#include "HandlerManager.h"

int main(int argc, char* argv[])
{
    Config::getInstance().getServerConfig("config.ini");

    // 加载配置
    Config::getInstance().loadAllConfig();

    // 初始化协议处理器
    HandlerManager::getInstance().initHandlers();

    uint32_t port = Config::getInstance().getServerPort();
    if (port == 0)
    {
        LOG_ERROR("config server port is 0");
        return -1;
    }

    WebSocketServer& server = WebSocketServer::getInstance();
    World& world = World::getInstance();

    // 启动 WebSocketServer 的线程
    std::thread serverThread([&server, port]() {
            server.run(port);
            });

    LOG_INFO("WebSocketServer is running. Listening on port %d.", port);
    LOG_DEBUG("World event loop is starting.");

    // 启动 World 的事件循环线程
    std::thread worldThread([&world]() {
            world.run();
            });

    // 等待所有线程结束
    if (serverThread.joinable()) {
        serverThread.join();
    }

    if (worldThread.joinable()) {
        worldThread.join();
    }

    LOG_DEBUG("GatewayServer and World have been shut down.");
    return 0;
}
