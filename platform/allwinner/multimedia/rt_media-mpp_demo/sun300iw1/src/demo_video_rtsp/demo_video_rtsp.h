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
#ifndef __DEMO_VIDEO_RTSP_H__
#define __DEMO_VIDEO_RTSP_H__

#include <semaphore.h>
#include <sys/time.h>

#include <plat_log.h>
#include <mpi_sys.h>
#include <mm_common.h>
#include <mpi_ai.h>
#include <mpi_ao.h>
#include <media_common.h>
#include <media_common_aio.h>

#include "AW_VideoInput_API.h"
#include "rtsp_server.h"
#include "rt_motion_pdet.h"
#include "rt_motion_detect_common.h"

#define VE_VBV_CACHE_TIME                 (4)  // unit:seconds, exp:1,2,3,4...
#define DEMO_VIDEO_RTSP_MAX_OBJ_NUM       (6)
#define DEMO_VIDEO_RTSP_VBV_THRESH_SIZE   (600*1024)

#define MAX_FILE_PATH_SIZE  (256)

struct demo_video_rtsp_config {
    int enable;
    int rtsp_id;
    int id;
    RTSP_NET_TYPE rtsp_net_type;
};

struct motion_detect_zone_info
{
    int left_up_x;
    int left_up_y;
    int left_bottom_x;
    int left_bottom_y;
    int right_bottom_x;
    int right_bottom_y;
    int right_up_x;
    int right_up_y;
};

struct demo_video_rtsp_obj {
    VencMotionSearchParam motion_search_param;
    VencMotionSearchResult motion_result;
    unsigned char *buf;
    char save_file_name[MAX_FILE_PATH_SIZE];
    int save_file_duration;
    int save_file_cnt;
    int save_file_cur_cnt;
    FILE *fp;
    int file_start;
    uint64_t base_pts;
    int buf_len;
    int data_len;
    struct demo_video_rtsp_config config;
    void (*send_to_rtsp)(void *thiz, const AWVideoInput_StreamInfo* stream_info);
};

struct audio_test_context {
    int capture_sample_rate;
    int capture_bit_width;
    char capture_save_file[MAX_FILE_PATH_SIZE];
    int capture_save_file_duration;
    int capture_save_file_max_cnt;
    int playback_volume;
    char playback_file[MAX_FILE_PATH_SIZE];

    int ai_dev;
    AI_CHN ai_chn;
    AIO_ATTR_S ai_chn_attr;
    int capture_task_exit;
    int capture_task_running;
    pthread_t capture_task_trd;

    int ao_dev;
    AO_CHN ao_chn;
    int playback_task_exit;
    int playback_task_running;
    pthread_t playback_task_trd;
};

struct pdet_test_context {
    MotionPdetParam motion_pdet_param;
    int channel_id;
};

struct demo_video_rtsp_context {
    sem_t wait_sem;
    struct demo_video_rtsp_obj obj[DEMO_VIDEO_RTSP_MAX_OBJ_NUM];
    struct audio_test_context audio_test_context;
    struct pdet_test_context pdet_test_context;
    pthread_t catch_jpeg_thread;
    pthread_t pdet_test_thread;
    int mbExitFlag;
};

#endif
