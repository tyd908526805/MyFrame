#ifndef LOBBY_SERVER_CONNECTION_H
#define LOBBY_SERVER_CONNECTION_H

#include <websocketpp/config/asio_client.hpp>
#include <websocketpp/client.hpp>

#include <string>
#include <functional>
#include <memory>
#include <thread>
#include <mutex>

// 使用 websocketpp 的客户端类型
typedef websocketpp::client<websocketpp::config::asio_client> WebClient;

class LobbyConnection : public std::enable_shared_from_this<LobbyConnection>
{
public:
    // 构造函数
    LobbyConnection(const std::string& uri);

    // 析构函数，关闭连接并清理资源
    ~LobbyConnection();

    // 连接到 Lobby 服务器
    void connect();

    // 发送消息到 Lobby 服务器
    void sendMessage(const std::string& message);

    // 设置消息回调
    void setMessageCallback(std::function<void(const std::string&)> cb);

    // 设置连接状态回调
    void setConnectCallback(std::function<void(bool)> cb);

    // 停止连接
    void stop();

private:
    std::string m_uri;
    WebClient m_client;
    websocketpp::connection_hdl m_hdl;
    std::thread m_thread;
    std::function<void(const std::string&)> m_messageCallback;
    std::function<void(bool)> m_connectCallback;
    std::mutex m_mutex;

    // 处理收到的消息
    void onMessage(websocketpp::connection_hdl hdl, WebClient::message_ptr msg);

    // 处理连接打开事件
    void onConnect(websocketpp::connection_hdl hdl);

    // 处理连接失败事件
    void onFail(websocketpp::connection_hdl hdl);

    // 处理连接关闭事件
    void onClose(websocketpp::connection_hdl hdl);
};

#endif // LOBBY_SERVER_CONNECTION_H
