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
#ifndef SEC_Debug_h
#define SEC_Debug_h

#ifdef __cplusplus
extern "C" {
#endif				/* __cplusplus */

#define  ALOGV LOGV
#define  ALOGD LOGD
#define  ALOGI LOGI
#define  ALOGW LOGW
#define  ALOGE LOGE

#undef LOG_TAG
#define LOG_TAG "sec_key"

#if 0

#define LOGV(...)   ((void)0)
#define LOGD(...)   ((void)0)
#define LOGI(...)   ((void)0)
#define LOGW(...)   ((void)0)
#define LOGE(...)   ((void)0)
#define LOGH
#define LOGHD
#define LOGS

#else
#ifndef __OS_ANDROID
#include <stdio.h>

#ifndef LOG_NDEBUG
#define LOG_NDEBUG 1
#endif

#if LOG_NDEBUG
#define LOGV(...)   ((void)0)
#else
#define LOGV(...) do {((void)printf("V/" LOG_TAG ": "));         \
			((void)printf("(%d) ", __LINE__));      \
			((void)printf(__VA_ARGS__));          \
			((void)printf("\n")); } \
			while (0)
#endif

#define LOGD(...) do {((void)printf("D/" LOG_TAG ": "));         \
			((void)printf("(%d) ", __LINE__));      \
			((void)printf(__VA_ARGS__));          \
			((void)printf("\n")); } \
			while (0)

#define LOGI(...) do {((void)printf("I/" LOG_TAG ": "));         \
			((void)printf("(%d) ", __LINE__));      \
			((void)printf(__VA_ARGS__));          \
			((void)printf("\n")); } \
			while (0)

#define LOGW(...) do {((void)printf("W/" LOG_TAG ": "));         \
			((void)printf("(%d) ", __LINE__));      \
			((void)printf(__VA_ARGS__));          \
			((void)printf("\n")); } \
			while (0)

#define LOGE(...) do {((void)printf("E/" LOG_TAG ": "));         \
			((void)printf("(%d) ", __LINE__));      \
			((void)printf(__VA_ARGS__));          \
			((void)printf("\n")); } \
			while (0)

#if LOG_NDEBUG
#define LOGH
#define LOGHD
#else
#define LOGH printf("H/%s line:%d\n", __FILE__, __LINE__)
#define LOGHD printf("H/%s line:%d\n", __FILE__, __LINE__)
#endif

#if LOG_NDEBUG
#define LOGS
#else
#define LOGS printf("\n\n\n\n !!!!!!!!!!!!!!!!!!!! %s %s() line:%d !!!!!!!!!!!!!!!!!!!!\n\n\n\n", __FILE__, __FUNCTION__, __LINE__)
#endif

#else

#include <utils/Log.h>

#if LOG_NDEBUG
#define LOGH
#define LOGHD
#else
#define LOGH LOGV("H/%s line:%d\n", __FILE__, __LINE__)
#define LOGHD LOGD("H/%s line:%d\n", __FILE__, __LINE__)
#endif

#if LOG_NDEBUG
#define LOGS
#else
#define LOGS LOGV("\n\n\n\n !!!!!!!!!!!!!!!!!!!! %s %s() line:%d !!!!!!!!!!!!!!!!!!!!\n\n\n\n", __FILE__, __FUNCTION__, __LINE__)
#endif

#endif

#endif

#ifdef __cplusplus
}
#endif				/* __cplusplus */
#endif
