#ifndef _WORLD_H_
#define _WORLD_H_

#include <event2/event.h>
#include <thread>
#include <csignal>
#include <chrono>

class World
{
    public:
        static World& getInstance();

        // 启动主循环
        void run();

        // 停止主循环
        void stop();

    private:
        World();
        ~World();
        World(const World&) = delete;
        World& operator=(const World&) = delete;

        // 定时器设置
        void setupTimers();

        // 1秒定时器回调
        static void oneSecondCallback(evutil_socket_t, short, void* arg);
            
        // 5秒定时器回调
        static void fiveSecondCallback(evutil_socket_t, short, void* arg);

        // 10秒定时器回调
        static void tenSecondCallback(evutil_socket_t, short, void* arg);

        // SIGINT 信号回调
        static void signalCallback(evutil_socket_t, short, void* arg);

        // 心跳检测逻辑
        void checkHeartbeat();

        // Libevent 的基础事件循环
        struct event_base* base;   
        // 标志是否正在运行
        bool isRunning;           
};

#endif //_WORLD_H_
