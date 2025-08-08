#include "Log.h"
#include "WebSocketServer.h"
#include "LobbyConnection.h" 

#include "../proto/common.pb.h"
#include "../proto/client.pb.h"
#include "../proto/server.pb.h"

#define HEARTBEAT_TIMEOUT 30

const std::string ServerCommonReq(const std::string& sessionId, const MessageType type, const std::string& data)
{
    server::Server2Server_CommonMessage_Req req; 
    req.set_session_id(sessionId);
    req.set_type(type);
    req.set_data(data);

    std::string message;
    req.SerializeToString(&message);
    return message;
}

const std::string ClientCommonRes(const ErrorType error, const MessageType type, const std::string& data)
{
    client::Server2Client_CommonMessage_Res res;
    res.set_error(error);
    res.set_type(type);
    res.set_data(data);

    std::string message;
    res.SerializeToString(&message);
    return message;
}

WebSocketServer& WebSocketServer::getInstance()
{
    static WebSocketServer instance;
    return instance;
}

WebSocketServer::WebSocketServer()
{
    GOOGLE_PROTOBUF_VERIFY_VERSION;

    redis_ctx = redisConnect("127.0.0.1", 6379);
    if (redis_ctx == nullptr || redis_ctx->err)
    {
        LOG_ERROR("redis connect fail address:127.0.0.1:6379");
    }

    // 初始化服务器
    ws_server.init_asio();
    // 允许端口重绑
    ws_server.set_reuse_addr(true);

    // 设置日志级别（根据需要调整）
    ws_server.clear_access_channels(websocketpp::log::alevel::all);
    ws_server.clear_error_channels(websocketpp::log::elevel::all);

    // 注册消息处理回调
    ws_server.set_open_handler(bind(&WebSocketServer::onConnect, this, std::placeholders::_1));
    ws_server.set_message_handler(bind(&WebSocketServer::onMessage, this, std::placeholders::_1, std::placeholders::_2));
    ws_server.set_close_handler(bind(&WebSocketServer::onDisconnect, this, std::placeholders::_1));
}

