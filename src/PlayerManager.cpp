#include "PlayerManager.h"
#include "Log.h"

PlayerManager& PlayerManager::getInstance() 
{
    static PlayerManager instance;
    return instance;
}

std::shared_ptr<Player> PlayerManager::login(const std::string& charid)
{
    auto iter = players.find(charid);
    if (iter != players.end()) {
        // 玩家已登录
        return iter->second;
    }

    // 创建新的玩家对象
    auto newPlayer = std::make_shared<Player>(charid, charid);
    players[charid] = newPlayer;

    return newPlayer;
}

// 获取玩家
std::shared_ptr<Player> PlayerManager::getPlayer(const std::string& charid)
{
    auto iter = players.find(charid);
    if (iter != players.end()) 
    {
        return iter->second;
    }
    else 
    {
        LOG_ERROR("Player with ID %s not found.", charid.c_str());
        return nullptr;
    }
}

// 删除玩家
bool PlayerManager::removePlayer(const std::string& charid)
{
    auto iter = players.find(charid);
    if (iter != players.end())
    {
        players.erase(iter);
        return true;
    }
    else
    {
        LOG_ERROR("Player with ID %s not found.", charid.c_str());
        return false;
    }
}
