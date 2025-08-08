#ifndef _WEBSOCKETSERVER_H_
#define _WEBSOCKETSERVER_H_

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>
#include <hiredis/hiredis.h>

#include <string>
#include <memory>
#include <map>
#include <set>
#include <mutex>

// 前向声明 LobbyConnection 类
class LobbyConnection;

// 使用 websocketpp 的命名空间
typedef websocketpp::server<websocketpp::config::asio> WebServer;

struct connection_hdl_compare
{       
    bool operator()(const websocketpp::connection_hdl& lhs, const websocketpp::connection_hdl& rhs) const
    {   
        // 将 hdl 转换为 std::shared_ptr 并比较底层指针地址
        return lhs.lock().get() < rhs.lock().get();
    }   
};

struct ClientSessionInfo
{
    std::string code;
    //客户端心跳
    int64_t heartBeat;
    //客户端链接到的LobbyServer
    std::shared_ptr<LobbyConnection> connection;
};

struct LobbyInfo
{
    //LobbyServer心跳
    int64_t heartBeat;
    //LobbyServer在线SessionId
    std::set<std::string> sessions;
    //LobbyServer的链接
    std::shared_ptr<LobbyConnection> connection;
};

class WebSocketServer
{
    public:
        static WebSocketServer& getInstance();

        // 删除复制构造和赋值操作符
        WebSocketServer(const WebSocketServer&) = delete;
        WebSocketServer& operator=(const WebSocketServer&) = delete;

        void run(uint16_t port);
        void stop();
        void connectLobbyServer(const std::string& address);
        void checkSessionHeartbeat();
        void checkLobbyHeartbeat();
        void sendHeartBeatToLobby();

    private:
        WebSocketServer();
        ~WebSocketServer();

        // 连接打开处理函数
        void onConnect(websocketpp::connection_hdl hdl);
        // 连接关闭处理函数
        void onDisconnect(websocketpp::connection_hdl hdl);
        // 消息处理函数
        void onMessage(websocketpp::connection_hdl hdl, WebServer::message_ptr msg);

        std::shared_ptr<LobbyConnection> getLobbyConnectionBySessionId(std::string sessionId);
        void updateSessionHeartBeat(const std::string &sessionId);
        void deleteSessionHeartBeat(const std::string &sessionId);
        std::string getSessionIdByHandle(const websocketpp::connection_hdl hdl);
        void sendMessageToClient(const std::string& sessionId, const std::string& message);
        void sendMessageByHandle(const websocketpp::connection_hdl hdl, const std::string& message);
        void removeHdlBySession(const std::string& sessionId);
        std::string generateID();

        void updateLobbyHeartBeat(const std::string &address);

        void onPlayerLogin(const websocketpp::connection_hdl hdl, const std::string& clientData);
        void onHeartBeat(const websocketpp::connection_hdl hdl, const std::string& clientData);
        void addPlayerSession(const std::string& code, const std::string& sessionId);
        const std::string getPlayerSession(const std::string& code);
        void removePlayerSession(const std::string& code);

        void onPlayerOffline(const std::string& sessionId, const std::string& msg);

        WebServer ws_server;

        //客户端链接数
        uint32_t client_count;

        //链接管理锁
        std::mutex connections_mutex;
        //每个客户端hdl对应的sessionId
        std::map<websocketpp::connection_hdl, std::string, connection_hdl_compare> connections;
        //全部LobbyServer链接
        std::map<std::string, LobbyInfo> lobbyConnections;
        //每个sessionId对应的信息
        std::map<std::string, ClientSessionInfo> sessionInfos;

        //Redis连接
        redisContext* redis_ctx;
};

#endif //_WEBSOCKETSERVER_H_
