#ifndef _RT_AISERVICE_COMMON_LOG_LEVEL_H_
#define _RT_AISERVICE_COMMON_LOG_LEVEL_H_

#ifdef __cplusplus
extern "C" {
#endif

//expose to user to set global log level.
typedef enum RT_AISERVICE_COMMON_LOG_LEVEL_TYPE
{
    RT_AISERVICE_COMMON_LOG_LEVEL_CLOSE = 0,
    RT_AISERVICE_COMMON_LOG_LEVEL_ERROR = 1,
    RT_AISERVICE_COMMON_LOG_LEVEL_WARN = 2,
    RT_AISERVICE_COMMON_LOG_LEVEL_DEBUG = 3,
    RT_AISERVICE_COMMON_LOG_LEVEL_VERBOSE = 4,
}RT_AISERVICE_COMMON_LOG_LEVEL_TYPE;

void rt_aiservice_set_log_level(RT_AISERVICE_COMMON_LOG_LEVEL_TYPE level);
RT_AISERVICE_COMMON_LOG_LEVEL_TYPE rt_aiservice_get_log_level(void);

#ifdef __cplusplus
}
#endif

#endif  /* _RT_AISERVICE_COMMON_LOG_LEVEL_H_ */

