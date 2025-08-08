// LobbyServerConnection.h

#ifndef LOBBY_SERVER_CONNECTION_H
#define LOBBY_SERVER_CONNECTION_H

#include <string>
#include <functional>
#include <memory>
#include <thread>
#include <websocketpp/config/asio_client.hpp>
#include <websocketpp/client.hpp>

// 使用 websocketpp 的客户端类型
typedef websocketpp::client<websocketpp::config::asio_client> WebSocketClientType;
typedef websocketpp::connection_hdl connection_hdl;

class LobbyServerConnection : public std::enable_shared_from_this<LobbyServerConnection> {
public:
    // 构造函数
    LobbyServerConnection(const std::string& uri);

    // 连接到 Lobby 服务器
    void connect();

    // 发送消息到 Lobby 服务器
    void sendMessage(const std::string& message);

    // 设置消息回调
    void setMessageCallback(std::function<void(const std::string&)> cb);

    // 析构函数，关闭连接并清理资源
    ~LobbyServerConnection();

private:
    std::string m_uri;
    WebSocketClientType m_client;
    connection_hdl m_hdl;
    std::thread m_thread;
    std::function<void(const std::string&)> m_messageCallback;

    // 处理收到的消息
    void onMessage(connection_hdl hdl, WebSocketClientType::message_ptr msg);

    // 处理连接打开事件
    void onOpen(connection_hdl hdl);

    // 处理连接失败事件
    void onFail(connection_hdl hdl);
};

#endif // LOBBY_SERVER_CONNECTION_H
