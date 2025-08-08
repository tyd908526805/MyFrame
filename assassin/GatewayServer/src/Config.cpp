#include "Config.h"
#include "Log.h"

Config::Config()
{
}

Config::~Config() 
{
}

Config& Config::getInstance() 
{
    static Config instance;
    return instance;
}

bool Config::getServerConfig(const std::string &fileName)
{
    std::ifstream file(fileName);

    if (!file.is_open()) 
    {
        LOG_ERROR("Failed to open %s", fileName.c_str());
        return false;
    }

    std::string line;
    while (std::getline(file, line)) 
    {
        //跳过注释 
        if (line[0] == '#')
            continue;
        uint32_t pos = line.find("=");
        //未找到 "=" 跳过该行配置
        if (pos == std::string::npos)
            continue;
        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);
        
        if (key == "log")
        {
            // 设置日志等级
            Logger::getInstance().setLogLevel(value);
        }
        else if (key == "port")
        {
            setServerPort(std::stoi(value));
        }
        else if (key == "lobbyserver")
        {
            addLobbyServer(value);
        }
        else
        {
            LOG_WARN("unknown key=%s", key.c_str());
        }
    }
    return true;
}

void Config::setServerPort(uint32_t port)
{
    if (port == 0)
    {
        LOG_WARN("Server port is 0");
        return;
    }
    serverConfig.port = port;
}

void Config::addLobbyServer(const std::string& address)
{
    if (address.empty())
    {
        LOG_ERROR("add lobbyserver address is null");
        return;
    }

    lobbyConfig.insert(address);
    LOG_INFO("add lobbyserver address:%s", address.c_str());
}
