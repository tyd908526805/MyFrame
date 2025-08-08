#ifndef _CONFIG_H_
#define _CONFIG_H_

#include <map>
#include <functional>

#define STRINGIFY(x) #x
#define REGISTER_LOADER(tableName, function) \
        globalLoaders[tableName] = [this](const std::vector<std::vector<std::string>> &data) { this->function(data); }; \
        globalLoaderNames[tableName] = STRINGIFY(function);

#define READER_CSV_ROW_INT(target, columnName) \
            do { \
                auto it = std::find(tempData[0].begin(), tempData[0].end(), columnName); \
                if (it != tempData[0].end()) { \
                    int index = std::distance(tempData[0].begin(), it); \
                    target = atoi(tempData[line][index].c_str()); \
                } else { \
                    LOG_ERROR("Column '%s' not found in CSV header.", columnName); \
                } \
            } while(0)

#define READER_CSV_ROW_STR(target, columnName) \
            do { \
                auto it = std::find(tempData[0].begin(), tempData[0].end(), columnName); \
                if (it != tempData[0].end()) { \
                    int index = std::distance(tempData[0].begin(), it); \
                    target = tempData[line][index]; \
                } else { \
                    LOG_ERROR("Column '%s' not found in CSV header.", columnName); \
                } \
            } while(0)

struct ServerConfig
{
    uint32_t port;
};

//装备配置
struct EquipConfig
{
    uint32_t id;
    std::string name;
};

class Config
{
    public:
        static Config& getInstance();

        bool getServerConfig(const std::string &fileName);
        std::string getValue(const std::string &param);
        void loadAllConfig();
        uint32_t getServerPort() { return serverConfig.port; }

    private:
        Config();
        ~Config();
        Config(const Config&) = delete;
        Config& operator=(const Config&) = delete;

        void setServerPort(uint32_t port);
        void setConfigPath(const std::string &path);
        void loadEquipConfig(const std::vector<std::vector<std::string>> &data);

        //服务器配置
        ServerConfig serverConfig;
        //配置表路径
        std::string configPath;
        //全局加载表
        std::map<std::string, std::function<void(const std::vector<std::vector<std::string>> &data)>> globalLoaders;
        std::map<std::string, std::string> globalLoaderNames;
        //装备配置
        std::map<uint32_t, EquipConfig> equipConfigMap;
};

#endif //_CONFIG_H_
