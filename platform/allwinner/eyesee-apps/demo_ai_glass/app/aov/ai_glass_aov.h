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
#ifndef __DEMO_AOV_H__
#define __DEMO_AOV_H__

#include <base_list.h>

#include "utils/include/option.h"
#include "utils/include/demo_aov_mux.h"
#include "video_source/base/include/video_source.h"
#include "video_encode/base/include/video_encode.h"

#ifdef __cplusplus
extern "C" {
#endif

#define COLOR_RED "\033[31m"
#define COLOR_GREEN "\033[32m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_BLUE "\033[34m"

#define BG_RED "\033[41m"
#define BG_GREEN "\033[42m"
#define BG_YELLOW "\033[43m"
#define BG_BLUE "\033[44m"

#define COLOR_RESET "\033[0m"

#define log_info(fmt, ...) printf(COLOR_BLUE "[AOV INFO]: " fmt COLOR_RESET, ##__VA_ARGS__)
#define log_debug(fmt, ...) printf(COLOR_GREEN "[AOV DEBUG]: " fmt COLOR_RESET, ##__VA_ARGS__)
#define log_warn(fmt, ...) printf(COLOR_YELLOW "[AOV WARN]: " fmt COLOR_RESET, ##__VA_ARGS__)
#define log_error(fmt, ...) printf(COLOR_RED "[AOV ERROR]: " fmt COLOR_RESET, ##__VA_ARGS__)

#define log_info_b(fmt, ...)  printf(BG_BLUE "[AOV INFO]: " fmt COLOR_RESET, ##__VA_ARGS__)
#define log_debug_b(fmt, ...) printf(BG_GREEN "[AOV DEBUG]: " fmt COLOR_RESET, ##__VA_ARGS__)
#define log_warn_b(fmt, ...)  printf(BG_YELLOW "[AOV WARN]: " fmt COLOR_RESET, ##__VA_ARGS__)
#define log_error_b(fmt, ...) printf(BG_RED "[AOV ERROR]: " fmt COLOR_RESET, ##__VA_ARGS__)

	enum CAMERA_POWER_MODE {
		CAMERA_POWER_MODE_3V3_KEEP = 1,
		CAMERA_POWER_MODE_3V3_DOWN,
	};

	struct aov_demo_context {
		volatile int task_exit;
		pthread_t task_trd;

		struct aov_demo_config config;
		struct video_source *video_source;
		struct video_encode *video_encode;

		int algo_detected;
		unsigned long long algo_detected_timestamp;
		time_t prev_timestamp;

		pthread_mutex_t lock;
		volatile int aov_vedio_swap_flag; //0 is AOV, 1 is vedio
	};

#ifdef __cplusplus
}
#endif

#endif
