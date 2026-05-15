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
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/time.h>
#include <sys/prctl.h>
#include <errno.h>

#include "base_list.h"
#include <rt_media/AW_VideoInput_API.h>
#include "../base/include/video_source.h"
#include "../../../utils/debug/include/debug.h"

#define FRAME_BUF_LEN                              500*1024
#define MAX_VIDEO_SOURCE_RT_MEDIA_CONTEXT_NUM      16

#define UVC_REQ_BUF_NUM                            (5)

#define UVC_STREAM_VBV_BUF_SIZE                    (2*1024*1024)
#define UVC_STREAM_VBV_THRESH_SIZE                 (100*1024)
#define UVC_STREAM_BUF_NUM                         (3)
#define DUAL_STREAM_BUF_NUM                        (10)
#define DUAL_STREAM_H264_FRAMERATE                 (10)
#define DUAL_STREAM_H264_WIDTH                     (640)
#define DUAL_STREAM_H264_HEIGHT                    (360)

#define SAVE_UVC_STREAM                            (0)
#define SAVE_DUAL_STREAM                           (0)

#ifndef AWALIGN
#define AWALIGN(x,a)                               (((x)+(a)-1)&(~((a)-1)))
#endif

static FILE *out_file_0;
#if SAVE_DUAL_STREAM
static FILE *out_file_0;
static FILE *out_file_1;
#endif

struct video_source_rt_media_frame_node {
    struct video_source_frame frame;
    struct list_head list;
};

struct video_source_rt_media_frame_manager {
    int list_entry_num;
    pthread_mutex_t list_lock;
    struct list_head idle_list; //list entry: struct video_source_frame
    struct list_head ready_list;
    struct list_head using_list;

    int wait_flag;
    pthread_mutex_t wait_lock;
    pthread_cond_t condition;
};

struct video_source_rt_media_dual_stream_context {
    int channel;

    int proc_exit;
    int proc_running;
    pthread_t proc_trd;

    struct video_source_rt_media_frame_manager frame_manager;
};

struct video_source_rt_media_context
{
    int channel;

    int exit_flag;
    int proc_exit;
    int proc_running;
    pthread_t proc_trd;

    struct video_source_rt_media_frame_manager frame_manager;

    struct video_source_rt_media_dual_stream_context dual_stream;

    struct video_source_base_config base_config;
    struct video_source_extra_config extra_config;
};

struct video_source_rt_media_context_map {
    struct video_source_rt_media_context *context;
};
static struct video_source_rt_media_context_map g_context_map[16];
static int rt_media_init_cnt;

static void rt_media_init()
{
    if (!rt_media_init_cnt) {
        logd("rt media init");
        AWVideoInput_Init();
    }
    rt_media_init_cnt++;
}

static void rt_media_deinit()
{
    rt_media_init_cnt--;
    if (!rt_media_init_cnt) {
        logd("rt media deinit");
        AWVideoInput_DeInit();
    }
    if (rt_media_init_cnt < 0)
        rt_media_init_cnt = 0;
}

static void add_one_context_to_map(struct video_source_rt_media_context *context)
{
    for (int i = 0; i < MAX_VIDEO_SOURCE_RT_MEDIA_CONTEXT_NUM; i++) {
        if (!g_context_map[i].context) {
            g_context_map[i].context = context;
            break;
        }
    }
}

static void remove_one_context_from_map(struct video_source_rt_media_context *context)
{
    int find = 0;
    if (!context) {
        loge("context is null!\n");
        return;
    }
    for (int i = 0; i < MAX_VIDEO_SOURCE_RT_MEDIA_CONTEXT_NUM; i++) {
        if (g_context_map[i].context == context) {
            g_context_map[i].context = NULL;
            find = 1;
            break;
        }
    }
    if (!find)
        loge("not find context %p channel %d\n", context, context->channel);
}

static struct video_source_rt_media_context *find_one_context_from_map(int channel)
{
    for (int i = 0; i < MAX_VIDEO_SOURCE_RT_MEDIA_CONTEXT_NUM; i++) {
        if ((g_context_map[i].context && (g_context_map[i].context->channel == channel))
            || (g_context_map[i].context && (g_context_map[i].context->dual_stream.channel == channel)))
            return g_context_map[i].context;
    }
    return NULL;
}

static void init_frame_manager(struct video_source_rt_media_frame_manager *frame_manager)
{
    INIT_LIST_HEAD(&frame_manager->idle_list);
    INIT_LIST_HEAD(&frame_manager->ready_list);
    INIT_LIST_HEAD(&frame_manager->using_list);
    pthread_mutex_init(&frame_manager->list_lock, NULL);
    pthread_condattr_t cond_attr;
    pthread_condattr_init(&cond_attr);
    pthread_condattr_setclock(&cond_attr, CLOCK_MONOTONIC);
    pthread_cond_init(&frame_manager->condition, NULL);
    pthread_mutex_init(&frame_manager->wait_lock, NULL);
    for (int i = 0; i < frame_manager->list_entry_num; i++) {
        struct video_source_rt_media_frame_node *node = malloc(sizeof(*node)*2);
        if (!node)
            loge("rt-media video source frame node malloc fail!\n");
        node->frame.buf_len = FRAME_BUF_LEN;
        node->frame.buf_vir_addr = malloc(node->frame.buf_len);
        if (!node->frame.buf_vir_addr) {
            loge("malloc buffer len %d fail!\n", node->frame.buf_len);
            node->frame.buf_len = 0;
        } else {
            memset(node->frame.buf_vir_addr, 0, node->frame.buf_len);
            logv("malloc buf %p len %d\n", node->frame.buf_vir_addr, node->frame.buf_len);
        }
        list_add_tail(&node->list, &frame_manager->idle_list);
    }
}

