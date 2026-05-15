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
#ifndef USER_LOG_H_
#define USER_LOG_H_

#define COLOR_LOG                   1
#define FORMAT_LOG                  1

#ifndef NDEBUG
#define DB_ERROR
#define DB_WARN
#define DB_INFO
#define DB_DEBUG
#define DB_MSG
#else
#define DB_ERROR
#define DB_WARN
#undef DB_INFO
#undef DB_DEBUG
#undef DB_MSG
#endif


#ifdef USE_STD_LOG
#include <log/std_log.h>

#ifdef DB_ERROR
#define db_error(fmt, arg...) \
    do { \
        ALOGE(FMT_COLOR_FG(LIGHT, RED) "<%s:%d> " XPOSTO(90) FMT_DEFAULT fmt, \
                __FUNCTION__, __LINE__, ##arg); \
    } while(0)
#else
#define db_error(fmt, arg...)
#endif

#ifdef DB_WARN
#define db_warn(fmt, arg...) \
    do { \
        ALOGW(FMT_COLOR_FG(LIGHT, YELLOW) "<%s:%d> " XPOSTO(90) FMT_DEFAULT fmt, \
                __FUNCTION__, __LINE__, ##arg); \
    } while(0)
#else
#define db_warn(fmt, arg...)
#endif

#ifdef DB_INFO
#define db_info(fmt, arg...) \
    do { \
        ALOGI(FMT_COLOR_FG(LIGHT, GREEN) "<%s:%d> " XPOSTO(90) FMT_DEFAULT fmt, \
                __FUNCTION__, __LINE__, ##arg); \
    } while(0)
#else
#define db_info(fmt, arg...)
#endif

#ifdef DB_DEBUG
#define db_debug(fmt, arg...) \
    do { \
        ALOGD(FMT_COLOR_FG(LIGHT, BLUE) "<%s:%d> " XPOSTO(90) FMT_DEFAULT fmt, \
                __FUNCTION__, __LINE__, ##arg); \
    } while(0)
#else
#define db_debug(fmt, arg...)
#endif

#ifdef DB_MSG
#define db_msg(fmt, arg...) \
    do { \
        ALOGV(FMT_COLOR_FG(LIGHT, WRITE) "<%s:%d> " XPOSTO(90) FMT_DEFAULT fmt, \
                __FUNCTION__, __LINE__, ##arg); \
    } while(0)
#else
#define db_msg(fmt, arg...)
#endif
// USE_STD_LOG
#else
#include <log/log.h>

#ifdef DB_FATAL
#define db_fatal(fmt, arg...) \
    do { \
        GLOG_PRINT(_GLOG_FATAL, fmt, ##arg); \
    } while(0)
#else
#define db_fatal(fmt, arg...)
#endif

#ifdef DB_ERROR
#define db_error(fmt, arg...) \
    do { \
        GLOG_PRINT(_GLOG_ERROR, fmt, ##arg); \
    } while(0)
#else
#define db_error(fmt, arg...)
#endif

#ifdef DB_WARN
#define db_warn(fmt, arg...) \
    do { \
        GLOG_PRINT(_GLOG_WARN, fmt, ##arg); \
    } while(0)
#else
#define db_warn(fmt, arg...)
#endif

#ifdef DB_INFO
#define db_info(fmt, arg...) \
    do { \
        GLOG_PRINT(_GLOG_INFO, fmt, ##arg); \
    } while(0)
#else
#define db_info(fmt, arg...)
#endif

#ifdef DB_DEBUG
#define db_debug(fmt, arg...) \
    do { \
        GLOG_PRINT(_GLOG_INFO, fmt, ##arg); \
    } while(0)
#else
#define db_debug(fmt, arg...)
#endif

#ifdef DB_MSG
#define db_msg(fmt, arg...) \
    do { \
        GLOG_PRINT(_GLOG_INFO, fmt, ##arg); \
    } while(0)
#else
#define db_msg(fmt, arg...)
#endif

#endif

#endif
