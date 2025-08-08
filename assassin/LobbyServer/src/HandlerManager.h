#ifndef _HANDLERMANAGER_H_
#define _HANDLERMANAGER_H_

#include <websocketpp/connection.hpp> // 解决 websocketpp::connection_hdl 未定义的问题
#include <unordered_map>
#include <functional>
#include <memory>
#include <string>

#include "Log.h"
#include "WebSocketServer.h"

#include "../proto/client.pb.h"
#include "../proto/server.pb.h"
#include "../proto/common.pb.h"

// 事件处理类
class HandlerManager 
{
    public:
        static HandlerManager& getInstance();

        // 注册处理器
        template <typename TMessage>
        void AddHandler(MessageType msgType, void (HandlerManager::*func)(const std::string&, const TMessage&)) {
            handlers[msgType] = [this, func, msgType](const std::string& sessionId, const std::string& payload) 
            {
                TMessage msg;
                if (!msg.ParseFromString(payload)) 
                {
                    LOG_ERROR("Failed to parse message of type %d", static_cast<int>(msgType));
                    return;
                }
                (this->*func)(sessionId, msg);
            };
        }
        

        // 初始化注册函数
        void initHandlers();
        // 处理消息
        void handleMessage(const std::string &sessionId, const std::string& payload);

        // 协议处理
        void onHeartBeat(const std::string &sessionId, const server::Server2Server_HeartBeat_Req& msg);
        void onPlayerOffline(const std::string &sessionId, const server::Server2Server_PlayerOffline_Req& msg);

        //void onCommonMessage(const std::string &sessionId, const client::Client2Server_CommonMessage_Req& msg);
        //void onPlayerLogin(const std::string &sessionId, const client::Client2Server_PlayerLogin_Req& msg);
        //void onHeartBeat(const std::string &sessionId, const client::Client2Server_HeartBeat_Req& msg);
        void onGetRandWeaponInfo(const std::string &sessionId, const client::Client2Server_GetRandWeaponInfo_Req& msg);
        void onSelectRandWeapon(const std::string &sessionId, const client::Client2Server_SelectRandWeapon_Req& msg);
        void onGetPlayerInfo(const std::string &sessionId, const client::Client2Server_GetPlayerInfo_Req& msg);
        void onGetSceneRewardInfo(const std::string &sessionId, const client::Client2Server_GetSceneRewardInfo_Req& msg);

    private:
        HandlerManager();
        ~HandlerManager();

        void sendMessageToServer(const std::string& sessionId, MessageType type, ErrorType error, const std::string& message);
        void sendMessageToClient(const std::string& sessionId, MessageType type, ErrorType error, const std::string& message);

        std::unordered_map<MessageType, std::function<void(const std::string&, const std::string&)>> handlers;
};

#endif //_HANDLERMANAGER_H_