static void deinit_frame_manager(struct video_source_rt_media_frame_manager *frame_manager)
{
    struct video_source_rt_media_frame_node *node, *tmp;
    list_for_each_entry_safe(node, tmp, &frame_manager->using_list, list) {
        list_del(&node->list);
        if (node->frame.buf_vir_addr) {
            free(node->frame.buf_vir_addr);
            node->frame.buf_vir_addr = NULL;
        }
        if (node) {
            free(node);
            node = NULL;
        }
    }
    list_for_each_entry_safe(node, tmp, &frame_manager->ready_list, list) {
        list_del(&node->list);
        if (node->frame.buf_vir_addr) {
            free(node->frame.buf_vir_addr);
            node->frame.buf_vir_addr = NULL;
        }
        if (node) {
            free(node);
            node = NULL;
        }
    }
    list_for_each_entry_safe(node, tmp, &frame_manager->idle_list, list) {
        list_del(&node->list);
        if (node->frame.buf_vir_addr) {
            free(node->frame.buf_vir_addr);
            node->frame.buf_vir_addr = NULL;
        }
        if (node) {
            free(node);
            node = NULL;
        }
    }
    pthread_mutex_destroy(&frame_manager->list_lock);
    pthread_cond_destroy(&frame_manager->condition);
    pthread_mutex_destroy(&frame_manager->wait_lock);
}

static void *dual_stream_thread(void *pThreadData)
{
    int ret = 0;
    VencInsertData InsertData;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)pThreadData;
    struct video_source_rt_media_dual_stream_context *stream = &context->dual_stream;

    char ThreadName[32];
    sprintf(ThreadName, "DualStream_%d", context->extra_config.dual_stream_vipp_dev);
    prctl(PR_SET_NAME, (unsigned long)ThreadName, 0, 0, 0);

    //usleep(1000*1000);
    //logd("start ch%d", context->extra_config.dual_stream_vipp_dev);
    //AWVideoInput_Start(context->extra_config.dual_stream_vipp_dev, 1);

    stream->proc_running = 1;
    while (1)
    {
        if (context->exit_flag || stream->proc_exit)
            break;

        pthread_mutex_lock(&stream->frame_manager.list_lock);

        if (list_empty(&stream->frame_manager.ready_list)) {
            pthread_mutex_unlock(&stream->frame_manager.list_lock);
            usleep(10*1000);
            continue;
        }

        struct video_source_rt_media_frame_node *buf;
        buf = list_first_entry(&stream->frame_manager.ready_list, struct video_source_rt_media_frame_node, list);
        if (buf)
        {
            unsigned int data_size = buf->frame.data_len;
            if (RT_MAX_INSERT_FRAME_LEN < data_size)
            {
                logw("data_size %d is more than max_frame_len %d, drop this frame!",
                    data_size, RT_MAX_INSERT_FRAME_LEN);
                buf->frame.data_len = 0;
                list_move_tail(&buf->list, &stream->frame_manager.idle_list);
                pthread_mutex_unlock(&stream->frame_manager.list_lock);
                continue;
            }

            VENC_BUF_STATUS eStatus = BUF_IDLE;
            ret = AWVideoInput_GetInsertDataBufStatus(context->extra_config.vipp, &eStatus);
            if (0 == ret)
            {
                if (BUF_IDLE == eStatus)
                {
                    memset(&InsertData, 0, sizeof(InsertData));
                    InsertData.pBuffer = buf->frame.buf_vir_addr;
                    InsertData.nDataLen = data_size;
                    InsertData.nFrameRate = DUAL_STREAM_H264_FRAMERATE;
                    logv("status:%d, buf:%p, len:%d, framerate:%d", InsertData.eStatus,
                        InsertData.pBuffer,InsertData.nDataLen, InsertData.nFrameRate);
                    ret = AWVideoInput_SetInsertData(context->extra_config.vipp, &InsertData);
                    if (0 == ret)
                    {
                        logv("insert is OK");
                        buf->frame.data_len = 0;
                        memset(buf->frame.buf_vir_addr, 0, buf->frame.data_len);
                        list_move_tail(&buf->list, &stream->frame_manager.idle_list);
                    }
                    else
                    {
                        logv("AWVideoInput_SetInsertData failed!");
                    }
                }
                else
                {
                    logv("eStatus:%d is not idle!", eStatus);
                    pthread_mutex_unlock(&stream->frame_manager.list_lock);
                    continue;
                }
            }
            else
            {
                loge("AWVideoInput_GetInsertDataBufStatus failed!");
            }
        }
        else
        {
            logw("buf is NULL!");
        }

        pthread_mutex_unlock(&stream->frame_manager.list_lock);
    }
}

