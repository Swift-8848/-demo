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
#ifndef __SAMPLE_MUXER_MULTI_STREAM_H__
#define __SAMPLE_MUXER_MULTI_STREAM_H__

#include <mm_common.h>
#include <mm_comm_video.h>
#include <mm_comm_vi.h>
#include <mm_comm_venc.h>
#include <mm_comm_mux.h>
#include <mm_comm_sys.h>
#include <tsemaphore.h>
#include "tmessage.h"

#define MAX_FILE_PATH_SIZE      (256)
#define MAX_STREAM_NUM          (4)
#define MsgQueue_Stop           (-1)

struct sample_muxer_multi_stream_cmdline
{
    char config_file[MAX_FILE_PATH_SIZE];
};

struct sample_muxer_multi_stream_config
{
    int vi_dev;
    int isp_dev;
    int cap_width;
    int cap_height;
    int cap_framerate;
    PIXEL_FORMAT_E cap_format;
    int vi_bufnum;
    int enable_wdr;

    int enc_online_enable;
    int enc_online_share_bufnum;
    PAYLOAD_TYPE_E enc_type;
    int enc_width;
    int enc_height;
    int enc_framerate;
    int enc_bitrate;
    int enc_rcmode;
    int encpp_enable;
    int isp_ve_linkage;
    PIXEL_FORMAT_E enc_ve_ref_frame_lbc;
    int enc_key_framerate;
};

struct sample_muxer_multi_stream_stream
{
    int stream_valid;
    struct sample_muxer_multi_stream_config stream_config;

    VI_DEV vi_dev;
    ISP_DEV isp_dev;
    VI_CHN vi_chn;
    VI_ATTR_S vi_attr;

    VENC_CHN ve_chn;
    VENC_CHN_ATTR_S ve_chn_attr;
    VENC_RC_PARAM_S ve_rc_param;
    VencHeaderData ve_spspps_info;
};

struct sample_muxer_multi_stream_context
{
    struct sample_muxer_multi_stream_cmdline cmdline;

    int stream_num;
    struct sample_muxer_multi_stream_stream stream[MAX_STREAM_NUM];
    int test_duration;
    int video_file_duration;
    int video_file_max_cnt;
    int video_file_cnt;
    char video_dst_file[MAX_FILE_PATH_SIZE];

    MUX_CHN mux_chn;
    MUX_CHN_ATTR_S mux_chn_attr;
    cdx_sem_t sem_exit;
    message_queue_t msg_queue;
    pthread_t msg_queue_trd;
};

#endif
