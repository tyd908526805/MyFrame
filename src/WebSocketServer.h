#ifndef _WEBSOCKETSERVER_H_
#define _WEBSOCKETSERVER_H_

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <iostream>
#include <string>
#include <thread>
#include <memory>
#include <map>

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
        WebSocketServer();
        ~WebSocketServer();

        // 运行服务器
        void run(uint16_t port);

        //向特定客户端发送消息
        void sendMessageToClient(const std::string& client_id, const std::string& message);

        void sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message);

        std::string getClientIdByHandle(const websocketpp::connection_hdl hdl);

    private:
        // 连接打开处理函数
        void onOpen(websocketpp::connection_hdl hdl);

        // 消息处理函数
        void onMessage(websocketpp::connection_hdl hdl, server::message_ptr msg);

        // 连接关闭处理函数
        void onClose(websocketpp::connection_hdl hdl);

        std::string generateID();

        server ws_server;
        // 存储连接句柄和客户端ID的映射
        std::map<websocketpp::connection_hdl, std::string, connection_hdl_compare> connections;

        std::mutex connections_mutex;

        uint32_t client_count;

};

#endif //_WEBSOCKETSERVER_H_
