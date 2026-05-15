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
/** @file

  used to test any case.

  ./demo_random
*/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/resource.h>

#define LOG_TAG "demo_random"

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_log.h"

void channel_thread_exit(int channel)
{
    aw_loge("rt_media_chn[%d] receive thread exit request", channel);
}

void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
    if (stream_info->keyframe_flag)
    {
        aw_logd("rt_media_chn[%d]: dataInfo[%p-%d,%p-%d,%p-%d], KeyFrame[%d], pts[%llu]ms", stream_info->channel_id,
            stream_info->data0, stream_info->size0, stream_info->data1, stream_info->size1, stream_info->data2,
            stream_info->size2, stream_info->keyframe_flag, stream_info->pts/1000);
    }
}

static int ChnCbImpl_AWVideoInputCallback(void *pAppData, int channel, AWVideoInput_EventType event, int nData1,
    int nData2, void *pEventData)
{
    int result = 0;
    switch(event)
    {
        case AWVideoInput_Event_DropFrame:
        {
            int nDropNum = nData1;
            aw_logd("rt_media_chn[%d] receives dropFrameNum[%d] event, need control other recorder to drop frame!", channel,
                nDropNum);
            break;
        }
        case AWVideoInput_Event_StreamReady:
        {
            aw_logd("need implement to replace Video_Input_cb");
            break;
        }
        case AWVideoInput_Event_WaitErrorExit:
        {
            aw_logd("need implement to replace Channel_Thread_exit");
            break;
        }
        default:
        {
            aw_loge("fatal error! unknown event:%d", event);
            result = -1;
            break;
        }
    }
    return result;
}

static void init_color_space(VencH264VideoSignal *pvenc_video_signal, int eColorSpace)
{
    pvenc_video_signal->video_format = DEFAULT;
    switch(eColorSpace)
    {
        case V4L2_COLORSPACE_JPEG:
        {
            pvenc_video_signal->full_range_flag = 1;
            pvenc_video_signal->src_colour_primaries = VENC_YCC;
            pvenc_video_signal->dst_colour_primaries = VENC_YCC;
            break;
        }
        case V4L2_COLORSPACE_REC709:
        {
            pvenc_video_signal->full_range_flag = 1;
            pvenc_video_signal->src_colour_primaries = VENC_BT709;
            pvenc_video_signal->dst_colour_primaries = VENC_BT709;
            break;
        }
        case V4L2_COLORSPACE_REC709_PART_RANGE:
        {
            pvenc_video_signal->full_range_flag = 0;
            pvenc_video_signal->src_colour_primaries = VENC_BT709;
            pvenc_video_signal->dst_colour_primaries = VENC_BT709;
            break;
        }
        default:
        {
            pvenc_video_signal->full_range_flag = 1;
            pvenc_video_signal->src_colour_primaries = VENC_BT709;
            pvenc_video_signal->dst_colour_primaries = VENC_BT709;
            break;
        }
    }
}

