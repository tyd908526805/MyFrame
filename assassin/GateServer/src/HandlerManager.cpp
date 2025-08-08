#include "HandlerManager.h"

#include "../proto/common.pb.h"

HandlerManager::HandlerManager()
{
}

HandlerManager::~HandlerManager() 
{
}

HandlerManager& HandlerManager::getInstance() 
{
    static HandlerManager instance;
    return instance;
}

void HandlerManager::initHandlers() 
{
    AddHandler(MessageType::CLIENT2SERVER_COMMONMESSAGE_REQ, &HandlerManager::onCommonMessage);
    AddHandler(MessageType::CLIENT2SERVER_HEARTBEAT_REQ, &HandlerManager::onHeartBeat);
}

void HandlerManager::handleMessage(const std::string &sessionId, const std::string& payload)
{
    // 首先解析出消息类型
    base::Client2Server_CommonMessage_Req req;
    if (!req.ParseFromString(payload)) 
    {
        LOG_ERROR("handleMessage parse CommonMessage error");
        return;
    }

    // 根据 type 字段获取消息类型
    MessageType msgType = static_cast<MessageType>(req.type());

    // 查找对应的处理函数
    auto it = handlers.find(msgType);
    if (it != handlers.end()) 
    {
        try {
            // 调用处理函数，并传递连接句柄
            it->second(sessionId, payload);
        } catch (const std::exception& ex) {
            LOG_ERROR("message type %d handler error:%s", static_cast<int>(msgType), ex.what());
        }
    } 
    else
    {
        LOG_ERROR("no handler found for message type: %d", static_cast<int>(msgType));
    }
}

void HandlerManager::onCommonMessage(const std::string &sessionId, const base::Client2Server_CommonMessage_Req& msg)
{
    LOG_INFO("OnCommonMessage: %s", msg.data().c_str());

    base::Server2Client_CommonMessage_Res response;
    response.set_error(COMMON_SUCCESS);
    response.set_result(msg.data());

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload)) {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, responsePayload);
}

void HandlerManager::onHeartBeat(const std::string &sessionId, const base::Client2Server_HeartBeat_Req& msg)
{
    LOG_INFO("onHeartBeat");
    base::Server2Client_HeartBeat_Res response;
    response.set_error(COMMON_SUCCESS);
    response.set_timestamp(msg.timestamp());

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, responsePayload);
    WebSocketServer::getInstance().updateSessionHeartBeat(sessionId);
}