static void dual_stream_video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
#if SAVE_DUAL_STREAM
    if(NULL == out_file_1)
    {
        out_file_1 = fopen("/mnt/extsd/uvc_dual_stream.h264", "wb");
        if (NULL == out_file_1)
            loge("fopen /mnt/extsd/uvc_dual_stream.h264 fail");
        else
            logd("/mnt/extsd/uvc_dual_stream.h264 open success");
    }
    if(out_file_1)
    {
        if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
        {
            fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, out_file_1);
            logv("b_insert_sps_pps:%d, sps_pps_buf:%p, sps_pps_size:%d", stream_info->b_insert_sps_pps,
                stream_info->sps_pps_buf, stream_info->sps_pps_size);
            logv("%p %d, %p %d, %p %d", stream_info->data0, stream_info->size0, stream_info->data1,
                stream_info->size1, stream_info->data2, stream_info->size2);
        }
        fwrite(stream_info->data0, 1, stream_info->size0, out_file_1);
        if (stream_info->size1)
            fwrite(stream_info->data1, 1, stream_info->size1, out_file_1);
        if (stream_info->size2)
            fwrite(stream_info->data2, 1, stream_info->size2, out_file_1);
    }
#endif

    struct video_source_rt_media_context *context = find_one_context_from_map(stream_info->channel_id);
    if (!context) {
        loge("channel %d not find context!", stream_info->channel_id);
        return;
    }
    struct video_source_rt_media_dual_stream_context *stream = &context->dual_stream;
    pthread_mutex_lock(&stream->frame_manager.list_lock);
    struct video_source_rt_media_frame_node *pBuf =
        list_first_entry_or_null(&stream->frame_manager.idle_list, struct video_source_rt_media_frame_node, list);
    if (NULL != pBuf)
    {
        if (pBuf->frame.buf_len >= stream_info->size0 + stream_info->size1 + stream_info->size2)
        {
            int data_len = 0;
            int offset = 0;
            if (stream_info->sps_pps_buf && stream_info->sps_pps_size
                && (stream_info->sps_pps_size<=pBuf->frame.buf_len))
            {
                logv("recive sps_pps[%p] len[%d] keyframe[%d]",
                    pBuf->frame.buf_vir_addr,stream_info->sps_pps_size, stream_info->keyframe_flag);
                memcpy(pBuf->frame.buf_vir_addr, stream_info->sps_pps_buf, stream_info->sps_pps_size);
                offset = stream_info->sps_pps_size;
                data_len += stream_info->sps_pps_size;
            }
            if (stream_info->data0 && stream_info->size0 && (offset+stream_info->size0<=pBuf->frame.buf_len))
            {
                memcpy(pBuf->frame.buf_vir_addr + offset, stream_info->data0, stream_info->size0);
                offset += stream_info->size0;
                data_len += stream_info->size0;
            }
            if (stream_info->data1 && stream_info->size1 && (offset+stream_info->size1<=pBuf->frame.buf_len))
            {
                memcpy(pBuf->frame.buf_vir_addr + offset, stream_info->data1, stream_info->size1);
                offset += stream_info->size1;
                data_len += stream_info->size1;
            }
            if (stream_info->data2 && stream_info->size2 && (offset+stream_info->size2<=pBuf->frame.buf_len))
            {
                memcpy(pBuf->frame.buf_vir_addr + offset, stream_info->data2, stream_info->size2);
                data_len += stream_info->size2;
            }
            pBuf->frame.data_len = data_len;
            logv("recive frame[%p] len[%d] keyframe[%d]", pBuf->frame.buf_vir_addr,
                offset + pBuf->frame.data_len, stream_info->keyframe_flag);
            list_move_tail(&pBuf->list, &stream->frame_manager.ready_list);
        }
        else
        {
            logw("fatal error! buf_len %d < data size %d",
                pBuf->frame.data_len, stream_info->size0 + stream_info->size1 + stream_info->size2);
        }
    }
    else
    {
        logw("pBuf is NULL!");
    }
    pthread_mutex_unlock(&stream->frame_manager.list_lock);
}

