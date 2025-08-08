#ifndef _GATEWAYSERVER_H_
#define _GATEWAYSERVER_H_

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <iostream>
#include <string>
#include <thread>
#include <memory>
#include <map>
#include <mutex>

// 前向声明 LobbyServerConnection 类
class LobbyServerConnection;

// 使用 websocketpp 的命名空间
typedef websocketpp::server<websocketpp::config::asio> WebServer;

struct connection_hdl_compare
{       
    bool operator()(const websocketpp::connection_hdl& lhs, const websocketpp::connection_hdl& rhs) const
    {   
        // 将 hdl 转换为 std::shared_ptr 并比较底层指针地址
        return lhs.lock().get() < rhs.lock().get();
    }   
};

// 服务器类
class GatewayServer {
    public:
        // 获取单例实例
        static GatewayServer& getInstance();

        // 删除复制构造和赋值操作符
        GatewayServer(const GatewayServer&) = delete;
        GatewayServer& operator=(const GatewayServer&) = delete;

        // 运行服务器
        void run(uint16_t port);
        void stop();
        //向特定客户端发送消息
        void sendMessageToClient(const std::string& sessionId, const std::string& message);

        void sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message);

        std::string getSessionIdByHandle(const websocketpp::connection_hdl hdl);

        void updateSessionHeartBeat(const std::string& sessionId);

        void deleteSessionHeartBeat(const std::string& sessionId);

        void checkHeartbeat();

        void connectToLobbyServer(const std::string& lobbyServerAddress);

    private:
        GatewayServer();
        ~GatewayServer();

        // 连接打开处理函数
        void onClientConnect(websocketpp::connection_hdl hdl);
        // 消息处理函数
        void onClientMessage(websocketpp::connection_hdl hdl, WebServer::message_ptr msg);

        // 连接关闭处理函数
        void onClientDisconnect(websocketpp::connection_hdl hdl);

        std::string generateID();

        void removeHdlBySession(const std::string& sessionId);

        WebServer ws_server;
        std::map<websocketpp::connection_hdl, std::string, connection_hdl_compare> connections;
        //客户端链接心跳管理器
        std::map<std::string, int64_t> lastHeartbeat;

        std::mutex connections_mutex;

        // Lobby 服务器连接
        std::shared_ptr<LobbyServerConnection> lobbyConnection;
        // Lobby 服务器地址
        std::string lobbyAddress;

        //客户端链接数
        uint32_t client_count;
};

#endif //_GATEWAYSERVER_H_
