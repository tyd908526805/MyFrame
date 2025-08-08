#include <memory>
#include "Player.h"

class PlayerManager 
{
    public:
        static PlayerManager& getInstance();

        std::shared_ptr<Player> login(const std::string& charid);
        std::shared_ptr<Player> getPlayer(const std::string& charid);

    private:
        PlayerManager() = default;
        ~PlayerManager() = default;

        bool removePlayer(const std::string& charid);

        std::unordered_map<std::string, std::shared_ptr<Player>> players; // 玩家存储
};