static int DualStreamStartCapture(struct video_source_rt_media_context *context)
{
    if (!context->extra_config.dual_stream_vipp_dev)
        context->extra_config.dual_stream_vipp_dev = context->extra_config.vipp + 4;

    context->dual_stream.channel = context->extra_config.dual_stream_vipp_dev;
    VideoInputConfig stVideoInputConfig;
    memset(&stVideoInputConfig, 0, sizeof(VideoInputConfig));
    stVideoInputConfig.channelId = context->extra_config.dual_stream_vipp_dev;
    stVideoInputConfig.encodeType = 0;
    stVideoInputConfig.output_mode = OUTPUT_MODE_STREAM;
    stVideoInputConfig.bitrate = 1*1024*1024;
    if ((stVideoInputConfig.channelId == 0) || (stVideoInputConfig.channelId == 1))
        stVideoInputConfig.pixelformat = RT_PIXEL_LBC_25X;
    else
        stVideoInputConfig.pixelformat = RT_PIXEL_YUV420SP;
    stVideoInputConfig.width = DUAL_STREAM_H264_WIDTH;
    stVideoInputConfig.height = DUAL_STREAM_H264_HEIGHT;
    stVideoInputConfig.dst_width = DUAL_STREAM_H264_WIDTH;
    stVideoInputConfig.dst_height = DUAL_STREAM_H264_HEIGHT;
    stVideoInputConfig.fps = context->base_config.framerate;
    stVideoInputConfig.dst_fps = DUAL_STREAM_H264_FRAMERATE;
    stVideoInputConfig.gop = DUAL_STREAM_H264_FRAMERATE * 2;
    stVideoInputConfig.mRcMode = AW_VBR;
    stVideoInputConfig.product_mode = PRODUCT_DOORBELL;
    stVideoInputConfig.drop_frame_num = 0;
    stVideoInputConfig.enable_wdr = 0;
    stVideoInputConfig.enable_overlay = 0;
    stVideoInputConfig.demo_start = 0;
    stVideoInputConfig.enable_sharp = 1;
    stVideoInputConfig.breduce_refrecmem = 1;
    stVideoInputConfig.profile = VENC_H264ProfileMain;
    stVideoInputConfig.level = VENC_H264Level51;
    stVideoInputConfig.qp_range.nMaxqp = 25;
    stVideoInputConfig.qp_range.nMinqp = 45;
    stVideoInputConfig.qp_range.nMaxPqp = 25;
    stVideoInputConfig.qp_range.nMinPqp = 45;
    stVideoInputConfig.qp_range.nQpInit = 37;
    stVideoInputConfig.qp_range.bEnMbQpLimit = 0;
    logv("h264 src %dx%d dst %dx%d fps:%d, dst_fps:%d, gop:%d, bitrate:%d \n", stVideoInputConfig.width, stVideoInputConfig.height,
        stVideoInputConfig.dst_width, stVideoInputConfig.dst_height, stVideoInputConfig.fps, stVideoInputConfig.dst_fps, stVideoInputConfig.gop, stVideoInputConfig.bitrate);
    AWVideoInput_Configure(context->extra_config.dual_stream_vipp_dev, &stVideoInputConfig);

    VencSuperFrameConfig mSuperConfig;
    memset(&mSuperConfig, 0, sizeof(mSuperConfig));
    mSuperConfig.eSuperFrameMode = VENC_SUPERFRAME_NONE;
    mSuperConfig.nMaxRencodeTimes = 0;
    mSuperConfig.nMaxIFrameBits  = 150*1024*8; //* 150 KB
    mSuperConfig.nMaxPFrameBits  = mSuperConfig.nMaxIFrameBits / 3;
    mSuperConfig.nMaxP2IFrameBitsRatio = 0.33;
    AWVideoInput_SetSuperFrameParam(context->extra_config.dual_stream_vipp_dev, &mSuperConfig);

    AWVideoInput_CallBack(context->extra_config.dual_stream_vipp_dev, dual_stream_video_stream_cb, 1);
    AWVideoInput_Start(context->extra_config.dual_stream_vipp_dev, 1);

    context->dual_stream.proc_exit = 0;
    pthread_create(&context->dual_stream.proc_trd, NULL, dual_stream_thread, (void *)context);

    return 0;
}

static void DualStreamStopCapture(struct video_source_rt_media_context *context)
{
    if (context->dual_stream.proc_running)
    {
        context->dual_stream.proc_exit = 1;
        context->dual_stream.proc_running = 0;
        pthread_join(context->dual_stream.proc_trd, NULL);
    }

    AWVideoInput_Start(context->extra_config.dual_stream_vipp_dev, 0);
    logd("stop channel %d", context->extra_config.dual_stream_vipp_dev);
}

static void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
#if SAVE_UVC_STREAM
    if(NULL == out_file_0)
    {
        out_file_0 = fopen("/mnt/extsd/uvc_stream.raw", "wb");
        if (NULL == out_file_0)
            loge("fopen /mnt/extsd/uvc_stream.raw fail\n");
        else
            logd("/mnt/extsd/uvc_stream.raw open success\n");
    }
    if(out_file_0)
    {
        if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
            fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, out_file_0);

        fwrite(stream_info->data0, 1, stream_info->size0, out_file_0);

        if (stream_info->size1)
            fwrite(stream_info->data1, 1, stream_info->size1, out_file_0);
        if (stream_info->size2)
            fwrite(stream_info->data2, 1, stream_info->size2, out_file_0);
    }
