#ifndef _LOG_H_
#define _LOG_H_

#include <iostream>
#include <fstream>
#include <mutex>
#include <string>
#include <memory>

//日志宏
#define LOG_DEBUG(format, ...) Logger::getInstance().log(DEBUG, format, ##__VA_ARGS__)
#define LOG_INFO(format, ...)  Logger::getInstance().log(INFO,  format, ##__VA_ARGS__)
#define LOG_WARN(format, ...)  Logger::getInstance().log(WARN,  format, ##__VA_ARGS__)
#define LOG_ERROR(format, ...) Logger::getInstance().log(ERROR, format, ##__VA_ARGS__)

//日志等级枚举
enum LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR
};

class Logger 
{
    public:
        static Logger& getInstance();

        //设置日志等级
        void setLogLevel(const std::string& level);

        //获取日志等级字符串
        std::string levelToString(LogLevel level);

        //打印日志函数
        void log(LogLevel level, const char* format, ...);

    private:
        Logger();
        ~Logger();
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        //当前日志等级
        LogLevel currentLevel;
        //日志锁
        std::mutex logMutex;
};

#endif //_LOG_H_
