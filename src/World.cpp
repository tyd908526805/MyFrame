#include <iostream>
#include <thread>
#include <event.h>
#include "Config.h"
#include "Log.h"
#include "HandlerManager.h"
#include "PlayerManager.h"
#include "WebSocketServer.h"

// 定时器回调函数
void oneSecondCallback(evutil_socket_t fd, short events, void *arg)
{
    LOG_DEBUG("1 second timer triggered.");
}

void fiveSecondCallback(evutil_socket_t fd, short events, void *arg)
{
    LOG_DEBUG("5 second timer triggered.");
}

void sixtySecondCallback(evutil_socket_t fd, short events, void *arg)
{
    LOG_DEBUG("60 second timer triggered.");
}

int main() {
    // 设置日志等级
    Logger::getInstance().setLogLevel(INFO);

    //读取服务器启动配置
    Config::getInstance().getServerConfig("config.ini");

    //读取全部配置
    Config::getInstance().loadAllConfig();

    // 创建 WebSocket 服务器
    WebSocketServer server;
    
    // 将 WebSocketServer 实例传递给 HandlerManager
    HandlerManager::getInstance().setServerInstance(&server);

    // 初始化注册协议接口
    HandlerManager::getInstance().initHandle();

    // 创建 Libevent 事件基础
    struct event_base *base = event_base_new();
    if (!base)
    {
        std::cerr << "Failed to create event base!" << std::endl;
        return -1;
    }

    // 创建 1 秒定时器事件
    struct timeval oneSecondTimeout = {1, 0};
    struct event *oneSecondEvent = event_new(base, -1, EV_PERSIST, oneSecondCallback, nullptr);
    if (!oneSecondEvent || event_add(oneSecondEvent, &oneSecondTimeout) != 0)
    {
        LOG_ERROR("Failed to create or add 1 second timer event.");
    }

    // 创建 5 秒定时器事件
    struct timeval fiveSecondTimeout = {5, 0};
    struct event *fiveSecondEvent = event_new(base, -1, EV_PERSIST, fiveSecondCallback, nullptr);
    if (!fiveSecondEvent || event_add(fiveSecondEvent, &fiveSecondTimeout) != 0)
    {
        LOG_ERROR("Failed to create or add 5 second timer event.");
    }

    // 创建 60 秒定时器事件
    struct timeval sixtySecondTimeout = {60, 0};
    struct event *sixtySecondEvent = event_new(base, -1, EV_PERSIST, sixtySecondCallback, nullptr);
    if (!sixtySecondEvent || event_add(sixtySecondEvent, &sixtySecondTimeout) != 0)
    {
        LOG_ERROR("Failed to create or add 60 second timer event.");
    }

    // 创建 WebSocket 服务器
    std::thread serverThread([&]() {
            server.run(12345);
            });

    // 添加信号处理器（如 SIGINT）
    struct event *signalEvent = evsignal_new(base, SIGINT, [](evutil_socket_t, short, void *base) {
            struct event_base *ev_base = static_cast<event_base *>(base);
            event_base_loopbreak(ev_base);
            LOG_INFO("Received SIGINT, stopping...");
            }, base);

    if (signalEvent)
    {
        event_add(signalEvent, nullptr);
    }

    // 启动事件循环
    event_base_dispatch(base);

    // 清理资源
    event_free(oneSecondEvent);
    event_free(fiveSecondEvent);
    event_free(sixtySecondEvent);
    event_free(signalEvent);
    event_base_free(base);

    serverThread.join();

    return 0;
}
