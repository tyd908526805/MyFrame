#include "World.h"
#include "Log.h"
#include "WebSocketServer.h"

World::World() : base(nullptr), isRunning(false)
{
    // 初始化事件基础
    base = event_base_new();
    if (!base) 
    {
        LOG_ERROR("Failed to create event base.");
        throw std::runtime_error("Failed to initialize event base.");
    }

    // 设置定时器
    setupTimers();
}

World::~World()
{
    if (!base)
        return;
    event_base_free(base);
    base = nullptr;
}

// 单例获取方法
World& World::getInstance()
{
    static World instance;
    return instance;
}

// 启动主循环
void World::run()
{
    isRunning = true;
    LOG_DEBUG("World run");

    // 监听 SIGINT 信号
    struct event* signalEvent = evsignal_new(base, SIGINT, signalCallback, this);
    if (!signalEvent || event_add(signalEvent, nullptr) < 0)
    {
        LOG_ERROR("Failed to set up SIGINT handler.");
        if (signalEvent)
            event_free(signalEvent);
        return;
    }

    // 启动事件循环
    LOG_INFO("World event loop started.");
    event_base_dispatch(base);

    // 清理信号事件
    event_free(signalEvent);

    isRunning = false;
    LOG_INFO("World event loop stopped.");
}

// 停止主循环
void World::stop()
{
    if (isRunning && base)
    {
        event_base_loopbreak(base);
        LOG_INFO("World event loop break triggered.");
    }
}

// 定时器设置
void World::setupTimers()
{
    struct timeval oneSecondTimeout = {1, 0};
    struct timeval fiveSecondTimeout = {5, 0};
    struct timeval tenSecondTimeout = {10, 0};

    // 1秒定时器
    struct event* oneSecondEvent = event_new(base, -1, EV_PERSIST, oneSecondCallback, this);
    if (oneSecondEvent)
        event_add(oneSecondEvent, &oneSecondTimeout);

    // 5秒定时器
    struct event* fiveSecondEvent = event_new(base, -1, EV_PERSIST, fiveSecondCallback, this);
    if (fiveSecondEvent)
        event_add(fiveSecondEvent, &fiveSecondTimeout);

    // 10秒定时器
    struct event* tenSecondEvent = event_new(base, -1, EV_PERSIST, tenSecondCallback, this);
    if (tenSecondEvent)
        event_add(tenSecondEvent, &tenSecondTimeout);
}

// 1秒定时器回调
void World::oneSecondCallback(evutil_socket_t, short, void* arg)
{
    World* world = static_cast<World*>(arg);
    if (world)
    {
        LOG_DEBUG("1-second timer triggered.");
        // 这里可以实现每秒需要处理的逻辑
    }
}

// 5秒定时器回调
void World::fiveSecondCallback(evutil_socket_t, short, void* arg)
{
    World* world = static_cast<World*>(arg);
    if (world)
    {
        LOG_DEBUG("5-second timer triggered.");
        // 这里可以实现每5秒需要处理的逻辑，比如心跳检测
        WebSocketServer::getInstance().sendHeartBeatToLobby();
    }
}

// 10秒定时器回调
void World::tenSecondCallback(evutil_socket_t, short, void* arg)
{
    World* world = static_cast<World*>(arg);
    if (world)
    {
        LOG_DEBUG("10-second timer triggered.");
        // 这里可以实现每5秒需要处理的逻辑，比如心跳检测
        world->checkHeartbeat();
    }
}

// SIGINT 信号回调
void World::signalCallback(evutil_socket_t, short, void* arg)
{
    World* world = static_cast<World*>(arg);
    if (world)
    {
        LOG_DEBUG("SIGINT received. Stopping World event loop.");
        world->stop();
    }
}

// 心跳检测逻辑
void World::checkHeartbeat()
{
    // 这里实现心跳检测逻辑
    LOG_DEBUG("Checking client heartbeats...");
    WebSocketServer::getInstance().checkSessionHeartbeat();
    WebSocketServer::getInstance().checkLobbyHeartbeat();
}
