#include <time.h>

inline std::string GetCurrentTime()
{
    time_t nowTime = time(NULL);
    struct tm localTm;
    // 使用 localtime_r以确保线程安全
    localtime_r(&nowTime, &localTm);
    char buffer[20];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
            localTm.tm_year + 1900, localTm.tm_mon + 1, localTm.tm_mday,
            localTm.tm_hour, localTm.tm_min, localTm.tm_sec);
    return std::string(buffer);
}
