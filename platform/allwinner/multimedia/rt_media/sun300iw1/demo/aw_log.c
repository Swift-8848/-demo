#include "aw_log.h"

AW_LOG_LEVEL_TYPE gAWGlobalLogLevel = AW_LOG_LEVEL_DEBUG;

void demo_SetLogLevel(AW_LOG_LEVEL_TYPE eLogLevel)
{
    gAWGlobalLogLevel = eLogLevel;
}

AW_LOG_LEVEL_TYPE demo_GetLogLevel()
{
    return gAWGlobalLogLevel;
}

