#ifndef _VOL_LOG_H
#define _VOL_LOG_H

#include <stdio.h>

#define VERBOSE 0
#define DEBUG 1

#ifdef __cplusplus
extern "C" {
#endif

#if VERBOSE > 0
#define RTCL_LOGV(fmt, arg...) printf("[V][%s:%d] " fmt, __func__, __LINE__, ##arg)
#else
#define RTCL_LOGV(fmt, arg...)
#endif

#if DEBUG > 0
#define RTCL_LOGD(fmt, arg...) printf("[D][%s:%d] " fmt, __func__, __LINE__, ##arg)
#else
#define RTCL_LOGD(fmt, arg...)
#endif

#define RTCL_LOGI(fmt, arg...) printf("[I][%s:%d] " fmt, __func__, __LINE__, ##arg)

#define RTCL_LOGW(fmt, arg...) printf("[W][%s:%d] " fmt, __func__, __LINE__, ##arg)

#define RTCL_LOGE(fmt, arg...) printf("[E][%s:%d] " fmt, __func__, __LINE__, ##arg)

#ifdef __cplusplus
}
#endif

#endif  // _VOL_LOG_H