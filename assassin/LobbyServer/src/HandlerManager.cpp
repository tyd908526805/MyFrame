#include "HandlerManager.h"
#include "PlayerManager.h"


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
    //GatewayServer
    AddHandler(MessageType::SERVER2SERVER_HEARTBEAT_REQ, &HandlerManager::onHeartBeat);

    //Client
    AddHandler(MessageType::CLIENT2SERVER_COMMONMESSAGE_REQ, &HandlerManager::onCommonMessage);
    AddHandler(MessageType::CLIENT2SERVER_PLAYERLOGIN_REQ , &HandlerManager::onPlayerLogin);
    //AddHandler(MessageType::CLIENT2SERVER_HEARTBEAT_REQ, &HandlerManager::onHeartBeat);
    AddHandler(MessageType::CLIENT2SERVER_GETRANDWEAPONINFO_REQ, &HandlerManager::onGetRandWeaponInfo);
    AddHandler(MessageType::CLIENT2SERVER_SELECTRANDWEAPON_REQ, &HandlerManager::onSelectRandWeapon);
    AddHandler(MessageType::CLIENT2SERVER_GETPLAYERINFO_REQ, &HandlerManager::onGetPlayerInfo);
    AddHandler(MessageType::CLIENT2SERVER_GETSCENEREWARDINFO_REQ, &HandlerManager::onGetSceneRewardInfo);
}

void HandlerManager::handleMessage(const std::string &sessionId, const std::string& payload)
{
    // 首先解析出消息类型
    server::Server2Server_CommonMessage_Req gateReq;
    if (!gateReq.ParseFromString(payload)) 
    {
        LOG_ERROR("handleMessage parse CommonMessage error");
        return;
    }

    // 根据 type 字段获取消息类型
    MessageType msgType = static_cast<MessageType>(gateReq.type());

    // 查找对应的处理函数
    auto it = handlers.find(msgType);
    if (it != handlers.end()) 
    {
        try {
            // 调用处理函数，并传递连接句柄
            it->second(sessionId, gateReq.data());
        } catch (const std::exception& ex) {
            LOG_ERROR("message type %d handler error:%s", static_cast<int>(msgType), ex.what());
        }
    } 
    else
    {
        LOG_ERROR("no handler found for message type: %d", static_cast<int>(msgType));
    }
}

void HandlerManager::onHeartBeat(const std::string &sessionId, const server::Server2Server_HeartBeat_Req& msg)
{
    LOG_DEBUG("onHeartBeat");
    server::Server2Server_HeartBeat_Res res;
    res.set_timestamp(msg.timestamp());

    std::string message;
    if (!res.SerializeToString(&message))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().updateGatewaySessionHeartBeat();
    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2SERVER_HEARTBEAT_RES, COMMON_SUCCESS, message);
}

void HandlerManager::onCommonMessage(const std::string &sessionId, const client::Client2Server_CommonMessage_Req& msg)
{
    LOG_INFO("OnCommonMessage: %s", msg.data().c_str());

    client::Server2Client_CommonMessage_Res response;
    response.set_data(msg.data());

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload)) {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_COMMONMESSAGE_RES, COMMON_SUCCESS, responsePayload);
}

void HandlerManager::onPlayerLogin(const std::string &sessionId, const client::Client2Server_PlayerLogin_Req& msg)
{
    LOG_INFO("onPlayerLogin");
    // 处理选择随机武器的逻辑
    std::string responsePayload;
    client::Server2Client_PlayerLogin_Res response;
    ErrorType error = COMMON_SUCCESS;

    /*
    std::string charid = msg.charid();
    if (charid.empty())
    {
        response.set_error(ERROR_CHARID_NULL);
    }
    else
    {
        // 登录玩家
        auto player = PlayerManager::getInstance().login(charid);
        if (player)
        {
            LOG_INFO("%s login success", charid.c_str());
            response.set_charid(charid);
            response.mutable_info()->set_exp(0);
            response.mutable_info()->set_coin(100);
            response.mutable_info()->set_power(10);
        }
        else
        {
            error = ERROR_LOGIN_FAIL;
            LOG_INFO("%s login fail", charid.c_str());
        }
    }
    */

    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_PLAYERLOGIN_RES, error, responsePayload);
}

/*
void HandlerManager::onHeartBeat(const std::string &sessionId, const client::Client2Server_HeartBeat_Req& msg)
{
    LOG_INFO("onHeartBeat");
    client::Server2Client_HeartBeat_Res response;
    response.set_timestamp(msg.timestamp());

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_HEARTBEAT_RES, COMMON_SUCCESS, responsePayload);
    WebSocketServer::getInstance().updateSessionHeartBeat(sessionId);
}
*/

void HandlerManager::onGetRandWeaponInfo(const std::string &sessionId, const client::Client2Server_GetRandWeaponInfo_Req& msg)
{
    LOG_INFO("OnGetRandWeaponInfo");
    // 处理随机武器信息请求的逻辑
    client::Server2Client_GetRandWeaponInfo_Res response;
    RandBoxWeaponInfo* pInfo = response.add_weapons();
    pInfo->mutable_weapon()->set_id(1234);
    pInfo->set_ad(1);
    pInfo->set_price(112345);

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_GETRANDWEAPONINFO_RES, COMMON_SUCCESS, responsePayload);
}

void HandlerManager::onSelectRandWeapon(const std::string &sessionId, const client::Client2Server_SelectRandWeapon_Req& msg)
{
    LOG_INFO("OnSelectRandWeapon");
    // 处理选择随机武器的逻辑
    client::Server2Client_SelectRandWeapon_Res response;

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_SELECTRANDWEAPON_RES, COMMON_SUCCESS, responsePayload);
}

void HandlerManager::onGetPlayerInfo(const std::string &sessionId, const client::Client2Server_GetPlayerInfo_Req& msg)
{
    LOG_INFO("OnGetPlayerInfo");
    client::Server2Client_GetPlayerInfo_Res response;

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_GETPLAYERINFO_RES, COMMON_SUCCESS, responsePayload);
}

void HandlerManager::onGetSceneRewardInfo(const std::string &sessionId, const client::Client2Server_GetSceneRewardInfo_Req& msg)
{
    LOG_INFO("OnGetSceneRewardInfo");
    // 处理场景奖励信息的逻辑
    client::Server2Client_GetSceneRewardInfo_Res response;

    std::string responsePayload;
    if (!response.SerializeToString(&responsePayload))
    {
        LOG_ERROR("Failed to serialize response.");
        return;
    }

    WebSocketServer::getInstance().sendMessageToClient(sessionId, SERVER2CLIENT_GETSCENEREWARDINFO_RES, COMMON_SUCCESS, responsePayload);
}