#endif
    int data_len = 0, offset = 0;
    struct video_source_rt_media_context *context = find_one_context_from_map(stream_info->channel_id);
    if (!context) {
        loge("not find channel %d!\n", stream_info->channel_id);
        return;
    }
    pthread_mutex_lock(&context->frame_manager.list_lock);
    struct video_source_rt_media_frame_node *node =
        list_first_entry_or_null(&context->frame_manager.idle_list, struct video_source_rt_media_frame_node, list);
    if (!node) {
        pthread_mutex_unlock(&context->frame_manager.list_lock);
        return;
    }
    if (node->frame.buf_len >= stream_info->size0 + stream_info->size1 + stream_info->size2)
    {
        if (context->base_config.format == V4L2_PIX_FMT_H264) {
            if (stream_info->keyframe_flag && stream_info->sps_pps_buf && stream_info->sps_pps_buf) {
                memcpy(node->frame.buf_vir_addr, stream_info->sps_pps_buf, stream_info->sps_pps_size);
                offset += stream_info->sps_pps_size;
                data_len += stream_info->sps_pps_size;
            }
        }
        if (stream_info->data0 && stream_info->size0)
        {
            memcpy(node->frame.buf_vir_addr + offset, stream_info->data0, stream_info->size0);
            offset += stream_info->size0;
            data_len += stream_info->size0;
        }
        if (stream_info->data1 && stream_info->size1)
        {
            memcpy(node->frame.buf_vir_addr + offset, stream_info->data1, stream_info->size1);
            offset += stream_info->size1;
            data_len += stream_info->size1;
        }
        if (stream_info->data2 && stream_info->size2)
        {
            memcpy(node->frame.buf_vir_addr + offset, stream_info->data2, stream_info->size2);
            data_len += stream_info->size2;
        }
        node->frame.data_len = data_len;
        logv("recive frame[%p] len[%d] keyframe[%d]\n",
            node->frame.buf_vir_addr, node->frame.buf_len, stream_info->keyframe_flag);
        list_move_tail(&node->list, &context->frame_manager.ready_list);
        pthread_mutex_unlock(&context->frame_manager.list_lock);

        pthread_mutex_lock(&context->frame_manager.wait_lock);
        if (context->frame_manager.wait_flag) {
            pthread_cond_signal(&context->frame_manager.condition);
            context->frame_manager.wait_flag = 0;
        }
        pthread_mutex_unlock(&context->frame_manager.wait_lock);
    }
    else
    {
        pthread_mutex_unlock(&context->frame_manager.list_lock);
        logw("fatal error! buf_len %d < data size %d\n",
            node->frame.buf_len, stream_info->size0 + stream_info->size1 + stream_info->size2);
    }
}

static void *get_yuv_frame_thread(void *pThreadData)
{
    int ret = 0;
    VideoYuvFrame stVideoYuvFrame;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)pThreadData;

    char ThreadName[32];
    sprintf(ThreadName, "getYUV_%d", context->extra_config.vipp);
    prctl(PR_SET_NAME, (unsigned long)ThreadName, 0, 0, 0);

    context->proc_running = 1;
    while (1)
    {
        if (context->exit_flag || context->proc_exit)
            break;

        memset(&stVideoYuvFrame, 0, sizeof(VideoYuvFrame));
        ret = AWVideoInput_GetYuvFrame(context->extra_config.vipp, &stVideoYuvFrame);
        if (ret) {
            usleep(20*1000);
            continue;
        }

        pthread_mutex_lock(&context->frame_manager.list_lock);
        struct video_source_rt_media_frame_node *pBuf =
            list_first_entry_or_null(&context->frame_manager.idle_list, struct video_source_rt_media_frame_node, list);
        if (!pBuf) {
            pthread_mutex_unlock(&context->frame_manager.list_lock);
            AWVideoInput_ReleaseYuvFrame(context->extra_config.vipp, &stVideoYuvFrame);
            continue;
        }
        if (context->base_config.format == V4L2_PIX_FMT_YUYV) {
            int len = stVideoYuvFrame.widht * stVideoYuvFrame.height;
            int i = 0, j = 0, k = 0;
            unsigned char *nv16_y_dat = stVideoYuvFrame.virAddr[0];
            unsigned char *nv16_c_dat = stVideoYuvFrame.virAddr[1];
            unsigned char *yuyv_dat = pBuf->frame.buf_vir_addr;
            for (i = 0; i < len*2; i++) {
                if (i % 2 == 0)
                    yuyv_dat[i] = nv16_y_dat[j++];
                else
                    yuyv_dat[i] = nv16_c_dat[k++];
            }
            pBuf->frame.data_len = len*2;
        } else if (context->base_config.format == V4L2_PIX_FMT_NV12) {
            int len = stVideoYuvFrame.widht * stVideoYuvFrame.height;
            memcpy(pBuf->frame.buf_vir_addr, stVideoYuvFrame.virAddr[0], len);
            memcpy(pBuf->frame.buf_vir_addr + len, stVideoYuvFrame.virAddr[1], len / 2);
            pBuf->frame.data_len = len*3/2;
        } else
            loge("invalid foramt 0x%x!", context->base_config.format);
        list_move_tail(&pBuf->list, &context->frame_manager.ready_list);
        pthread_mutex_unlock(&context->frame_manager.list_lock);
        pthread_mutex_lock(&context->frame_manager.wait_lock);
        if (context->frame_manager.wait_flag) {
            pthread_cond_signal(&context->frame_manager.condition);
            context->frame_manager.wait_flag = 0;
        }
        pthread_mutex_unlock(&context->frame_manager.wait_lock);
        AWVideoInput_ReleaseYuvFrame(context->extra_config.vipp, &stVideoYuvFrame);
    }
}

