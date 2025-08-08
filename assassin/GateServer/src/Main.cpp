// main.cpp

#include "GatewayServer.h"
#include "Log.h"

#include <csignal>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <atomic>

// 全局原子变量用于信号处理
std::atomic<bool> g_shouldStop(false);

// 信号处理函数
void signalHandler(int signal)
{
    if (signal == SIGINT || signal == SIGTERM) {
        LOG_INFO("Shutdown signal received.");
        g_shouldStop.store(true);
    }
}

int main(int argc, char* argv[])
{
    // 注册信号处理器以实现优雅关闭
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    LOG_INFO("Starting GatewayServer...");

    // 获取单例实例
    GatewayServer& server = GatewayServer::getInstance();

    // 定义 LobbyServer 地址和 GatewayServer 监听端口
    // 可以通过命令行参数或配置文件进行配置，这里为了简单起见，直接硬编码
    std::string lobbyServerAddress = "ws://127.0.0.1:6501"; // LobbyServer 地址
    uint16_t listenPort = 12345; // GatewayServer 监听端口

    // 连接到 LobbyServer
    std::thread lobbyThread([&server, &lobbyServerAddress]() {
        server.connectToLobbyServer(lobbyServerAddress);
    });

    // 启动 GatewayServer
    std::thread serverThread([&server, listenPort]() {
        server.run(listenPort);
    });

    LOG_INFO("GatewayServer is running. Listening on port %d.", listenPort);
    LOG_INFO("Connected to LobbyServer at %s.", lobbyServerAddress.c_str());
    LOG_INFO("Press Ctrl+C to shut down.");

    // 主线程等待关闭信号
    while (!g_shouldStop.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    LOG_INFO("Shutting down GatewayServer...");

    server.stop();

    // 等待线程结束
    if (serverThread.joinable()) {
        serverThread.join();
    }

    if (lobbyThread.joinable()) {
        lobbyThread.join();
    }

    LOG_INFO("GatewayServer has been shut down.");

    return 0;
}
