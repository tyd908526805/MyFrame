#ifndef _CONFIG_H_
#define _CONFIG_H_

#include <map>
#include <set>
#include <functional>


struct ServerConfig
{
    uint32_t port;
};

class Config
{
    public:
        static Config& getInstance();

        bool getServerConfig(const std::string &fileName);
        uint32_t getServerPort() { return serverConfig.port; }
        void addLobbyServer(const std::string& address);
        std::set<std::string> getLobbyServerAddress() { return lobbyConfig; }

    private:
        Config();
        ~Config();
        Config(const Config&) = delete;
        Config& operator=(const Config&) = delete;

        void setServerPort(uint32_t port);

        //服务器配置
        ServerConfig serverConfig;
        std::set<std::string> lobbyConfig;
};

#endif //_CONFIG_H_
