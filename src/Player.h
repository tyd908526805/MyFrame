#ifndef _PLAYER_H_
#define _PLAYER_H_

#include <string>
#include <unordered_map>
#include <memory>

class Player
{
    public:
        Player();
        Player(const std::string& charid, const std::string& name): charid(charid), name(name), level(0), exp(0) {}
        ~Player();

        // 设置和获取玩家ID
        const std::string& getCharid() const { return charid; }

        // 设置和获取玩家名称
        void setName(const std::string& newName) { name = newName; }
        const std::string& getName() const { return name; }

        // 设置和获取玩家等级
        void setLevel(int newLevel) { level = newLevel; }
        int getLevel() const { return level; }

        // 设置和获取玩家分数
        void addExp(uint32_t newExp) { exp += newExp; }
        uint32_t getExp() const { return exp; }

    private:

        std::string charid;     // 玩家唯一标识符
        std::string name;       // 玩家名称
        uint32_t level;         // 玩家等级
        uint32_t exp;           // 玩家等级
};

#endif //_PLAYER_H_
