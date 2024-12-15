#include <chrono>
#include <cstdlib>

#include "WebSocketServer.h"
#include "Log.h"
#include "HandlerManager.h"

#include "../proto/test.pb.h"

WebSocketServer::WebSocketServer() : client_count(0)
{
    // 初始化 Protobuf 库
    GOOGLE_PROTOBUF_VERIFY_VERSION;

    // 初始化服务器
    ws_server.init_asio();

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
    std::string client_id = generateID();

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        connections[hdl] = client_id;
    }

    LOG_INFO("Client connected: %s", client_id.c_str());

}

void WebSocketServer::onClose(websocketpp::connection_hdl hdl) 
{
    std::string client_id;

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        auto it = connections.find(hdl);
        if (it != connections.end()) 
        {
            client_id = it->second;
            connections.erase(it);
        }
    }

    LOG_INFO("Client disconnected: %s", client_id.c_str());
}

// 消息处理函数
void WebSocketServer::onMessage(websocketpp::connection_hdl hdl, server::message_ptr msg) 
{
    // 确保是二进制消息
    if (msg->get_opcode() != websocketpp::frame::opcode::binary) 
    {
        LOG_ERROR("Received non-binary message. Ignored.");
        return;
    }
    
    const std::string clientId = getClientIdByHandle(hdl);
    if (clientId.empty())
    {
        LOG_ERROR("ClientId is NULL error!");
        return;
    }

    // 获取消息负载
    std::string payload = msg->get_payload();

    // 反序列化 Protobuf 请求消息
    base::Client2Server_CommonMessage_Req req;
    if (!req.ParseFromString(payload)) {
        LOG_ERROR("Failed to parse RequestMessage.");
        return;
    }

    LOG_INFO("Received data from client: %s", req.data().c_str());

    std::string serializedRequest;
    req.SerializeToString(&serializedRequest);

    HandlerManager::getInstance().handleMessage(hdl, serializedRequest);

    /*
    // 处理请求并构建响应
    test::ResponseMessage response;
    response.set_result("Server received: " + request.data());

    // 序列化响应消息
    std::string response_data;
    if (!response.SerializeToString(&response_data)) {
        LOG_ERROR("Failed to serialize ResponseMessage.");
        return;
    }

    if (!clientId.empty())
    {
        sendMessageToClient(clientId, response_data);
    }
    else
    {
    // 发送响应消息作为二进制数据
    sendMessageByHandle(hdl, response_data);
    }
    */
}

void WebSocketServer::sendMessageToClient(const std::string& client_id, const std::string& message) 
{
    websocketpp::connection_hdl target_hdl;

    {
        std::lock_guard<std::mutex> lock(connections_mutex);
        for (const auto& pair : connections) 
        {
            if (pair.second == client_id) 
            {
                target_hdl = pair.first;
                break;
            }
        }
    }

    if (target_hdl.lock()) 
    { 
        // 确保hdl仍然有效
        // 构建Protobuf响应消息
        base::Server2Client_CommonMessage_Res res;
        res.set_result(message);

        // 序列化响应
        std::string response_data;
        if (!res.SerializeToString(&response_data)) 
        {
            LOG_ERROR("Failed to serialize ResponseMessage for client %s.", client_id.c_str());
            return;
        }

        // 发送消息
        sendMessageByHandle(target_hdl, response_data);
        LOG_INFO("Sent message to client %s: %s", client_id.c_str(), message.c_str());
    } 
    else 
    {
        LOG_ERROR("Connection handle for client %s is no longer valid.", client_id.c_str());
    }
}

std::string WebSocketServer::generateID()
{
    // 获取当前时间戳（毫秒）
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

    client_count += 1;

    srand(static_cast<unsigned int>(time(NULL)));
    int randomNum = rand() % 1000;

    std::ostringstream oss;
    oss << std::hex << ms << client_count << randomNum;

    return oss.str();
}

void WebSocketServer::sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message) 
{
    try {
        ws_server.send(hdl, message, websocketpp::frame::opcode::binary);
        LOG_INFO("send client:%s message success", connections[hdl]);
    } catch (const websocketpp::exception& ex) {
        LOG_ERROR("send message error:%s", ex.what());
    }
}

std::string WebSocketServer::getClientIdByHandle(const websocketpp::connection_hdl hdl) 
{
    if (connections.find(hdl) != connections.end())
        return connections[hdl];
    else
        return "";
}
