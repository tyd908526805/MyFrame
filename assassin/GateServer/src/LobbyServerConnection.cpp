// LobbyServerConnection.cpp

#include "LobbyServerConnection.h"
#include "Log.h"

#include <websocketpp/config/asio_client.hpp>
#include <websocketpp/client.hpp>

#include <functional>
#include <thread>

// 使用 websocketpp 的客户端类型
typedef websocketpp::client<websocketpp::config::asio_client> WebSocketClientType;

// 构造函数
LobbyServerConnection::LobbyServerConnection(const std::string& uri) : m_uri(uri), m_client(), m_hdl() {
    m_client.init_asio();

    // 设置事件处理器
    m_client.set_message_handler(std::bind(&LobbyServerConnection::onMessage, this, std::placeholders::_1, std::placeholders::_2));
    m_client.set_open_handler(std::bind(&LobbyServerConnection::onOpen, this, std::placeholders::_1));
    m_client.set_fail_handler(std::bind(&LobbyServerConnection::onFail, this, std::placeholders::_1));
}

// 连接到 Lobby 服务器
void LobbyServerConnection::connect()
{
    websocketpp::lib::error_code ec;
    WebSocketClientType::connection_ptr con = m_client.get_connection(m_uri, ec);
    if (ec) {
        LOG_ERROR("LobbyServerConnection failed to get connection: %s", ec.message().c_str());
        throw std::runtime_error(ec.message());
    }

    m_hdl = con->get_handle();
    m_client.connect(con);

    // 在一个新线程中运行 Asio io_service
    m_thread = std::thread(&WebSocketClientType::run, &m_client);
}

// 发送消息到 Lobby 服务器
void LobbyServerConnection::sendMessage(const std::string& message)
{
    websocketpp::lib::error_code ec;
    m_client.send(m_hdl, message, websocketpp::frame::opcode::binary, ec);
    if (ec) {
        LOG_ERROR("LobbyServerConnection send failed: %s", ec.message().c_str());
    } else {
        LOG_INFO("Sent message to LobbyServer %s: size=%zu bytes", m_uri.c_str(), message.size());
    }
}

// 设置消息回调
void LobbyServerConnection::setMessageCallback(std::function<void(const std::string&)> cb)
{
    m_messageCallback = cb;
}

// 处理收到的消息
void LobbyServerConnection::onMessage(connection_hdl hdl, WebSocketClientType::message_ptr msg)
{
    if (m_messageCallback) {
        m_messageCallback(msg->get_payload());
    }
}

// 处理连接打开事件
void LobbyServerConnection::onOpen(connection_hdl hdl)
{
    LOG_INFO("LobbyServerConnection connected to %s", m_uri.c_str());
}

// 处理连接失败事件
void LobbyServerConnection::onFail(connection_hdl hdl)
{
    WebSocketClientType::connection_ptr con = m_client.get_con_from_hdl(hdl);
    LOG_ERROR("LobbyServerConnection failed to connect to %s: %s", m_uri.c_str(), con->get_ec().message().c_str());
}

// 析构函数，关闭连接并清理资源
LobbyServerConnection::~LobbyServerConnection()
{
    websocketpp::lib::error_code ec;
    m_client.close(m_hdl, websocketpp::close::status::going_away, "", ec);
    if (ec) {
        LOG_ERROR("LobbyServerConnection failed to close: %s", ec.message().c_str());
    }

    if (m_thread.joinable()) {
        m_thread.join();
    }

    LOG_INFO("LobbyServerConnection to %s has been destroyed.", m_uri.c_str());
}
