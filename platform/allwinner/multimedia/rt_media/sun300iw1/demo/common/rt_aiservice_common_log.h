/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef _RT_AISERVICE_COMMON_LOG_H_
#define _RT_AISERVICE_COMMON_LOG_H_

#include "rt_aiservice_common_log_level.h"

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

extern RT_AISERVICE_COMMON_LOG_LEVEL_TYPE gRtAiserviceCommonGlobalLogLevel;

#if (CONFIG_LOG_TOOL == LOG_TOOL_GLOG)

#include <glogCWrapper/log.h>

#define _PLATLOG(grantLogLevel, level, fmt, arg...)  \
        do { \
            if (grantLogLevel <= gRtAiserviceCommonGlobalLogLevel) \
            { \
                GLOG_PRINT(level, fmt, ##arg); \
            } \
        } while (0)

#define aw_loge(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_ERROR, _GLOG_ERROR, fmt, ##arg)
#define aw_logw(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_WARN, _GLOG_WARN, fmt, ##arg)
#define aw_logd(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_DEBUG, _GLOG_INFO, fmt, ##arg)
#define aw_logv(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_VERBOSE, _GLOG_INFO, fmt, ##arg)

#elif (CONFIG_LOG_TOOL == LOG_TOOL_PRINTF)

#include <stdio.h>
#include <string.h>

#define StripFileName(s) (strrchr(s, '/')?(strrchr(s, '/')+1):s)

#define _PLATLOG(mppLogLevel, strLevel, fmt, arg...) \
    do { \
        if(mppLogLevel <= gRtAiserviceCommonGlobalLogLevel) \
        { \
            printf("%s %s:%d <%s> " fmt "\n", strLevel, StripFileName(__FILE__), __LINE__, __FUNCTION__, ##arg); \
        } \
    } while(0)

#define aw_loge(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_ERROR, "E", fmt, ##arg)
#define aw_logw(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_WARN, "W", fmt, ##arg)
#define aw_logd(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_DEBUG, "D", fmt, ##arg)
#define aw_logv(fmt, arg...) _PLATLOG(RT_AISERVICE_COMMON_LOG_LEVEL_VERBOSE, "V", fmt, ##arg)

#else
    #error "invalid configuration of LOG_TOOL."
#endif

#ifdef __cplusplus
}
#endif

#endif  /* _RT_AISERVICE_COMMON_LOG_H_ */

