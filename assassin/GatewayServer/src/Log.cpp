#include <cstdarg>
#include <string>
#include <thread>
#include <sstream>

#include "Common.h"
#include "Log.h"

//Logger::Logger() : currentLevel(INFO)
Logger::Logger() : currentLevel(DEBUG)
{
}

Logger::~Logger() 
{
}

Logger& Logger::getInstance() 
{
    static Logger instance;
    return instance;
}

void Logger::setLogLevel(const std::string& level) 
{
    if (level == "DEBUG")
        currentLevel = DEBUG;
    else if (level == "INFO")
        currentLevel = INFO;
    else if (level == "WARN")
        currentLevel = WARN;
    else if (level == "ERROR")
        currentLevel = ERROR;
    else
    {
        currentLevel = INFO;
        LOG_WARN("set log level:%s not found, current level:INFO", level.c_str());
        return;
    }
    LOG_INFO("set log level:%s success", level.c_str());
}

std::string Logger::levelToString(LogLevel level)
{
    static const char* levelStrings[] = {"DEBUG", "INFO", "WARN", "ERROR"};
    return levelStrings[level];
}

void Logger::log(LogLevel level, const char* format, ...)
{
    if (level < currentLevel)
        return;

    const int BUFFER_SIZE = 1024;
    char buffer[BUFFER_SIZE];

    va_list args;
    va_start(args, format);
    vsnprintf(buffer, BUFFER_SIZE, format, args);
    va_end(args);

    std::string message(buffer);

    // 获取当前时间等信息
    std::string logMessage = GetCurrentTime() + "[" + levelToString(level) + "] " + message + "\n";
    
    std::lock_guard<std::mutex> lock(logMutex);
    
    // 添加线程ID
    std::ostringstream oss;
    oss << "[Thread " << std::this_thread::get_id() << "] ";
    logMessage = oss.str() + logMessage;
    
    printf("%s", logMessage.c_str());
}
