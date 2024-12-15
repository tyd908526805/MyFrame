#ifndef _HANDLERMANAGER_H_
#define _HANDLERMANAGER_H_

#include <websocketpp/connection.hpp> // 解决 websocketpp::connection_hdl 未定义的问题
#include <unordered_map>
#include <functional>
#include <memory>
#include <string>

#include "Log.h"
#include "WebSocketServer.h"
#include "../proto/base.pb.h"

// 事件处理类
class HandlerManager 
{
    public:
        static HandlerManager& getInstance();

        // 注册处理器
        template <typename TMessage>
        void AddHandler(base::MessageType msgType, void (HandlerManager::*func)(websocketpp::connection_hdl, const TMessage&)) {
            handlers[msgType] = [this, func, msgType](websocketpp::connection_hdl hdl, const std::string& payload) 
            {
                TMessage msg;
                if (!msg.ParseFromString(payload)) 
                {
                    LOG_ERROR("Failed to parse message of type %d", static_cast<int>(msgType));
                    return;
                }
                (this->*func)(hdl, msg);
            };
        }
        

        // 初始化注册函数
        void initHandle();
        // 处理消息
        void handleMessage(websocketpp::connection_hdl hdl, const std::string& payload);

        void setServerInstance(WebSocketServer* serverInstance);

        // 协议处理
        void onCommonMessage(websocketpp::connection_hdl hdl, const base::Client2Server_CommonMessage_Req& msg);
        void onPlayerLogin(websocketpp::connection_hdl hdl, const base::Client2Server_PlayerLogin_Req& msg);
        void onGetRandWeaponInfo(websocketpp::connection_hdl hdl, const base::Client2Server_GetRandWeaponInfo_Req& msg);
        void onSelectRandWeapon(websocketpp::connection_hdl hdl, const base::Client2Server_SelectRandWeapon_Req& msg);
        void onGetPlayerInfo(websocketpp::connection_hdl hdl, const base::Client2Server_GetPlayerInfo_Req& msg);
        void onGetSceneRewardInfo(websocketpp::connection_hdl hdl, const base::Client2Server_GetSceneRewardInfo_Req& msg);

    private:
        HandlerManager();
        ~HandlerManager();

        std::unordered_map<base::MessageType, std::function<void(websocketpp::connection_hdl, const std::string&)>> handlers;
        //服务器实例指针
        WebSocketServer* pServer; 
};

#endif //_HANDLERMANAGER_H_