int main(int argc, char** argv)
{
    demo_SetLogLevel(AW_LOG_LEVEL_WARN);
    aw_logw("aw_demo start, network time: %lldus, monotonic time: %lldus", get_timeofday(), get_cur_time_us());

    int ret;
    VideoInputConfig config_0;
    memset(&config_0, 0, sizeof(VideoInputConfig));
    config_0.channelId = MAIN_CHANNEL_CHANNEL_ID;
    config_0.fps     = MAIN_CHANNEL_FPS;
    config_0.dst_fps = MAIN_CHANNEL_FPS;
    config_0.gop     = MAIN_CHANNEL_GOP;
    config_0.product_mode = PRODUCT_STATIC_IPC;
    config_0.mRcMode = MAIN_CHANNEL_RC_MODE;
    if (config_0.mRcMode == AW_VBR)
    {
        config_0.vbr_opt_enable = 1;
    }
    config_0.qp_range.nMinqp = MAIN_CHANNEL_I_MIN_QP;
    config_0.qp_range.nMaxqp = MAIN_CHANNEL_I_MAX_QP;
    config_0.qp_range.nMinPqp = MAIN_CHANNEL_P_MIN_QP;
    config_0.qp_range.nMaxPqp = MAIN_CHANNEL_P_MAX_QP;
    config_0.qp_range.nQpInit = MAIN_CHANNEL_INIT_QP;
    config_0.profile = VENC_H264ProfileMain;
    config_0.level   = VENC_H264Level51;
    config_0.pixelformat = RT_PIXEL_YUV420SP;
    config_0.enable_sharp = 1;
    config_0.vin_buf_num = 3;
    config_0.bonline_channel = 0;
    config_0.share_buf_num = 2;
    config_0.en_16_align_fill_data = 0;
    config_0.breduce_refrecmem = MAIN_CHANNEL_REDUCE_REFREC_MEM;
    config_0.enable_tdm_raw = 0;
    config_0.tdm_rxbuf_cnt = 0;
    aw_logd("ch%d enable_tdm_raw:%d, tdm_rxbuf_cnt:%d", config_0.channelId, config_0.enable_tdm_raw,
        config_0.tdm_rxbuf_cnt);
    init_color_space(&config_0.venc_video_signal, V4L2_COLORSPACE_REC709);

    config_0.output_mode = OUTPUT_MODE_YUV;
    config_0.width      = 1280;
    config_0.height     = 720;
    config_0.dst_width  = 1280;
    config_0.dst_height = 720;
    config_0.bitrate    = MAIN_CHANNEL_BIT_RATE*1024;
    config_0.encodeType = RT_VENC_CODEC_H264;
    config_0.drop_frame_num = 0;
    config_0.enable_wdr = 0;
    config_0.dma_merge_mode = DMA_STITCH_NONE;
    config_0.dma_merge_scaler_cfg.scaler_en = 0;

    config_0.enable_isp2ve_linkage = 1;
    config_0.enable_ve2isp_linkage = 1;
    if (config_0.encodeType == RT_VENC_CODEC_JPEG)
    {//mjpg
        config_0.jpg_quality = 80;
        config_0.jpg_mode = 1;
        config_0.bitrate = 12*1024*1024;
        config_0.bit_rate_range.bitRateMin = 10*1024*1024;
        config_0.bit_rate_range.bitRateMax = 14*1024*1024;
    }

    ret = AWVideoInput_Init();
    if (ret != 0)
    {
        aw_loge("fatal error! init fail!");
    }

    ret = AWVideoInput_Configure(config_0.channelId, &config_0);
    if (ret != 0)
    {
        aw_loge("fatal error! config err, exit!");
    }
    AWVideoInput_CallBack(config_0.channelId, video_stream_cb, 1);
    AWVideoInput_SetChannelCallback(config_0.channelId, ChnCbImpl_AWVideoInputCallback, NULL);
    AWVideoInput_SetChannelThreadExitCb(config_0.channelId, channel_thread_exit);
    ret = AWVideoInput_Start(config_0.channelId, 1);
    if (ret != 0)
    {
        aw_loge("fatal error! start 1 fail!");
    }
    ret = AWVideoInput_Start(config_0.channelId, 0);
    if (ret != 0)
    {
        aw_loge("fatal error! start 0 fail!");
    }
    ret = AWVideoInput_Destroy(config_0.channelId);
    if (ret != 0)
    {
        aw_loge("fatal error! destroy fail!");
    }
	aw_logd("first test done!");

    //do it again.
    config_0.output_mode = OUTPUT_MODE_STREAM;
    ret = AWVideoInput_Configure(config_0.channelId, &config_0);
    if (ret != 0)
    {
        aw_loge("fatal error! config err, exit!");
    }
    AWVideoInput_CallBack(config_0.channelId, video_stream_cb, 1);
    AWVideoInput_SetChannelCallback(config_0.channelId, ChnCbImpl_AWVideoInputCallback, NULL);
    AWVideoInput_SetChannelThreadExitCb(config_0.channelId, channel_thread_exit);
    ret = AWVideoInput_Start(config_0.channelId, 1);
    if (ret != 0)
    {
        aw_loge("fatal error! start 1 fail!");
    }
    ret = AWVideoInput_Start(config_0.channelId, 0);
    if (ret != 0)
    {
        aw_loge("fatal error! start 0 fail!");
    }
    ret = AWVideoInput_Destroy(config_0.channelId);
    if (ret != 0)
    {
        aw_loge("fatal error! destroy fail!");
    }
    aw_logd("second test done!");

    ret = AWVideoInput_DeInit();
    if (ret != 0)
    {
        aw_loge("fatal error! deinit fail!");
    }

    return 0;
}

