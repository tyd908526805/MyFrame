#ifndef _WEBSOCKETSERVER_H_
#define _WEBSOCKETSERVER_H_

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <iostream>
#include <string>
#include <thread>
#include <memory>
#include <map>
#include <mutex>

// 使用 websocketpp 的命名空间
typedef websocketpp::server<websocketpp::config::asio> server;

struct connection_hdl_compare 
{
    bool operator()(const websocketpp::connection_hdl& lhs, const websocketpp::connection_hdl& rhs) const 
    {
        // 将 hdl 转换为 std::shared_ptr 并比较底层指针地址
        return lhs.lock().get() < rhs.lock().get();
    }
};

// 服务器类
class WebSocketServer {
    public:
        // 获取单例实例
        static WebSocketServer& getInstance();

        // 删除复制构造和赋值操作符
        WebSocketServer(const WebSocketServer&) = delete;
        WebSocketServer& operator=(const WebSocketServer&) = delete;

        // 运行服务器
        void run(uint16_t port);
        //向特定客户端发送消息
        void sendMessageToClient(const std::string& sessionId, const std::string& message);
        
        void sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message);

        std::string getSessionIdByHandle(const websocketpp::connection_hdl hdl);

        void updateSessionHeartBeat(const std::string& sessionId);

        void deleteSessionHeartBeat(const std::string& sessionId);

        void checkHeartbeat();

        void setMessageCallback(std::function<void(const std::string&, const std::string&)> callback);
        void setCloseCallback(std::function<void(const std::string&)> callback);

    private:
        WebSocketServer();
        ~WebSocketServer();

        // 连接打开处理函数
        void onOpen(websocketpp::connection_hdl hdl);
        // 消息处理函数
        void onMessage(websocketpp::connection_hdl hdl, server::message_ptr msg);

        // 连接关闭处理函数
        void onClose(websocketpp::connection_hdl hdl);

        std::string generateID();

        void removeHdlBySession(const std::string& sessionId);

        server ws_server;
        std::map<websocketpp::connection_hdl, std::string, connection_hdl_compare> connections;
        //客户端链接心跳管理器
        std::map<std::string, int64_t> lastHeartbeat;

        std::mutex connections_mutex;

        //客户端链接数
        uint32_t client_count;

        std::function<void(const std::string&, const std::string&)> messageCallback;
        std::function<void(const std::string&)> closeCallback;
};

#endif //_WEBSOCKETSERVER_H_
