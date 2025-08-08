#include "WebSocketServer.h"
#include "Log.h"
#include "HandlerManager.h"
#include <chrono>
#include <cstdlib>

#define HEARTBEAT_TIMEOUT 30

WebSocketServer& WebSocketServer::getInstance()
{
    static WebSocketServer instance;
    return instance;
}

WebSocketServer::WebSocketServer() : client_count(0)
{
    GOOGLE_PROTOBUF_VERIFY_VERSION;

    // 初始化服务器
    ws_server.init_asio();
    // 允许端口重绑
    ws_server.set_reuse_addr(true);

    // 设置日志级别（根据需要调整）
    ws_server.clear_access_channels(websocketpp::log::alevel::all);
    ws_server.clear_error_channels(websocketpp::log::elevel::all);

    // 注册消息处理回调
    ws_server.set_open_handler(bind(&WebSocketServer::onOpen, this, std::placeholders::_1));
    ws_server.set_message_handler(bind(&WebSocketServer::onMessage, this, std::placeholders::_1, std::placeholders::_2));
    ws_server.set_close_handler(bind(&WebSocketServer::onClose, this, std::placeholders::_1));
}

WebSocketServer::~WebSocketServer()
{
    google::protobuf::ShutdownProtobufLibrary();
    try {
        // 停止监听端口
        ws_server.stop_listening();
        // 停止 WebSocket 服务
        ws_server.stop();
        LOG_INFO("WebSocketServer stopped and cleaned up.");
    } catch (const std::exception& e) {
        LOG_ERROR("Exception during WebSocketServer destruction: %s", e.what());
    }
}

// 运行服务器
void WebSocketServer::run(uint16_t port)
{
    // 监听端口
    ws_server.listen(port);

    // 开始接受连接
    ws_server.start_accept();

    LOG_INFO("WebSocket server is running on port %d ...", port);

    // 运行服务器
    ws_server.run();
}

void WebSocketServer::onOpen(websocketpp::connection_hdl hdl)
{
    std::string sessionId = generateID();

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        connections[hdl] = sessionId;
    }

    updateSessionHeartBeat(sessionId);
    gatewaySessionId = sessionId;

    LOG_INFO("Client connected: %s", sessionId.c_str());
}

void WebSocketServer::onClose(websocketpp::connection_hdl hdl)
{
    std::string sessionId;

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        auto it = connections.find(hdl);
        if (it != connections.end())
        {
            sessionId = it->second;
            connections.erase(it);
        }
    }

    deleteSessionHeartBeat(sessionId);
    gatewaySessionId = "";

    LOG_INFO("Client disconnected: %s", sessionId.c_str());
}

// 消息处理函数
void WebSocketServer::onMessage(websocketpp::connection_hdl hdl, WebServer::message_ptr msg)
{
    // 确保是二进制消息
    if (msg->get_opcode() != websocketpp::frame::opcode::binary)
    {
        LOG_ERROR("Received non-binary message. Ignored.");
        return;
    }

    const std::string sessionId = getSessionIdByHandle(hdl);
    if (sessionId.empty())
    {
        LOG_ERROR("sessionId is NULL!");
        return;
    }

    // 反序列化 Protobuf 请求消息
    server::Server2Server_CommonMessage_Req gateReq;
    if (!gateReq.ParseFromString(msg->get_payload()))
    {
        LOG_ERROR("Failed to parse RequestMessage.");
        return;
    }

    LOG_INFO("Received data from client:%s", sessionId.c_str());


    HandlerManager::getInstance().handleMessage(gateReq.session_id(), msg->get_payload());
}

void WebSocketServer::sendMessageToClient(const std::string& sessionId, MessageType type, ErrorType error, const std::string& message)
{
    websocketpp::connection_hdl target_hdl;

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        for (const auto& pair : connections)
        {
            if (pair.second == gatewaySessionId)
            {
                target_hdl = pair.first;
                break;
            }
        }
    }

    server::Server2Server_CommonMessage_Res lobbyRes;
    lobbyRes.set_error(error);
    lobbyRes.set_session_id(sessionId);
    lobbyRes.set_type(type);
    lobbyRes.set_data(message);

    std::string result;
    lobbyRes.SerializeToString(&result);

    if (target_hdl.lock())
    {
        sendMessageByHandle(target_hdl, result);
    } 
    else
    {
        LOG_ERROR("Connection handle for client %s is no longer valid.", sessionId.c_str());
    }
}

void WebSocketServer::sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message) {
    try {
        ws_server.send(hdl, message, websocketpp::frame::opcode::binary);
    } catch (const websocketpp::exception& ex) {
        LOG_ERROR("send message error:%s", ex.what());
    }
}

std::string WebSocketServer::getSessionIdByHandle(const websocketpp::connection_hdl hdl)
{
    std::lock_guard<std::mutex> lock(connections_mutex);
    if (connections.find(hdl) != connections.end())
        return connections[hdl];
    else
        return "";
}

void WebSocketServer::updateGatewaySessionHeartBeat()
{
    if (gatewaySessionId.empty())
        return;
    lastHeartbeat[gatewaySessionId] = std::chrono::duration_cast<std::chrono::seconds>(
                             std::chrono::system_clock::now().time_since_epoch())
                             .count();
}

void WebSocketServer::updateSessionHeartBeat(const std::string &sessionId)
{
    lastHeartbeat[sessionId] = std::chrono::duration_cast<std::chrono::seconds>(
                             std::chrono::system_clock::now().time_since_epoch())
                             .count();
}

void WebSocketServer::deleteSessionHeartBeat(const std::string &sessionId)
{
    std::lock_guard<std::mutex> lock(connections_mutex);
    if (lastHeartbeat.find(sessionId) == lastHeartbeat.end())
    {
        LOG_WARN("clientid:%s delete heart beat warning", sessionId.c_str());
        return;
    }
    else
    {
        lastHeartbeat.erase(sessionId);
    }
}

void WebSocketServer::checkHeartbeat()
{
    int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
                      std::chrono::system_clock::now().time_since_epoch())
                      .count();

    std::lock_guard<std::mutex> lock(connections_mutex);
    for (auto iter = lastHeartbeat.begin(); iter != lastHeartbeat.end();) {
        if (now - iter->second > HEARTBEAT_TIMEOUT) 
        {
            LOG_WARN("Connection timeout: %s", iter->first.c_str());
            // 移除超时的连接
            removeHdlBySession(iter->first);
            iter = lastHeartbeat.erase(iter);
        }
        else
        {
            ++iter;
        }
    }
}

std::string WebSocketServer::generateID()
{
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

    client_count += 1;
    srand(static_cast<unsigned int>(time(NULL)));
    int randomNum = rand() % 1000;

    std::ostringstream oss;
    oss << std::hex << ms << client_count << randomNum;

    return oss.str();
}

void WebSocketServer::removeHdlBySession(const std::string& sessionId)
{
    for (auto iter = connections.begin(); iter != connections.end(); ++iter)
    {
        if (iter->second != sessionId)
            continue;
        connections.erase(iter);
        break;
    }
}

