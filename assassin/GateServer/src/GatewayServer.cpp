#include "GatewayServer.h"
#include "LobbyServerConnection.h"
#include "Log.h"

#include "../proto/common.pb.h"
#include "../proto/client.pb.h"
#include "../proto/server.pb.h"

#include <websocketpp/config/asio.hpp>
#include <websocketpp/server.hpp>

#include <functional>
#include <thread>

GatewayServer& GatewayServer::getInstance()
{
    static GatewayServer instance;
    return instance;
}

GatewayServer::GatewayServer()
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
    ws_server.set_open_handler(bind(&GatewayServer::onClientConnect, this, std::placeholders::_1));
    ws_server.set_message_handler(bind(&GatewayServer::onClientMessage, this, std::placeholders::_1, std::placeholders::_2));
    ws_server.set_close_handler(bind(&GatewayServer::onClientDisconnect, this, std::placeholders::_1));
}

GatewayServer::~GatewayServer()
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

// 启动服务器并监听指定端口
void GatewayServer::run(uint16_t port)
{
    // 监听端口
    ws_server.listen(port);

    // 开始接受连接
    ws_server.start_accept();

    LOG_INFO("WebSocket server is running on port %d ...", port);

    // 运行服务器
    ws_server.run();
}

void GatewayServer::stop()
{
    try {
        LOG_INFO("Stopping WebSocket server...");

        // 关闭所有活跃的连接
        {
            std::lock_guard<std::mutex> lock(connections_mutex);
            for (auto it = connections.begin(); it != connections.end(); ++it)
            {
                if (it->first.lock()) {
                    ws_server.close(it->first, websocketpp::close::status::going_away, "Server shutting down");
                }
            }
        }

        // 停止监听新连接
        ws_server.stop_listening();

        // 停止 WebSocket 服务器，运行循环将退出
        ws_server.stop();

        LOG_INFO("WebSocket server stopped.");
    }
    catch (const websocketpp::exception& e) {
        LOG_ERROR("Exception during WebSocket server stop: %s", e.what());
    }
    catch (const std::exception& e) {
        LOG_ERROR("Standard exception during WebSocket server stop: %s", e.what());
    }
    catch (...) {
        LOG_ERROR("Unknown exception during WebSocket server stop.");
    }
}

// 处理新的客户端连接
void GatewayServer::onClientConnect(connection_hdl hdl)
{
    LOG_INFO("Client connected.");
    // 此时尚未分配 session_id，等待客户端发送登录请求
}

// 处理客户端断开连接
void GatewayServer::onClientDisconnect(connection_hdl hdl)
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

    LOG_INFO("Client disconnected: %s", sessionId.c_str());
}

// 处理来自客户端的消息
void GatewayServer::onClientMessage(websocketpp::connection_hdl hdl, WebServer::message_ptr msg)
{
    LOG_INFO("Received message from client: size=%zu bytes", msg->get_payload().size());

    // 解析为 Client2Server_CommonMessage_Req
    client::Client2Server_CommonMessage_Req req; 
    if (!req.ParseFromString(msg->get_payload()))
    {
        LOG_ERROR("Failed to parse Client2Server_CommonMessage_Req");
        return;
    }

    MessageType msgType = req.type();

    if (msgType == CLIENT2SERVER_PLAYERLOGIN_REQ)
    {
        //登录
        std::string sessionId = generateID();
        connections[hdl] = sessionId;

        updateSessionHeartBeat(sessionId);
    }
    else
    {
        //其他请求
        std::string sessionId = getSessionIdByHandle(hdl);
        if (lobbyConnection)
        {
            server::Gateway2Lobby_CommonMessage_Req lobbyReq; 
            lobbyReq.set_session_id(sessionId);
            lobbyReq.set_type(req.type());
            lobbyReq.set_data(req.data());

            std::string message;
            lobbyReq.SerializeToString(&message);

            LOG_INFO("MessageType: %d, SessionId:%s", msgType, getSessionIdByHandle(hdl).c_str());

            lobbyConnection->sendMessage(message);

            LOG_INFO("Route message to LobbyServer for session %s: size=%zu bytes", sessionId.c_str(), message.size());
        }
        else
        {
            client::Server2Client_CommonMessage_Res clientRes;
            clientRes.set_error(ERROR_SYSTEM);
            clientRes.set_type(req.type());

            std::string message;
            clientRes.SerializeToString(&message);

            sendMessageToClient(sessionId, message);

            LOG_ERROR("LobbyServer connection not established. Cannot forward message.");
        }
    }
}

// 连接到 Lobby 服务器
void GatewayServer::connectToLobbyServer(const std::string& lobbyServerAddress)
{
    lobbyAddress = lobbyServerAddress;

    try {
        lobbyConnection = std::make_shared<LobbyServerConnection>(lobbyAddress);
        lobbyConnection->setMessageCallback([this](const std::string& message) {


            server::Lobby2Gateway_CommonMessage_Res lobbyRes; 
            if (!lobbyRes.ParseFromString(message))
            {
                LOG_ERROR("Failed to parse Lobby2Gateway_CommonMessage_Res from LobbyServer");
                return;
            }

            LOG_INFO("Lobby server response: error=%d, session_id=%s", lobbyRes.error(), lobbyRes.session_id().c_str());

            client::Server2Client_CommonMessage_Res clientRes;
            clientRes.set_error(lobbyRes.error());
            clientRes.set_type(lobbyRes.type());
            clientRes.set_data(lobbyRes.data());

            std::string resultMessage;
            clientRes.SerializeToString(&resultMessage);
            // 发送结果给客户端
            sendMessageToClient(lobbyRes.session_id(), resultMessage);
        });
        lobbyConnection->connect();

        LOG_INFO("Connected to Lobby server at %s", lobbyAddress.c_str());
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to connect to Lobby server at %s: %s", lobbyAddress.c_str(), e.what());
    }
}

// 发送消息给指定的客户端
void GatewayServer::sendMessageToClient(const std::string& sessionId, const std::string& message)
{
    websocketpp::connection_hdl target_hdl;

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        for (const auto& pair : connections)
        {
            if (pair.second == sessionId)
            {
                target_hdl = pair.first;
                break;
            }
        }
    }

    if (target_hdl.lock())
    {
        sendMessageByHandle(target_hdl, message);
    }
    else
    {
        LOG_ERROR("Connection handle for client %s is no longer valid.", sessionId.c_str());
    }
}

void GatewayServer::sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message)
{
    try {
        ws_server.send(hdl, message, websocketpp::frame::opcode::binary);
    } catch (const websocketpp::exception& ex) {
        LOG_ERROR("send message error:%s", ex.what());
    }
}

void GatewayServer::deleteSessionHeartBeat(const std::string &sessionId)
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

void GatewayServer::updateSessionHeartBeat(const std::string &sessionId)
{
    lastHeartbeat[sessionId] = std::chrono::duration_cast<std::chrono::seconds>(
                             std::chrono::system_clock::now().time_since_epoch())
                             .count();
}

std::string GatewayServer::getSessionIdByHandle(const websocketpp::connection_hdl hdl)
{
    std::lock_guard<std::mutex> lock(connections_mutex);
    if (connections.find(hdl) != connections.end())
        return connections[hdl];
    else
        return "";
}

std::string GatewayServer::generateID()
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
