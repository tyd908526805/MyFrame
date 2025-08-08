#include "Config.h"
#include "Log.h"

Config::Config()
{
    REGISTER_LOADER("equip.csv", loadEquipConfig);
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
        int pos = line.find("=");
        //未找到 "=" 跳过该行配置
        if (pos == std::string::npos)
            continue;
        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);

        if (key == "config_path")
        {
            setConfigPath(value);
        }
        else if (key == "log")
        {
            // 设置日志等级
            Logger::getInstance().setLogLevel(value);
        }
        else if (key == "port")
        {
            setServerPort(std::stoi(value));
        }
    }
    return true;
}

std::string Config::getValue(const std::string &param)
{
    std::ifstream file("config.ini");

    if (!file.is_open()) 
    {
        LOG_ERROR("Failed to open config.ini");
        return "";
    }

    if (param.empty())
    {
        LOG_ERROR("Get value key empty");
        return "";
    }

    std::string line;
    while (std::getline(file, line)) 
    {
        int pos = line.find("=");
        //未找到 "=" 跳过该行配置
        if (pos == std::string::npos)
            continue;
        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);

        if (key != param)
            continue;

        return value;
    }
    return "";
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

void Config::setConfigPath(const std::string &path)
{
    if (path.empty())
    {
        LOG_WARN("Config Path is NULL");
        return;
    }

    configPath = path;
    return;
}

void Config::loadAllConfig()
{
    for (auto iter = globalLoaders.begin(); iter != globalLoaders.end(); ++iter)
    {
        std::vector<std::vector<std::string>> dataVec;

        std::string fileName = configPath + "/" +iter->first;
        std::ifstream file(fileName);
        std::string line;

        while (std::getline(file, line))
        {
            int pos = 0;
            //临时存储一行的配置
            std::vector<std::string> tempVec;
            std::string tempStr = line;
            for (int i = 0; i < line.length(); i++)
            {
                pos = tempStr.find(",");
                //配置出现问题 跳过该行
                if (pos == std::string::npos)
                    continue;

                //将字符串先放入临时容器
                tempVec.push_back(tempStr.substr(0, pos));
                //裁剪成新的字符串
                tempStr = tempStr.substr(pos + 1);
                if (tempStr.find(",") == std::string::npos)
                {
                    tempVec.push_back(tempStr);
                    break;
                }
            }
            dataVec.push_back(tempVec);
        }

        iter->second(dataVec);
        LOG_INFO("load %s function %s success", iter->first.c_str(), globalLoaderNames[iter->first].c_str());
    }
}

void Config::loadEquipConfig(const std::vector<std::vector<std::string>> &data)
{
    LOG_INFO("loadEquipConfig begin");
    std::vector<std::vector<std::string>> tempData = data;
    for (int line = 1; line < tempData.size(); line++)
    {
        EquipConfig config;
        READER_CSV_ROW_INT(config.id, "id");
        READER_CSV_ROW_STR(config.name, "name");
        equipConfigMap[config.id] = config;
    }

    LOG_INFO("loadEquipConfig end");
    return;
}
