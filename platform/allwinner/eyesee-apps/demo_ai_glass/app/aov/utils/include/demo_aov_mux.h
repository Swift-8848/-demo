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
#ifndef __DEMO_AOV_MUX_H__
#define __DEMO_AOV_MUX_H__

enum RECORD_TYPE {
	RECORD_TYPE_FRAMELOOP = 0,
	RECORD_TYPE_TIMELAPSE,
	RECORD_TYPE_NORMAL,
};

#define MAX_FILE_PATH_SIZE (128)
struct demo_aov_mux_config {
	int width;
	int height;
	int framerate;
	int max_key_interval;
	int file_duration;
	int ongoing_duration;
	int max_cache_len;

	char aov_demo_file[MAX_FILE_PATH_SIZE];
	char aov_demo_subdirName[MAX_FILE_PATH_SIZE];
	char aov_demo_filePath[MAX_FILE_PATH_SIZE];

	enum RECORD_TYPE record_type;
	int (*release_stream_callback)(void *stream);
	void (*request_idr_frame)(void);
};

int demo_aov_mux_init(struct demo_aov_mux_config *config);
int demo_aov_mux_destroy(void);
int demo_aov_mux_add_stream(void *stream);
void demo_aov_mux_check_cache(int algo_detected);
int demo_aov_mux_wait_complete(int timeout);
void demo_aov_mux_set_spspps(void *info);
void demo_aov_mux_dump_cache_info(void);

#endif
