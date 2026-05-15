#ifndef _LIBUAPI_LOG_LEVEL_H_
#define _LIBUAPI_LOG_LEVEL_H_

#ifdef __cplusplus
extern "C" {
#endif

//expose to user to set global log level.
typedef enum LIBUAPI_LOG_LEVEL_TYPE
{
    LIBUAPI_LOG_LEVEL_CLOSE = 0,
    LIBUAPI_LOG_LEVEL_ERROR = 1,
    LIBUAPI_LOG_LEVEL_WARN = 2,
    LIBUAPI_LOG_LEVEL_DEBUG = 3,
    LIBUAPI_LOG_LEVEL_VERBOSE = 4,
}LIBUAPI_LOG_LEVEL_TYPE;

void libuapi_SetLogLevel(LIBUAPI_LOG_LEVEL_TYPE eLogLevel);
LIBUAPI_LOG_LEVEL_TYPE libuapi_GetLogLevel();

#ifdef __cplusplus
}
#endif

#endif  /* _LIBUAPI_LOG_LEVEL_H_ */

