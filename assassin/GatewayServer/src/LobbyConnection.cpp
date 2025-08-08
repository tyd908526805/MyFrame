#include "LobbyConnection.h"
#include "Log.h"

#include <websocketpp/config/asio_client.hpp>
#include <websocketpp/client.hpp>

#include <functional>
#include <thread>

// 构造函数
LobbyConnection::LobbyConnection(const std::string& uri) : m_uri(uri), m_client(), m_hdl()
{
    m_client.init_asio();

    //设置日志级别（根据需要调整）
    m_client.clear_access_channels(websocketpp::log::alevel::all);
    m_client.clear_error_channels(websocketpp::log::elevel::all);

    // 设置事件处理器
    m_client.set_message_handler(std::bind(&LobbyConnection::onMessage, this, std::placeholders::_1, std::placeholders::_2));
    m_client.set_open_handler(std::bind(&LobbyConnection::onConnect, this, std::placeholders::_1));
    m_client.set_fail_handler(std::bind(&LobbyConnection::onFail, this, std::placeholders::_1));
    m_client.set_close_handler(std::bind(&LobbyConnection::onClose, this, std::placeholders::_1));
}

// 连接到 Lobby 服务器
void LobbyConnection::connect()
{
    websocketpp::lib::error_code ec;
    WebClient::connection_ptr con = m_client.get_connection(m_uri, ec);
    if (ec)
    {
        LOG_ERROR("LobbyServerConnection failed to get connection: %s", ec.message().c_str());
        throw std::runtime_error(ec.message());
    }

    m_hdl = con->get_handle();
    m_client.connect(con);

    // 在一个新线程中运行 Asio io_service
    m_thread = std::thread([this]() {
        try {
            m_client.run();
        } catch (const std::exception& e) {
            LOG_ERROR("LobbyServerConnection run exception: %s", e.what());
        }
    });
}

// 发送消息到 Lobby 服务器
void LobbyConnection::sendMessage(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    websocketpp::lib::error_code ec;
    m_client.send(m_hdl, message, websocketpp::frame::opcode::binary, ec);
    if (ec) {
        LOG_ERROR("LobbyServerConnection send failed: %s", ec.message().c_str());
    } else {
        //LOG_INFO("Sent message to LobbyServer %s: size=%zu bytes", m_uri.c_str(), message.size());
    }
}

// 设置消息回调
void LobbyConnection::setMessageCallback(std::function<void(const std::string&)> cb)
{
    m_messageCallback = cb;
}
// 设置连接状态回调
void LobbyConnection::setConnectCallback(std::function<void(bool)> cb)
{
    m_connectCallback = cb;
}

// 处理收到的消息
void LobbyConnection::onMessage(websocketpp::connection_hdl hdl, WebClient::message_ptr msg)
{
    if (m_messageCallback) {
        m_messageCallback(msg->get_payload());
    }
}

// 处理连接打开事件
void LobbyConnection::onConnect(websocketpp::connection_hdl hdl)
{
    LOG_INFO("LobbyServerConnection connected to %s", m_uri.c_str());
    m_hdl = hdl;

    if (m_connectCallback)
        m_connectCallback(true);
}

// 处理连接失败事件
void LobbyConnection::onFail(websocketpp::connection_hdl hdl)
{
    WebClient::connection_ptr con = m_client.get_con_from_hdl(hdl);
    LOG_ERROR("LobbyServerConnection failed to connect to %s: %s", m_uri.c_str(), con->get_ec().message().c_str());
    if (m_connectCallback)
        m_connectCallback(false);
}

// 处理连接关闭事件
void LobbyConnection::onClose(websocketpp::connection_hdl hdl)
{
    LOG_INFO("LobbyServerConnection closed connection to %s", m_uri.c_str());
    if (m_connectCallback)
        m_connectCallback(false);
}

void LobbyConnection::stop()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    websocketpp::lib::error_code ec;

    try {
        // 尝试获取连接指针以验证句柄是否有效
        auto con = m_client.get_con_from_hdl(m_hdl);
        if (con) {
            // 发送关闭帧
            m_client.close(m_hdl, websocketpp::close::status::going_away, "Client shutting down", ec);
            if (ec) {
                LOG_ERROR("LobbyServerConnection failed to close: %s", ec.message().c_str());
            } else {
                LOG_INFO("Sent close frame to LobbyServer %s", m_uri.c_str());
            }
        }
    } catch (const websocketpp::exception& e) {
        LOG_ERROR("Exception in LobbyServerConnection::stop(): %s", e.what());
    } catch (const std::exception& e) {
        LOG_ERROR("Standard exception in LobbyServerConnection::stop(): %s", e.what());
    } catch (...) {
        LOG_ERROR("Unknown exception in LobbyServerConnection::stop()");
    }

    // 停止 Asio io_service
    m_client.stop();

    // 等待线程结束
    if (m_thread.joinable()) {
        m_thread.join();
    }

    LOG_INFO("LobbyServerConnection to %s has been stopped.", m_uri.c_str());
}
        
// 析构函数，关闭连接并清理资源
LobbyConnection::~LobbyConnection()
{
    try {
        stop();
    } catch (const std::exception& e) {
        LOG_ERROR("Exception during LobbyServerConnection destruction: %s", e.what());
    }

    LOG_INFO("LobbyServerConnection to %s has been destroyed.", m_uri.c_str());
}