WebSocketServer::~WebSocketServer()
{
    //TBD 待修改是否改用close
    google::protobuf::ShutdownProtobufLibrary();
    // 释放 Redis 连接
    if (redis_ctx)
    {
        redisFree(redis_ctx);
        redis_ctx = nullptr;
    }
    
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
void WebSocketServer::run(uint16_t port)
{
    // 监听端口
    ws_server.listen(port);

    // 开始接受连接
    ws_server.start_accept();

    LOG_INFO("WebSocket server is running on port %d", port);

    // 运行服务器
    ws_server.run();
}

void WebSocketServer::stop()
{
    try {
        LOG_INFO("Stopping WebSocket server");

        // 关闭所有活跃的连接
        {
            std::lock_guard<std::mutex> lock(connections_mutex);
            for (auto it = connections.begin(); it != connections.end(); ++it)
            {
                if (it->first.lock()) 
                {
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
void WebSocketServer::onConnect(websocketpp::connection_hdl hdl)
{
    LOG_INFO("Client connected.");
    // 此时尚未分配 session_id，等待客户端发送登录请求
}

// 处理客户端断开连接
void WebSocketServer::onDisconnect(websocketpp::connection_hdl hdl)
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
void WebSocketServer::onMessage(websocketpp::connection_hdl hdl, WebServer::message_ptr msg)
{
    LOG_DEBUG("Received message from client: size=%zu bytes", msg->get_payload().size());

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
        onPlayerLogin(hdl, req.data());
    }
    else if (msgType == CLIENT2SERVER_HEARTBEAT_REQ)
    {
        onHeartBeat(hdl, req.data());
    }
    else
    {
        //其他请求
        std::string sessionId = getSessionIdByHandle(hdl);
        if (!sessionId.empty())
        {
            auto lobbyConnection = getLobbyConnectionBySessionId(sessionId);
            if (!lobbyConnection)
            {
                LOG_ERROR("No LobbyConnection found for sessionId: %s", sessionId.c_str());
                return;
            }

            LOG_INFO("MessageType: %d, SessionId:%s", msgType, getSessionIdByHandle(hdl).c_str());

            std::string message = ServerCommonReq(sessionId, req.type(), req.data());
            lobbyConnection->sendMessage(message);

            LOG_INFO("Route message to LobbyServer for session %s: size=%zu bytes", sessionId.c_str(), message.size());
        }
        else
        {
            std::string message = ClientCommonRes(ERROR_SYSTEM, req.type(), "");
            sendMessageToClient(sessionId, message);
            LOG_ERROR("LobbyServer connection not established. Cannot forward message.");
        }
    }
}

std::shared_ptr<LobbyConnection> WebSocketServer::getLobbyConnectionBySessionId(std::string sessionId)
{
    auto iter = sessionInfos.find(sessionId);
    if (iter != sessionInfos.end())
    {
        return iter->second.connection;
    }
    else
    {
        for (auto iter = lobbyConnections.begin(); iter != lobbyConnections.end(); ++iter)
        {
            if (!iter->second.connection)
                continue;
            sessionInfos[sessionId].connection = iter->second.connection;
            break;
        }
        return sessionInfos[sessionId].connection;
    }
}

void WebSocketServer::updateSessionHeartBeat(const std::string &sessionId)
{       
    sessionInfos[sessionId].heartBeat = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch())
        .count();
}

void WebSocketServer::deleteSessionHeartBeat(const std::string &sessionId)
{
    std::lock_guard<std::mutex> lock(connections_mutex);
    if (sessionInfos.find(sessionId) == sessionInfos.end())
    {
        LOG_WARN("clientid:%s delete heart beat warning", sessionId.c_str());
        return;
    }
    else
    {
        std::string code = sessionInfos[sessionId].code;
        removePlayerSession(code);
        sessionInfos.erase(sessionId);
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
// 发送消息给指定的客户端
void WebSocketServer::sendMessageToClient(const std::string& sessionId, const std::string& message)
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

void WebSocketServer::sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message)
{
    try {
        ws_server.send(hdl, message, websocketpp::frame::opcode::binary);
    } catch (const websocketpp::exception& ex) {
        LOG_ERROR("send message error:%s", ex.what());
    }
}

// 连接到 Lobby 服务器
void WebSocketServer::connectLobbyServer(const std::string& address)
{
    try {
        auto lobbyConnection = std::make_shared<LobbyConnection>(address);
        lobbyConnection->setMessageCallback([this, address](const std::string& message) {
            server::Server2Server_CommonMessage_Res lobbyRes;
            if (!lobbyRes.ParseFromString(message))
            {
                LOG_ERROR("Failed to parse Server2Server_CommonMessage_Res from LobbyServer");
                return;
            }

            if (lobbyRes.type() == SERVER2SERVER_HEARTBEAT_RES)
            {
                //维护GatewayServer对LobbyServer的心跳
                updateLobbyHeartBeat(address);
            }
            else if (lobbyRes.type() == SERVER2SERVER_PLAYEROFFLINE_RES)
            {
                onPlayerOffline(lobbyRes.session_id(), lobbyRes.data());
            }
            else
            {
                LOG_INFO("Lobby server response client: type=%d error=%d, address=%s", lobbyRes.type(), lobbyRes.error(), address.c_str());
                // 发送结果给客户端
                std::string resultMessage = ClientCommonRes(lobbyRes.error(), lobbyRes.type(), lobbyRes.data());
                sendMessageToClient(lobbyRes.session_id(), resultMessage);
            }
        });

        lobbyConnection->setConnectCallback([this, address, lobbyConnection](bool success) {
            if (success)
            {
                LOG_INFO("Successfully connected to Lobby server at %s", address.c_str());
                // 更新 heartbeat 和 playerNum 等信息
                auto &info = lobbyConnections[address];
                info.heartBeat = std::chrono::duration_cast<std::chrono::seconds>(
                        std::chrono::system_clock::now().time_since_epoch()).count();
                info.connection = lobbyConnection;
            }
            else
            {
                LOG_ERROR("Failed to connect to Lobby server at %s", address.c_str());
            }
        });

        // 启动连接
        lobbyConnection->connect();
    }
    catch (const std::exception& e) {
        LOG_ERROR("Failed to connect to Lobby server at %s: %s", address.c_str(), e.what());
    }
}

void WebSocketServer::checkSessionHeartbeat()
{
    int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch())
        .count();

    std::lock_guard<std::mutex> lock(connections_mutex);
    for (auto iter = sessionInfos.begin(); iter != sessionInfos.end();) {
        if (now - iter->second.heartBeat > HEARTBEAT_TIMEOUT) 
        {   
            LOG_WARN("Connection timeout: %s", iter->first.c_str());
            // 移除超时的连接
            removeHdlBySession(iter->first);
            removePlayerSession(iter->second.code);
            iter = sessionInfos.erase(iter);
        }   
        else
        {   
            ++iter;
        }   
    }   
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

void WebSocketServer::checkLobbyHeartbeat()
{
    int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

    std::lock_guard<std::mutex> lock(connections_mutex);
    for (auto iter = lobbyConnections.begin(); iter != lobbyConnections.end();)
    {
        LOG_DEBUG("CheckLobbyHeartbeat address:%s hearbeat:%d", iter->first.c_str(), iter->second.heartBeat);
        if (now - iter->second.heartBeat > HEARTBEAT_TIMEOUT) 
        {   
            LOG_WARN("lobby Connection timeout: %s", iter->first.c_str());
            iter = lobbyConnections.erase(iter);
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

void WebSocketServer::sendHeartBeatToLobby()
{
    LOG_INFO("Sending heartbeat to LobbyServers...");

    server::Server2Server_HeartBeat_Req req;
    req.set_timestamp(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());

    std::string message = ServerCommonReq("", SERVER2SERVER_HEARTBEAT_REQ, req.SerializeAsString());

    // 发送心跳消息给所有连接的 LobbyServers
    {
        for (auto iter = lobbyConnections.begin(); iter != lobbyConnections.end(); ++iter)
        {
            if (!iter->second.connection)
            {

                continue;
            }
            iter->second.connection->sendMessage(message);
            LOG_DEBUG("Sent heartbeat to LobbyConnection at %s", iter->first.c_str());
        }
    }
}

void WebSocketServer::updateLobbyHeartBeat(const std::string &address)
{       
    auto iter = lobbyConnections.find(address);
    if (iter == lobbyConnections.end())
    {
        LOG_WARN("updateLobbyHeartBeat address:%s is null", address.c_str());
    }
    else
    {
        iter->second.heartBeat = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch())
            .count();
    }
}

void WebSocketServer::onPlayerLogin(const websocketpp::connection_hdl hdl, const std::string& clientData)
{
    client::Client2Server_PlayerLogin_Req clientReq;
    if (!clientReq.ParseFromString(clientData))
    {
        LOG_ERROR("Failed to parse Client2Server_PlayerLogin_Req");
        return;
    }

    //登录
    std::string sessionId = generateID();
    connections[hdl] = sessionId;
    LOG_DEBUG("receive Player Login request code:%s sessionId:%s", clientReq.code().c_str(), sessionId.c_str());

    std::string oldSessionId = getPlayerSession(clientReq.code());
    if (!oldSessionId.empty())
    {
        //有玩家在线 执行下线操作
        LOG_WARN("Player online code:%s sessionId:%s", clientReq.code().c_str(), oldSessionId.c_str());
        server::Server2Server_PlayerOffline_Req req; 
        req.set_code(clientReq.code());
        req.set_relogin(1);
        std::string data;
        req.SerializeToString(&data);
        std::string message = ServerCommonReq(sessionId, SERVER2SERVER_PLAYEROFFLINE_REQ, data);
        auto lobbyConnection = getLobbyConnectionBySessionId(oldSessionId);
        if (!lobbyConnection)
        {
            LOG_ERROR("No LobbyConnection found for sessionId: %s", sessionId.c_str());
            return;
        }
        lobbyConnection->sendMessage(message);
        return;
    }

    updateSessionHeartBeat(sessionId);

    std::shared_ptr<LobbyConnection> lobbyConnection = nullptr;
    for (auto iter = lobbyConnections.begin(); iter != lobbyConnections.end(); ++iter)
    {
        if (!iter->second.connection)
            continue;
        iter->second.sessions.insert(sessionId);
        lobbyConnection = iter->second.connection;
        break;
    }

    std::string message;
    if (lobbyConnection)
    {
        sessionInfos[sessionId].connection = lobbyConnection;

        addPlayerSession(clientReq.code(), sessionId);

        sessionInfos[sessionId].code = clientReq.code();

        client::Server2Client_PlayerLogin_Res res;
        res.set_session_id(sessionId);
        std::string data;
        res.SerializeToString(&data);
        message = ClientCommonRes(COMMON_SUCCESS, SERVER2CLIENT_PLAYERLOGIN_RES, data);

        LOG_INFO("Player Login success code:%s sessionId:%s", clientReq.code().c_str(), sessionId.c_str());
    }
    else
    {
        message = ClientCommonRes(ERROR_SYSTEM, SERVER2CLIENT_PLAYERLOGIN_RES, "");
        LOG_ERROR("sessionId: %s get connection fail", sessionId.c_str());
    }
    sendMessageToClient(sessionId, message);
}

void WebSocketServer::onHeartBeat(const websocketpp::connection_hdl hdl, const std::string& clientData)
{
    client::Client2Server_HeartBeat_Req clientReq;
    if (!clientReq.ParseFromString(clientData))
    {
        LOG_ERROR("Failed to parse Client2Server_HeartBeat_Req");
        return;
    }
    std::string sessionId = getSessionIdByHandle(hdl);
    if (!sessionId.empty())
    {
        updateSessionHeartBeat(sessionId);

        client::Server2Client_HeartBeat_Res res;
        res.set_timestamp(clientReq.timestamp());

        std::string data;
        res.SerializeToString(&data);

        std::string message = ClientCommonRes(COMMON_SUCCESS, SERVER2CLIENT_HEARTBEAT_RES, data);
        sendMessageToClient(sessionId, message);
        LOG_DEBUG("Receive client session:%s heartbeat:%d", sessionId.c_str(), clientReq.timestamp());
    }
}

void WebSocketServer::addPlayerSession(const std::string& code, const std::string& sessionId)
{
    if (redis_ctx == nullptr)
    {
        LOG_ERROR("ADD player fail redis is NULL");
        return;
    }

    std::string command = "HSET PLAYER:" + code + " SESSIONID " + sessionId;
    redisReply* reply = (redisReply*)redisCommand(redis_ctx, command.c_str());
    if (reply == nullptr)
    {
        LOG_ERROR("Add player fail code:%s sessionId:%s", code.c_str(), sessionId.c_str());
        return;
    }
    else
    {
        LOG_INFO("Add player success code:%s sessionId:%s", code.c_str(), sessionId.c_str());
    }
}
const std::string WebSocketServer::getPlayerSession(const std::string& code)
{
    std::string sessionId;
    if (redis_ctx == nullptr)
    {
        LOG_ERROR("GET player fail redis is NULL");
        return sessionId;
    }

    std::string command = "HGET PLAYER:" + code + " SESSIONID";
    redisReply* reply = (redisReply*)redisCommand(redis_ctx, command.c_str());
    if (reply == nullptr)
    {
        LOG_ERROR("Get player fail code:%s", code.c_str());
        return sessionId;
    }

    if (reply->type != REDIS_REPLY_STRING)
        return sessionId;

    if (reply->str == nullptr)
        return sessionId;

    sessionId = std::string(reply->str, reply->len);
    return sessionId;
}
void WebSocketServer::removePlayerSession(const std::string& code)
{
    if (redis_ctx == nullptr)
    {
        LOG_ERROR("DEL player fail redis is NULL");
        return;
    }
    std::string command = "DEL PLAYER:" + code;
    redisReply* reply = (redisReply*)redisCommand(redis_ctx, command.c_str());
    if (reply == nullptr)
    {
        LOG_ERROR("DEL player fail code:%s", code.c_str());
    }
    else
    {
        LOG_INFO("DEL player success code:%s", code.c_str());
    }
}

void WebSocketServer::onPlayerOffline(const std::string& sessionId, const std::string& msg)
{
    server::Server2Server_PlayerOffline_Res res;
    if (!res.ParseFromString(msg))
    {
        //TBD待补充日志
        return;
    }

    std::string oldSessionId = getPlayerSession(res.code());
    if (res.relogin() == 0)
    {
        deleteSessionHeartBeat(oldSessionId);
    }
    else if (res.relogin() == 1)
    {
        deleteSessionHeartBeat(oldSessionId);
        removeHdlBySession(oldSessionId);
        updateSessionHeartBeat(sessionId);

        std::shared_ptr<LobbyConnection> lobbyConnection = nullptr;
        for (auto iter = lobbyConnections.begin(); iter != lobbyConnections.end(); ++iter)
        {
            if (!iter->second.connection)
                continue;
            iter->second.sessions.insert(sessionId);
            lobbyConnection = iter->second.connection;
            break;
        }

        std::string message;
        if (lobbyConnection)
        {
            sessionInfos[sessionId].connection = lobbyConnection;

            addPlayerSession(res.code(), sessionId);

            sessionInfos[sessionId].code = res.code();

            client::Server2Client_PlayerLogin_Res clientRes;
            clientRes.set_session_id(sessionId);
            std::string data;
            clientRes.SerializeToString(&data);
            message = ClientCommonRes(COMMON_SUCCESS, SERVER2CLIENT_PLAYERLOGIN_RES, data);

            LOG_INFO("Player Login success code:%s sessionId:%s", res.code().c_str(), sessionId.c_str());
        }
        else
        {
            message = ClientCommonRes(ERROR_SYSTEM, SERVER2CLIENT_PLAYERLOGIN_RES, "");
            LOG_ERROR("sessionId: %s get connection fail", sessionId.c_str());
        }
        sendMessageToClient(sessionId, message);
    }
}