static int StartCapture(struct video_source_rt_media_context *context)
{
    int ret = 0;
    int nEncType = 0;

    if ((context->extra_config.dual_stream) && (context->base_config.format != V4L2_PIX_FMT_MJPEG)) {
        logw("DualStreamPkg only for MJPEG, %d is not support, reset mEnableDualStreamPkg=0",
            context->base_config.format);
        context->extra_config.dual_stream = 0;
    }

    context->channel = context->extra_config.vipp;
    VideoInputConfig stVideoInputConfig;
    memset(&stVideoInputConfig, 0, sizeof(VideoInputConfig));
    stVideoInputConfig.channelId = context->extra_config.vipp;
    switch (context->base_config.format)
    {
        case V4L2_PIX_FMT_H264:
            stVideoInputConfig.encodeType = 0;
            stVideoInputConfig.output_mode = OUTPUT_MODE_STREAM;
            stVideoInputConfig.bitrate = context->extra_config.bitrate*1024*1024;
            if ((stVideoInputConfig.channelId == 0) || (stVideoInputConfig.channelId == 1))
	        stVideoInputConfig.pixelformat = RT_PIXEL_LBC_25X;
            else
                stVideoInputConfig.pixelformat = RT_PIXEL_YUV420SP;
            break;
        case V4L2_PIX_FMT_MJPEG:
            stVideoInputConfig.encodeType = 1;
            stVideoInputConfig.jpg_quality = 30;
            stVideoInputConfig.jpg_mode = 1;
            stVideoInputConfig.bitrate = context->extra_config.bitrate*1024*1024;
            stVideoInputConfig.bit_rate_range.bitRateMin = context->extra_config.bitrate*1024*1024;
            stVideoInputConfig.bit_rate_range.bitRateMax = context->extra_config.bitrate*1024*1024;
            stVideoInputConfig.bit_rate_range.fRangeRatioTh = 0;
            stVideoInputConfig.bit_rate_range.nQualityTh = 0;
            stVideoInputConfig.bit_rate_range.nQualityStep[0] = 5;
            stVideoInputConfig.bit_rate_range.nQualityStep[1] = 5;
            stVideoInputConfig.bit_rate_range.nSubQualityDelay = 0;
            stVideoInputConfig.bit_rate_range.nAddQualityDelay = 5;
            stVideoInputConfig.bit_rate_range.nMinQuality = 20;
            stVideoInputConfig.bit_rate_range.nMaxQuality = 80;
            stVideoInputConfig.output_mode = OUTPUT_MODE_STREAM;
            if ((stVideoInputConfig.channelId == 0) || (stVideoInputConfig.channelId == 1))
                stVideoInputConfig.pixelformat = RT_PIXEL_LBC_25X;
            else
                stVideoInputConfig.pixelformat = RT_PIXEL_YUV420SP;
            break;
        case V4L2_PIX_FMT_YUYV:
            stVideoInputConfig.encodeType = 0;
            stVideoInputConfig.output_mode = OUTPUT_MODE_YUV;
            stVideoInputConfig.bitrate = 0;
            stVideoInputConfig.pixelformat = RT_PIXEL_YUV422SP;
            break;
        case V4L2_PIX_FMT_NV12:
            stVideoInputConfig.encodeType = 0;
            stVideoInputConfig.output_mode = OUTPUT_MODE_YUV;
            stVideoInputConfig.bitrate = 0;
            stVideoInputConfig.pixelformat = RT_PIXEL_YUV420SP;
            break;
        default:
            logw("unsupport encode type[0x%x], use default MJPEG\n", context->base_config.format);
            stVideoInputConfig.encodeType = 1;
            stVideoInputConfig.output_mode = OUTPUT_MODE_STREAM;
            break;
    }
    stVideoInputConfig.fps = context->base_config.framerate;
    stVideoInputConfig.gop = context->base_config.framerate * 2;
    stVideoInputConfig.mRcMode = AW_VBR;
    stVideoInputConfig.product_mode = PRODUCT_DOORBELL;
    stVideoInputConfig.drop_frame_num = 0;
    stVideoInputConfig.enable_wdr = 0;
    stVideoInputConfig.enable_overlay = 0;
    stVideoInputConfig.demo_start = 0;
    stVideoInputConfig.enable_sharp = 1;
    stVideoInputConfig.breduce_refrecmem = 0;
    if (stVideoInputConfig.enable_sharp)
    {
        stVideoInputConfig.width = context->base_config.width;
        stVideoInputConfig.height = context->base_config.height;
    }
    else
    {
        stVideoInputConfig.width = context->base_config.width;
        stVideoInputConfig.height = context->base_config.height;
    }
    stVideoInputConfig.dst_width = context->base_config.width;
    stVideoInputConfig.dst_height = context->base_config.height;
    logv("encpp:%d, %dx%d -> %dx%d\n", stVideoInputConfig.enable_sharp, stVideoInputConfig.width,
        stVideoInputConfig.height, stVideoInputConfig.dst_width, stVideoInputConfig.dst_height);
    if (0 == stVideoInputConfig.encodeType && stVideoInputConfig.output_mode == OUTPUT_MODE_STREAM) // h264
    {
        stVideoInputConfig.profile = VENC_H264ProfileMain;
        stVideoInputConfig.level = VENC_H264Level51;
        stVideoInputConfig.qp_range.nMinqp = 25;
        stVideoInputConfig.qp_range.nMaxqp = 45;
        stVideoInputConfig.qp_range.nMinPqp = 25;
        stVideoInputConfig.qp_range.nMaxPqp = 45;
        stVideoInputConfig.qp_range.nQpInit = 37;
        stVideoInputConfig.qp_range.bEnMbQpLimit = 0;
    }
    stVideoInputConfig.enable_isp2ve_linkage = 1;
    stVideoInputConfig.enable_ve2isp_linkage = 1;
    stVideoInputConfig.vbv_buf_size = UVC_STREAM_VBV_BUF_SIZE;
    stVideoInputConfig.vbv_thresh_size = UVC_STREAM_VBV_THRESH_SIZE;
    stVideoInputConfig.venc_video_signal.full_range_flag = 1;
    stVideoInputConfig.venc_video_signal.src_colour_primaries = VENC_BT709;
    stVideoInputConfig.venc_video_signal.dst_colour_primaries = VENC_BT709;
    AWVideoInput_Configure(context->channel, &stVideoInputConfig);

    if (OUTPUT_MODE_STREAM == stVideoInputConfig.output_mode)
    {
        AWVideoInput_CallBack(context->channel, video_stream_cb, 1);
    }

    if (stVideoInputConfig.encodeType == RT_VENC_CODEC_H264
        && stVideoInputConfig.output_mode == OUTPUT_MODE_STREAM) {
        VencH264VideoTiming timing;
        memset(&timing, 0, sizeof(timing));
        timing.fixed_frame_rate_flag = 1;
        timing.num_units_in_tick = 1000;
        timing.time_scale = timing.num_units_in_tick * stVideoInputConfig.dst_fps * 2;
        AWVideoInput_SetH264VideoTiming(context->channel, &timing);
    } else if (stVideoInputConfig.encodeType == RT_VENC_CODEC_H265
        && stVideoInputConfig.output_mode == OUTPUT_MODE_STREAM) {
        VencH265TimingS timing;
        memset(&timing, 0, sizeof(timing));
        timing.timing_info_present_flag = 1;
        timing.num_units_in_tick = 1000;
        timing.time_scale = timing.num_units_in_tick * stVideoInputConfig.dst_fps;
        timing.num_ticks_poc_diff_one = timing.num_units_in_tick;
        AWVideoInput_SetH265VideoTiming(context->channel, &timing);
    }

    if (context->extra_config.rotate)
        AWVideoInput_SetRotate(context->channel, context->extra_config.rotate);

    AWVideoInput_Start(context->channel, 1);

    if (stVideoInputConfig.encodeType == RT_VENC_CODEC_H264
        && stVideoInputConfig.output_mode == OUTPUT_MODE_STREAM) {
        VencSuperFrameConfig mSuperConfig;
        memset(&mSuperConfig, 0, sizeof(mSuperConfig));
        mSuperConfig.eSuperFrameMode = VENC_SUPERFRAME_NONE;
        mSuperConfig.nMaxRencodeTimes = 0;
        mSuperConfig.nMaxIFrameBits  = 150*1024*8; //* 150 KB
        mSuperConfig.nMaxPFrameBits  = mSuperConfig.nMaxIFrameBits / 3;
        mSuperConfig.nMaxP2IFrameBitsRatio = 0.33;
        AWVideoInput_SetSuperFrameParam(context->extra_config.dual_stream_vipp_dev, &mSuperConfig);
    }

    VideoChannelInfo stVideoChnInfo;
    memset(&stVideoChnInfo, 0, sizeof(VideoChannelInfo));
    AWVideoInput_GetChannelInfo(context->channel, &stVideoChnInfo);
    logd("chn[%d] encodeType[%d] size[%dx%d] frameRate[%d] bitRate[%d]", \
        stVideoChnInfo.mConfig.channelId, stVideoChnInfo.mConfig.encodeType, stVideoChnInfo.mConfig.width, \
        stVideoChnInfo.mConfig.height, stVideoChnInfo.mConfig.fps, stVideoChnInfo.mConfig.bitrate);

    if (OUTPUT_MODE_YUV == stVideoInputConfig.output_mode) {
        context->proc_exit = 0;
        pthread_create(&context->proc_trd, NULL, get_yuv_frame_thread, (void *)context);
    }

    return ret;
}

