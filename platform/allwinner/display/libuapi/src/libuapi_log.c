#include "libuapi_log.h"

LIBUAPI_LOG_LEVEL_TYPE gLibuapiGlobalLogLevel = LIBUAPI_LOG_LEVEL_WARN;

void libuapi_SetLogLevel(LIBUAPI_LOG_LEVEL_TYPE eLogLevel)
{
    gLibuapiGlobalLogLevel = eLogLevel;
}

LIBUAPI_LOG_LEVEL_TYPE libuapi_GetLogLevel()
{
    return gLibuapiGlobalLogLevel;
}

