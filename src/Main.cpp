#include "World.h"
#include "Log.h"
#include "Config.h"
#include "WebSocketServer.h"
#include "HandlerManager.h"

int main()
{
    try {
        //读取服务器启动配置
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
        // 启动 WebSocket 服务器
        WebSocketServer::getInstance().run(port);
        
        // 启动事件管理器
        // 进入事件循环
        World::getInstance().run();

    } catch (const std::exception& e) {
        LOG_ERROR("Exception caught in main: %s", e.what());
    } catch (...) {
        LOG_ERROR("Unknown exception caught in main.");
    }

    LOG_INFO("Server shutting down.");
    return 0;
}