static int StopCapture(struct video_source_rt_media_context *context)
{
    int ret = 0;

    logd("stop channel %d", context->channel);
    if (context->proc_running) {
        context->proc_exit = 1;
        context->proc_running = 0;
        pthread_join(context->proc_trd, NULL);
    }

    AWVideoInput_Start(context->channel, 0);
    AWVideoInput_Destroy(context->channel);
#if SAVE_UVC_STREAM
    if (out_file_0) {
        fclose(out_file_0);
        out_file_0 = NULL;
    }
    if (out_file_1) {
        fclose(out_file_1);
        out_file_1 = NULL;
    }
#endif
    return 0;
}

static int video_source_rt_media_create(void *thiz)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = malloc(sizeof(*context));
    if (!context)
        loge("rt-media video source context malloc fail!\n");
    memset(context, 0, sizeof(*context));
    context->channel = -1;
    context->dual_stream.channel = -1;
    add_one_context_to_map(context);
    video_src->ops_data = (void *)context;

    return 0;
}

static int video_source_rt_media_destroy(void *thiz)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;

    if (!context)
	    return 0;
    remove_one_context_from_map(context);
    free(context);
    context = NULL;
    return 0;
}

static int video_source_rt_media_start(void *thiz, struct video_source_base_config *config)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;

    memcpy(&context->base_config, config, sizeof(*config));

    if (context->extra_config.bufs)
        context->frame_manager.list_entry_num = context->extra_config.bufs;
    else
        context->frame_manager.list_entry_num = 3;
    init_frame_manager(&context->frame_manager);
    StartCapture(context);
    if (context->extra_config.dual_stream) {
        if (context->extra_config.dual_stream_bufs)
            context->dual_stream.frame_manager.list_entry_num = context->extra_config.dual_stream_bufs;
        else
            context->dual_stream.frame_manager.list_entry_num = 3;
        init_frame_manager(&context->dual_stream.frame_manager);
        DualStreamStartCapture(context);
    }

    return 0;
}

