#include <time.h>

std::string GetCurrentTime()
{
    time_t nowTime = time(NULL);
    tm* pTm = localtime(&nowTime);
    char buffer[20];
    sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d", pTm->tm_year + 1900, pTm->tm_mon, pTm->tm_mday, 
            pTm->tm_hour, pTm->tm_min, pTm->tm_sec);
    return buffer;
}
