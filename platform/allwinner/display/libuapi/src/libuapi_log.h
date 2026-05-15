#ifndef _LIBUAPI_LOG_H_
#define _LIBUAPI_LOG_H_

#include "libuapi_log_level.h"

#ifdef __cplusplus
extern "C" {
#endif

//internal use.
#define LOG_TOOL_PRINTF 0
#define LOG_TOOL_GLOG 1

//CONFIG_LOG_TOOL must be selected through menuconfig and be defined in Makefile.
//We don't define it in source code, and we will generate a compile error to force user to do a choice in menuconfig.
#ifndef CONFIG_LOG_TOOL
    #error "invalid configuration of LOG_TOOL."
#endif

extern LIBUAPI_LOG_LEVEL_TYPE gLibuapiGlobalLogLevel;

#if (CONFIG_LOG_TOOL == LOG_TOOL_GLOG)

#include <glogCWrapper/log.h>

#define _PLATLOG(grantLogLevel, level, fmt, arg...)  \
        do { \
            if (grantLogLevel <= gLibuapiGlobalLogLevel) \
            { \
                GLOG_PRINT(level, fmt, ##arg); \
            } \
        } while (0)

#define aw_loge(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_ERROR, _GLOG_ERROR, fmt, ##arg)
#define aw_logw(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_WARN, _GLOG_WARN, fmt, ##arg)
#define aw_logd(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_DEBUG, _GLOG_INFO, fmt, ##arg)
#define aw_logv(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_VERBOSE, _GLOG_INFO, fmt, ##arg)

#elif (CONFIG_LOG_TOOL == LOG_TOOL_PRINTF)

#include <stdio.h>
#include <string.h>

#define StripFileName(s) (strrchr(s, '/')?(strrchr(s, '/')+1):s)

#define _PLATLOG(mppLogLevel, strLevel, fmt, arg...) \
    do { \
        if(mppLogLevel <= gLibuapiGlobalLogLevel) \
        { \
            printf("%s %s:%d <%s> " fmt "\n", strLevel, StripFileName(__FILE__), __LINE__, __FUNCTION__, ##arg); \
        } \
    } while(0)

#define aw_loge(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_ERROR, "E", fmt, ##arg)
#define aw_logw(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_WARN, "W", fmt, ##arg)
#define aw_logd(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_DEBUG, "D", fmt, ##arg)
#define aw_logv(fmt, arg...) _PLATLOG(LIBUAPI_LOG_LEVEL_VERBOSE, "V", fmt, ##arg)

#else
    #error "invalid configuration of LOG_TOOL."
#endif

#ifdef __cplusplus
}
#endif

#endif  /* _LIBUAPI_LOG_H_ */