static int video_source_rt_media_set_extra_config(void *thiz, struct video_source_extra_config *config)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;

    memcpy(&context->extra_config, config, sizeof(*config));

    return 0;
}

static int video_source_rt_media_stop(void *thiz)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;

    if (!context)
        return 0;

    pthread_mutex_lock(&context->frame_manager.wait_lock);
    if (context->frame_manager.wait_flag) {
        pthread_cond_signal(&context->frame_manager.condition);
        context->frame_manager.wait_flag = 0;
    }
    pthread_mutex_unlock(&context->frame_manager.wait_lock);

    if (context->extra_config.dual_stream) {
        DualStreamStopCapture(context);
        deinit_frame_manager(&context->dual_stream.frame_manager);
    }
    StopCapture(context);
    deinit_frame_manager(&context->frame_manager);

    return 0;
}

static struct video_source_frame *video_source_rt_media_get_frame(void *thiz)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;
    struct video_source_rt_media_frame_node *node = NULL;
    struct timespec ts;
    int ret, relative_sec, relative_nsec;

_retry:
    pthread_mutex_lock(&context->frame_manager.list_lock);
    node = list_first_entry_or_null(&context->frame_manager.ready_list, struct video_source_rt_media_frame_node, list);
    if (node) {
        list_move_tail(&node->list, &context->frame_manager.using_list);
        pthread_mutex_unlock(&context->frame_manager.list_lock);
    } else {
        pthread_mutex_unlock(&context->frame_manager.list_lock);

        pthread_mutex_lock(&context->frame_manager.wait_lock);
        context->frame_manager.wait_flag = 1;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        relative_sec = 0;
        relative_nsec = 100*1000000;
        ts.tv_sec += relative_sec;
        ts.tv_nsec += relative_nsec;
        ts.tv_sec += ts.tv_nsec/(1000*1000*1000);
        ts.tv_nsec = ts.tv_nsec%(1000*1000*1000);
        ret = pthread_cond_timedwait(&context->frame_manager.condition, &context->frame_manager.wait_lock, &ts);
        if (ret == ETIMEDOUT) {
            context->frame_manager.wait_flag = 0;
        } else if (ret == 0) {
            pthread_mutex_unlock(&context->frame_manager.wait_lock);
            goto _retry;
        } else {
            context->frame_manager.wait_flag = 0;
            loge("pthread_cond_timedwait error %d", ret);
        }
        pthread_mutex_unlock(&context->frame_manager.wait_lock);
    }

    if (node)
        return &node->frame;
    else
        return NULL;
}

static int video_source_rt_media_release_frame(void *thiz, struct video_source_frame *video_frame)
{
    int find = 0;
    struct video_source_rt_media_frame_node *node, *tmp;
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;

    pthread_mutex_lock(&context->frame_manager.list_lock);
    list_for_each_entry_safe(node, tmp, &context->frame_manager.using_list, list) {
        if (node->frame.buf_vir_addr == video_frame->buf_vir_addr) {
            list_move_tail(&node->list, &context->frame_manager.idle_list);
            find = 1;
        }
    }
    if (!find)
        loge("frame %p not find!\n", video_frame->buf_vir_addr);
    pthread_mutex_unlock(&context->frame_manager.list_lock);

    return 0;
}

static int video_source_rt_media_switch_isp_cfg(void *thiz, enum video_source_isp_cfg isp_cfg)
{
    struct video_source *video_src = (struct video_source *)thiz;
    struct video_source_rt_media_context *context = (struct video_source_rt_media_context *)video_src->ops_data;

    RTIrParam ir_param;
    memset(&ir_param, 0, sizeof(ir_param));
    if (isp_cfg == VIDEO_SOURCE_ISP_RGB_CFG) {
        ir_param.ir_on = 0;
    } else if (isp_cfg == VIDEO_SOURCE_ISP_IR_CFG) {
        ir_param.ir_on = 1;
        ir_param.grey = 1;
        ir_param.ir_flash_on = 0;
    } else {
        logw("unsupport isp cfg 0x%x", isp_cfg);
        return -1;
    }
    return AWVideoInput_SetIrParam(context->extra_config.vipp, &ir_param);
}

const struct video_source_ops video_source_rt_media_ops = {
    .create = video_source_rt_media_create,
    .destroy = video_source_rt_media_destroy,
    .start = video_source_rt_media_start,
    .stop = video_source_rt_media_stop,
    .set_extra_config = video_source_rt_media_set_extra_config,
    .get_frame = video_source_rt_media_get_frame,
    .release_frame = video_source_rt_media_release_frame,
    .switch_isp_cfg = video_source_rt_media_switch_isp_cfg,
};
