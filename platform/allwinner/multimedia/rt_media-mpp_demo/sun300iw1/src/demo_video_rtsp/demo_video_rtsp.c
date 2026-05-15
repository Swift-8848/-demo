/******************************************************************************
  Copyright (C), 2024-2030, Allwinner Tech. Co., Ltd.
 ******************************************************************************
  File Name     :
  Version       : Initial Draft
  Author        : Allwinner PDC-PD5 Team
  Created       : 2024/08/23
  Last Modified :
  Description   :
  Function List :
  History       :
******************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/prctl.h>

#include "demo_video_rtsp.h"
#include "aw_util.h"
#include "aw_common_isp.h"

#include <linux/videodev2.h>
#include <media/sunxi_camera_v2.h>

#include <ion_mem_alloc.h>
#include "rt_aiservice_pdet.h"
#include "rt_de_hw_scale.h"

#include "aw_log.h"

// #define DO_ISP_TEST

// #define SUPPORT_PDET
// #define SUPPORT_AUDIO_TEST
// #define SUPPORT_MOTION_SEARCH

#define PDET_DRAW_ORL_INTERVAL 5
#define OUT_PUT_FILE_JPEG "/mnt/extsd/catch_jpeg"
#define IN_OSD_ARGB_FILE "/mnt/extsd/01_argb_464x32_time.dat"
#define STREAM_SAVE_BASE_PATH    "/mnt/extsd/stream"

#define STREAM_SAVE_FILE_CNT        10
#define STREAM_SAVE_FILE_DURATION    (60 * 1000 * 1000)

#define PDET_VI_INPUT_W 640
#define PDET_VI_INPUT_H 480

#define PDET_INPUT_W 320
#define PDET_INPUT_H 192
#define PDET_INPUT_C 3
#define PDET_RUN_INTV 10

static struct demo_video_rtsp_context *g_context;
static int max_bitstream_count = SAVE_BITSTREAM_COUNT;
#ifdef DO_ISP_TEST
IspApiTestCtrlConfig mIspTestCfg;
#endif

static double w_ratio_0;
static double h_ratio_0;
static double w_ratio_1;
static double h_ratio_1;

static struct SunxiMemOpsS *pMemops;

static int ion_memory_request(void **vir_addr, unsigned int mem_size)
{
    int fd = -1, ret = 0;
    pMemops = GetMemAdapterOpsS();
    ret = SunxiMemOpen(pMemops);
    if (ret < 0) {
        printf("%s(%d): ION Open failed\n", __func__, __LINE__);
        return ret;
    }

    *vir_addr = SunxiMemPalloc(pMemops, mem_size);
    if (*vir_addr == NULL) {
        printf("%s(%d): ION Malloc failed\n", __func__, __LINE__);
        return -1;
    }

    fd = SunxiMemGetBufferFd(pMemops, *vir_addr);
    if (fd < 0) {
        printf("%s(%d): ION get dmabuf-fd failed\n", __func__, __LINE__);
        return -1;
    }
    printf("%s(%d): ION_IOC_ALLOC succes, dmabuf-fd = %d, size = %d\n",
                __func__, __LINE__, fd, mem_size);

    return fd;
}

static void ion_memory_release(void *virt_addr)
{
    SunxiMemPfree(pMemops, virt_addr);
    SunxiMemClose(pMemops);
}

static void ion_flush_cache(void *virt_addr, unsigned int mem_size)
{
    printf("IonFlushCache!\n");
    SunxiMemFlushCache(pMemops, virt_addr, mem_size);
}


static int draw_orl(SamplePdetInfo *pPdetInfo, int channel_id)
{
    int i;
    int ret = -1;
    static int cnt;
    RTIspOrl isp_orl;
    memset(&isp_orl, 0, sizeof(RTIspOrl));
    isp_orl.orl_cnt = pPdetInfo->pdet_outputs->num;
    isp_orl.orl_width = 2;
    isp_orl.vipp_id = channel_id;

    if (pPdetInfo->pdet_num > 0)
    {
        isp_orl.on = 1;

        int x1 = pPdetInfo->mCoordinate->x * w_ratio_0;
        int y1 = pPdetInfo->mCoordinate->y * h_ratio_0;
        int x2 = (pPdetInfo->mCoordinate->x + pPdetInfo->mCoordinate->width) * w_ratio_0;
        int y2 = (pPdetInfo->mCoordinate->y + pPdetInfo->mCoordinate->height) * h_ratio_0;

        for (i = 0; i < isp_orl.orl_cnt; i++)
        {
            isp_orl.orl_win[i].left = (int)(x1 * w_ratio_1);
            isp_orl.orl_win[i].top = (int)(y1 * h_ratio_1);
            isp_orl.orl_win[i].width = (int)((x2 - x1) * w_ratio_1);
            isp_orl.orl_win[i].height = (int)((y2 - y1) * h_ratio_1);
            isp_orl.orl_win[i].rgb_orl = 0xff0000 >> ((i % 3)*8);

            aw_logd("orl [x,y,w,h]: %d, %d, %d, %d\n", isp_orl.orl_win[i].left, isp_orl.orl_win[i].top, \
                                                    isp_orl.orl_win[i].width, isp_orl.orl_win[i].width);

            ret = AWVideoInput_SetIspOrl(1, &isp_orl);
        }
    }
    else
    {
        // Adjust the value of the PDET_DRAW_ORL_INTERVAL to Control the duration of draw_orl.
        if (cnt % PDET_DRAW_ORL_INTERVAL == 0)
        {
            cnt = 0;
            isp_orl.orl_cnt = 1;
            isp_orl.on = 0;
            isp_orl.orl_win[i].left = 0;
            isp_orl.orl_win[i].top = 0;
            isp_orl.orl_win[i].width = 0;
            isp_orl.orl_win[i].height = 0;
            isp_orl.orl_win[i].rgb_orl = 0xff0000 >> ((i % 3)*8);

            ret = AWVideoInput_SetIspOrl(1, &isp_orl);
        }
        cnt++;
    }

    pPdetInfo->pdet_outputs->num = 0;

    return ret;
}

static int runPdet(void *param)
{
    struct demo_video_rtsp_context *context = (struct demo_video_rtsp_context *)param;
    MotionPdetParam *pMotionPdetParam = &context->pdet_test_context.motion_pdet_param;
    SamplePdetInfo *pPdetInfo = pMotionPdetParam->pPdetInfo;
    SampleDewbInfo *pDewbInfo = pMotionPdetParam->pDewbInfo;
    MotionDetectRectInfo *pMotionLastData = &pMotionPdetParam->mMotionLastData;
    int channel = context->pdet_test_context.channel_id;

    int ret = 0;
    VideoYuvFrame mYuvFrame;
    uint64_t time_1 = 0, time_2 = 0, time_3 = 0, time_4 = 0;
    unsigned int pdet_run_intv = PDET_RUN_INTV;
    unsigned int pdet_cnt = 0;


    char strThreadName[32];
    sprintf(strThreadName, "pdet-test-chn%d", channel);
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);
    aw_logd("runPdet begin!\n");

    while(!g_context->mbExitFlag)
    {
        if (AWVideoInput_Check_Wait_Start(channel)) {
            usleep(200*1000);
            aw_logd("wait start");
            continue;
        }

        aw_logv("ret = %d, pdet_cnt = %d; frame info: w&h = %d, %d; phyAddr = %p, %p, %p, virAddr = %p, %p, %p time %lld\n",
                ret, pdet_cnt, mYuvFrame.widht, mYuvFrame.height,
                mYuvFrame.phyAddr[0], mYuvFrame.phyAddr[1], mYuvFrame.phyAddr[2],
                mYuvFrame.virAddr[0], mYuvFrame.virAddr[1], mYuvFrame.virAddr[2], get_cur_time_us());

        memset(&mYuvFrame, 0, sizeof(VideoYuvFrame));
        ret = AWVideoInput_GetYuvFrame(channel, &mYuvFrame);
        if (ret != 0) {
            aw_loge("Getting yuv failed, break!");
            break;
        }
        else if(0 == pdet_cnt % pdet_run_intv)
        {
            /* DE use VIN dma_buf */
            pDewbInfo->mInputInfo.mIonFd = mYuvFrame.fd;

            ret = motion_pdet_prepare(pMotionPdetParam, mYuvFrame.virAddr[0]);
            if(ret < 0)
            {
                aw_loge("fatal error! motion_pdet_prepare fail! \n");
                AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);
                continue;
            }
            AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);

            motion_pdet_run(pMotionPdetParam, pMotionLastData);

            /* draw orl */
            int orl_channel_id = channel;
            if (channel == 4) {
                orl_channel_id = 0;
            } else if (channel == 5) {
                orl_channel_id = 1;
            }
            draw_orl(pPdetInfo, orl_channel_id);
        }
        else
        {
            AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);
        }

        pdet_cnt++;
        usleep(10 * 1000);
    }

    return 0;
}

void handle_exit(int signo)
{
    aw_logd("user want to exit!\n");
    if(g_context) {
        g_context->mbExitFlag = 1;
        sem_post(&g_context->wait_sem);
    }
}

static struct demo_video_rtsp_context *create_context(void)
{
    struct demo_video_rtsp_context *context = (struct demo_video_rtsp_context *)malloc(sizeof(struct demo_video_rtsp_context));
    if (context) {
        memset(context, 0, sizeof(struct demo_video_rtsp_context));
        return context;
    } else
        return NULL;
}

static void destroy_context(struct demo_video_rtsp_context *context)
{
    if (context) {
        free(context);
        context = NULL;
        g_context = NULL;
    }
}

static void init_obj_config(struct demo_video_rtsp_context *context)
{
    struct demo_video_rtsp_config *config;
    struct demo_video_rtsp_obj *obj = NULL;

    obj = &context->obj[0];
    config = &obj->config;
    config->rtsp_id = 0;
    config->id = 0;
    config->rtsp_net_type = RTSP_NET_TYPE_LO;    //RTSP_NET_TYPE_WLAN0;
    strncpy(obj->save_file_name, STREAM_SAVE_BASE_PATH, MAX_FILE_PATH_SIZE - 1);
    obj->save_file_cnt = STREAM_SAVE_FILE_CNT;
    obj->save_file_duration = STREAM_SAVE_FILE_DURATION;     // unit:us

    obj = &context->obj[1];
    config = &obj->config;
    config->rtsp_id = 1;
    config->id = 1;
    config->rtsp_net_type = RTSP_NET_TYPE_LO;    //RTSP_NET_TYPE_WLAN0;
    strncpy(obj->save_file_name, STREAM_SAVE_BASE_PATH, MAX_FILE_PATH_SIZE - 1);
    obj->save_file_cnt = STREAM_SAVE_FILE_CNT;
    obj->save_file_duration = STREAM_SAVE_FILE_DURATION;     // unit:us

    obj = &context->obj[2];
    config = &obj->config;
    config->enable = 0;
    config->rtsp_id = -1;
    config->id = 2;
    config->rtsp_net_type = RTSP_NET_TYPE_WLAN0;
    obj->save_file_cnt = STREAM_SAVE_FILE_CNT;
    obj->save_file_duration = STREAM_SAVE_FILE_DURATION;     // unit:us

    obj = &context->obj[3];
    config = &obj->config;
    config->enable = 0;
    config->rtsp_id = -1;
    config->id = 3;
    config->rtsp_net_type = RTSP_NET_TYPE_WLAN0;
    obj->save_file_cnt = STREAM_SAVE_FILE_CNT;
    obj->save_file_duration = STREAM_SAVE_FILE_DURATION;     // unit:us

    obj = &context->obj[4];
    config = &obj->config;
    config->rtsp_id = -1;
    config->id = 0;
    config->rtsp_net_type = RTSP_NET_TYPE_WLAN0;
    obj->save_file_cnt = STREAM_SAVE_FILE_CNT;
    obj->save_file_duration = STREAM_SAVE_FILE_DURATION;     // unit:us

    obj = &context->obj[5];
    config = &obj->config;
    config->rtsp_id = -1;
    config->id = 1;
    config->rtsp_net_type = RTSP_NET_TYPE_WLAN0;
    obj->save_file_cnt = STREAM_SAVE_FILE_CNT;
    obj->save_file_duration = STREAM_SAVE_FILE_DURATION;     // unit:us
}

static int getFileName(char *p, char *pFileName)
{
    int cnt = 0;
    char *pTmp = NULL;

    if (NULL == p || NULL == pFileName)
    {
        aloge("file name is null!");
        return -1;
    }

    pTmp = pFileName;
    while (1)
    {
        if ('.' == *pTmp || '\0' == *pTmp)
            break;
        pTmp++;
        cnt++;
    }
    p[cnt+1] = '\0';
    snprintf(p, cnt+1, "%s", pFileName);

    return 0;
}

static void video_stream_record(struct demo_video_rtsp_obj *obj, const AWVideoInput_StreamInfo *stream_info)
{
    if (0 == strlen(obj->save_file_name))
        return;

    if ((obj->base_pts != 0) && ((stream_info->pts - obj->base_pts) >= obj->save_file_duration)) {
        fclose(obj->fp);
        obj->fp = NULL;
        obj->save_file_cur_cnt += 1;
        obj->save_file_cur_cnt %= obj->save_file_cnt;
    }
    if (!obj->fp) {
        obj->base_pts = stream_info->pts;
        char tmpStr[MAX_FILE_PATH_SIZE] = {0};
        char cur_file_path[MAX_FILE_PATH_SIZE] = {0};
        getFileName(tmpStr, obj->save_file_name);
        sprintf(cur_file_path, "%s_chn_%d_%d.raw", tmpStr, stream_info->channel_id, obj->save_file_cur_cnt);
        aw_logw("output file path[%s]", cur_file_path);
        obj->fp = fopen(cur_file_path, "wb");
        if (NULL == obj->fp) {
            aw_loge("fatal error! open file[%s] fail! errno is %d", cur_file_path, errno);
            return;
        }
        obj->file_start = 1;
    }

    if (obj->file_start) {
        if (0 != stream_info->keyframe_flag) {
            AWVideoInput_SetIFrame(stream_info->channel_id, 1);
            aw_logd("record need key frame, skip this frame!");
            return;
        } else {
            aw_logd("record got I frame");
        }
        obj->file_start = 0;
    }

    int write_len = fwrite(obj->buf, 1, obj->data_len, obj->fp);
    if (obj->data_len != write_len) {
        aw_logw("write frame fail! frame len[%d] wirte len[%d]", obj->data_len, write_len);
    }
}

static int stream_count[DEMO_VIDEO_RTSP_MAX_OBJ_NUM] = {0};
static void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
    struct demo_video_rtsp_obj *obj = &g_context->obj[stream_info->channel_id];

    if (obj->buf_len < (stream_info->sps_pps_size+stream_info->size0+stream_info->size1+stream_info->size2))
    {
        aw_logw("obj %d buf len %d less than stream len %d!\n", obj->config.id, obj->buf_len,
            stream_info->sps_pps_size+stream_info->size0+stream_info->size1+stream_info->size2);
        obj->buf_len = stream_info->sps_pps_size+stream_info->size0+stream_info->size1+stream_info->size2;
        obj->buf = realloc(obj->buf, obj->buf_len);
        if (!obj->buf)
        {
            aw_loge("fatal error! malloc buf len %d fail!", obj->buf_len);
        }
    }

    if (stream_count[stream_info->channel_id] < max_bitstream_count)
    {
        obj->data_len = 0;
        if (stream_info->keyframe_flag) {
            memcpy(obj->buf, stream_info->sps_pps_buf, stream_info->sps_pps_size);
            obj->data_len += stream_info->sps_pps_size;
        }
        if (stream_info->data0 && stream_info->size0) {
            memcpy(obj->buf + obj->data_len, stream_info->data0, stream_info->size0);
            obj->data_len += stream_info->size0;
        }
        if (stream_info->data1 && stream_info->size1) {
            memcpy(obj->buf + obj->data_len, stream_info->data1, stream_info->size1);
            obj->data_len += stream_info->size1;
        }
        if (stream_info->data2 && stream_info->size2) {
            memcpy(obj->buf + obj->data_len, stream_info->data2, stream_info->size2);
            obj->data_len += stream_info->size2;
        }

        video_stream_record(obj, stream_info);
        if (obj->config.rtsp_id >= 0)
        {
            RtspSendDataParam rtsp_send_data;
            memset(&rtsp_send_data, 0, sizeof(rtsp_send_data));
            rtsp_send_data.buf = obj->buf;
            rtsp_send_data.size = obj->data_len;
            rtsp_send_data.frame_type = (stream_info->keyframe_flag ? RTSP_FRAME_DATA_TYPE_I : RTSP_FRAME_DATA_TYPE_P);
            rtsp_send_data.pts = stream_info->pts;
            rtsp_sendData(obj->config.rtsp_id, &rtsp_send_data);
        }
    }

    stream_count[stream_info->channel_id]++;

    if (stream_count[stream_info->channel_id] >= max_bitstream_count)
    {
        if(g_context)
            sem_post(&g_context->wait_sem);
    }
#ifdef SUPPORT_MOTION_SEARCH
    if (obj->motion_search_param.en_motion_search && obj->motion_result.region)
    {
        int ret = AWVideoInput_GetMotionSearchResult(stream_info->channel_id, &obj->motion_result);
        if (0 == ret)
        {
            int num = 0;
            int i = 0;
            for (i = 0; i < obj->motion_result.total_region_num; i++) {
                if (obj->motion_result.region[i].is_motion) {
                    aw_logd("area_%d:[(%d,%d),(%d,%d)]", i,
                        obj->motion_result.region[i].pix_x_bgn, obj->motion_result.region[i].pix_y_bgn,
                        obj->motion_result.region[i].pix_x_end, obj->motion_result.region[i].pix_y_end);
                    num++;
                }
            }
        }
    }
#endif
}

static void init_color_space(VencH264VideoSignal *pvenc_video_signal)
{
    pvenc_video_signal->video_format = DEFAULT;
    pvenc_video_signal->full_range_flag = 1;
    pvenc_video_signal->src_colour_primaries = VENC_BT709;
    pvenc_video_signal->dst_colour_primaries = VENC_BT709;
    return ;
}

static int start_obj(struct demo_video_rtsp_obj *obj, VideoInputConfig *config)
{
    int result = 0;

    obj->config.id = config->channelId;
    obj->buf_len = DEMO_VIDEO_RTSP_VBV_THRESH_SIZE;
    obj->buf = malloc(obj->buf_len);
    if (!obj->buf)
    {
        aw_loge("malloc buf len %d fail!\n", obj->buf_len);
        return -1;
    }

    if (obj->config.rtsp_id >= 0)
    {
        RtspServerAttr rtsp_attr;
        memset(&rtsp_attr, 0, sizeof(rtsp_attr));
        rtsp_attr.net_type = obj->config.rtsp_net_type;
        rtsp_attr.stream_type = RTSP_STREAM_TYPE_UNICAST;
        rtsp_attr.video_type =
            (config->encodeType == RT_VENC_CODEC_H264) ? RTSP_VIDEO_TYPE_H264 : RTSP_VIDEO_TYPE_H265;;
        rtsp_attr.frame_rate = config->dst_fps;
        result = rtsp_open(obj->config.rtsp_id, &rtsp_attr);
        if (result)
        {
            aw_loge("Do rtsp_open fail! ret:%d \n", result);
            free(obj->buf);
            return -1;
        }
    }

    AWVideoInput_Configure(obj->config.id, config);

    int nRegionLinkEn = 0, nRegionLinkTexDetectEn = 0, nRegionLinkMotionDetectEn = 0;
    sRegionLinkParam region_link_param;
    memset(&region_link_param, 0, sizeof(sRegionLinkParam));
    AWVideoInput_GetRegionLink(obj->config.id, &region_link_param);

    if (region_link_param.mStaticParam.region_link_en != nRegionLinkEn)
        region_link_param.mStaticParam.region_link_en = nRegionLinkEn;
    if (region_link_param.mStaticParam.tex_detect_en != nRegionLinkTexDetectEn)
        region_link_param.mStaticParam.tex_detect_en = nRegionLinkTexDetectEn;
    if (region_link_param.mStaticParam.motion_detect_en != nRegionLinkMotionDetectEn)
        region_link_param.mStaticParam.motion_detect_en = nRegionLinkMotionDetectEn;

    AWVideoInput_SetRegionLink(obj->config.id, &region_link_param);

    AWVideoInput_CallBack(obj->config.id, video_stream_cb, 1);

    if (config->encodeType == RT_VENC_CODEC_H264) {
        VencH264VideoTiming timing;
        memset(&timing, 0, sizeof(timing));
        timing.fixed_frame_rate_flag = 1;
        timing.num_units_in_tick = 1000;
        timing.time_scale = timing.num_units_in_tick * config->dst_fps * 2;
        AWVideoInput_SetH264VideoTiming(obj->config.id, &timing);
    } else if (config->encodeType == RT_VENC_CODEC_H265) {
        VencH265TimingS timing;
        memset(&timing, 0, sizeof(timing));
        timing.timing_info_present_flag = 1;
        timing.num_units_in_tick = 1000;
        timing.time_scale = timing.num_units_in_tick * config->dst_fps;
        timing.num_ticks_poc_diff_one = timing.num_units_in_tick;
        AWVideoInput_SetH265VideoTiming(obj->config.id, &timing);
    }

    AWVideoInput_Start(obj->config.id, 1);

#ifdef DO_ISP_TEST
    memset(&mIspTestCfg, 0, sizeof(IspApiTestCtrlConfig));
    mIspTestCfg.mTetstIspChannelId = obj->config.id;
    mIspTestCfg.mTestIntervalMs = 1000;
    mIspTestCfg.mIspApiTask.mtaskSchedule = TEST_ISP_ALL;
    mIspTestCfg.mTestAeCfg.mRes.src_width = config->width;
    mIspTestCfg.mTestAeCfg.mRes.src_height = config->height;
    ispApiTestInit(&mIspTestCfg);
#endif

    if (obj->config.rtsp_id >= 0)
    {
        rtsp_start(obj->config.rtsp_id);
    }
    obj->config.enable = 1;

    return 0;
}

static void stop_obj(struct demo_video_rtsp_obj *obj)
{
    if (!obj->config.enable)
        return;
#ifdef DO_ISP_TEST
    ispApiTestExit(&mIspTestCfg);
#endif
    AWVideoInput_Start(obj->config.id, 0);
    if (obj->config.rtsp_id >= 0)
    {
        rtsp_stop(obj->config.rtsp_id);
        rtsp_close(obj->config.rtsp_id);
    }
    if (obj->buf)
        free(obj->buf);

    if (obj->fp)
        fclose(obj->fp);
    if (obj->motion_result.region)
        free(obj->motion_result.region);
}

static int create_yuv_for_test_dma_overlay(struct dma_overlay_para *dma_overlay_ctx)
{
    int i;
    int ySize;
    int uvSize;

    if (!dma_overlay_ctx) {
        aw_loge("dma_overlay_ctx is NULL!\n");
        return -1;
    }

    aw_logd("ready to do create_yuv_for_test_dma_overlay\n");
    ySize = dma_overlay_ctx->overlay_width * dma_overlay_ctx->overlay_height;
    uvSize = ySize >> 1;
    /* set gray for image */
    memset(dma_overlay_ctx->overlay_data, 128, dma_overlay_ctx->length);

    return 0;
}


typedef struct {
    unsigned int width;
    unsigned int height;
    unsigned char* argb_addr;
    unsigned int size;
}BitMapInfoS;


#define MAX_BITMAP_NUM (8)
BitMapInfoS bit_map_info[MAX_BITMAP_NUM];

static int init_overlay_info(VideoInputOSD *pOverlayInfo, int index)
{
    int i = index;
    unsigned char num_bitMap = 1;
    BitMapInfoS* pBitMapInfo;
    unsigned int start_x;
    unsigned int start_y;

    FILE* icon_hdle = NULL;
    int width  = pOverlayInfo->item_info[i].widht;
    int height = pOverlayInfo->item_info[i].height;
    unsigned char *argb_addr = NULL;

    if(num_bitMap > MAX_BITMAP_NUM)
    {
        aw_logd("error: num_bitmap[%d] is too big", num_bitMap);
        return -1;
    }

    if (pOverlayInfo->item_info[index].osd_type == NORMAL_OVERLAY
        || pOverlayInfo->item_info[index].osd_type == LUMA_REVERSE_OVERLAY) {
        int bitmap_size = width * height * 4;

        icon_hdle = fopen(IN_OSD_ARGB_FILE, "r");
        aw_logd("icon_hdle = %p",icon_hdle);
        if (icon_hdle == NULL)
        {
            aw_loge("get icon_hdle error: %s\n", IN_OSD_ARGB_FILE);
            return -1;
        }

        if(argb_addr == NULL)
        {
            argb_addr = (unsigned char*)malloc(bitmap_size);

            if(argb_addr == NULL)
            {
                aw_logd("malloc bit_map_info[%d].argb_addr fail\n", i);
                if (icon_hdle) {
                    fclose(icon_hdle);
                    icon_hdle = NULL;
                }
                return -1;
            }
            memset(argb_addr, 0, bitmap_size);
        }
        aw_logd("bitMap[%d] size[%d,%d], argb_addr:%p\n", i, width, height, argb_addr);

        int ret;
        ret = fread(argb_addr, 1, bitmap_size, icon_hdle);
        if(ret != bitmap_size)
            aw_logd("read bitMap[%d] error, ret value:%d\n", i, ret);

        fseek(icon_hdle, 0, SEEK_SET);

        fclose(icon_hdle);

        pOverlayInfo->argb_type = VENC_OVERLAY_ARGB8888;
        aw_logd("osd_num:%d, argb_type:%d\n", pOverlayInfo->osd_num, pOverlayInfo->argb_type);

        start_x = 80;
        start_y = 68;

        if(width%16 !=0 || height%16 !=0)
        {
            aw_logd("error: w or h is not 16_align: %d, %d", width, height);
            //continue;
        }
        pOverlayInfo->item_info[i].data_buf = argb_addr;
        pOverlayInfo->item_info[i].data_size = bitmap_size;

    } else if (pOverlayInfo->item_info[index].osd_type == COVER_OVERLAY) {
        aw_logd("osd_type COVER_OVERLAY!");
    } else {
        aw_logd("not support!");
    }

    aw_logd("osd item info[%d]: x = %d, y = %d, w = %d, h = %d, buf = %p, size = %d",
    i, pOverlayInfo->item_info[i].start_x, pOverlayInfo->item_info[i].start_y,
    pOverlayInfo->item_info[i].widht, pOverlayInfo->item_info[i].height,
    pOverlayInfo->item_info[i].data_buf, pOverlayInfo->item_info[i].data_size);

    return 0;
}

#ifdef SUPPORT_AUDIO_TEST
static void audio_construct(struct audio_test_context *pAudioContext)
{
    pAudioContext->ai_dev = 0;
    pAudioContext->ai_chn = 0;
    pAudioContext->capture_sample_rate = 16000;
    pAudioContext->capture_bit_width = 16;
    memset(&pAudioContext->ai_chn_attr, 0, sizeof(AIO_ATTR_S));
    pAudioContext->ai_chn_attr.enSamplerate = map_SampleRate_to_AUDIO_SAMPLE_RATE_E(pAudioContext->capture_sample_rate);
    pAudioContext->ai_chn_attr.enBitwidth = map_BitWidth_to_AUDIO_BIT_WIDTH_E(pAudioContext->capture_bit_width);
    pAudioContext->ai_chn_attr.enSoundmode = AUDIO_SOUND_MODE_MONO;
    pAudioContext->ai_chn_attr.mMicNum = 1;
    pAudioContext->ai_chn_attr.mChnCnt = 1;
    pAudioContext->ai_chn_attr.ai_ans_en = 1;
    pAudioContext->ai_chn_attr.ai_ans_mode = 3;
    pAudioContext->ai_chn_attr.ai_agc_en = 1;
    pAudioContext->ai_chn_attr.ai_agc_float_cfg.fTargetDb = 0;
    pAudioContext->ai_chn_attr.ai_agc_float_cfg.fMaxGainDb = 30;
    pAudioContext->ai_chn_attr.ai_aec_en = 1;

    char *pTmp = "/mnt/extsd/capture_";
    strncpy(pAudioContext->capture_save_file, pTmp, MAX_FILE_PATH_SIZE - 1);
    pAudioContext->capture_save_file[MAX_FILE_PATH_SIZE - 1] = '\0';
    pAudioContext->capture_save_file_duration = 100;
    pAudioContext->capture_save_file_max_cnt = 10;

    pAudioContext->ao_dev = 0;
    pAudioContext->ao_chn = 0;
    pTmp = "/mnt/extsd/test.wav";
    strncpy(pAudioContext->playback_file, pTmp, MAX_FILE_PATH_SIZE - 1);
    pAudioContext->playback_file[MAX_FILE_PATH_SIZE - 1] = '\0';
    pAudioContext->playback_volume = 80;
}

static int parser_wav_header(FILE *pWavFile, int *pChnNum, int *pSampleRate, int *pBitsPerSample)
{
    struct WaveHeader {
        int riff_id;
        int riff_sz;
        int riff_fmt;
        int fmt_id;
        int fmt_sz;
        short audio_fmt;
        short num_chn;
        int sample_rate;
        int byte_rate;
        short block_align;
        short bits_per_sample;
//        int data_id;
//        int data_sz;
    } header;
    struct RIFFSubChunkHeader {
        int mSubChunkId;
        int mSubChunkSize;
    } stSubChunkHeader;

    int nHeaderSize;
    int nRdLen = fread(&header, 1, sizeof(struct WaveHeader), pWavFile);
    if (nRdLen != sizeof(struct WaveHeader)) {
        aloge("fatal error! read file wrong!");
    }
    if (header.fmt_sz != 16) {
        alogd("Be careful! wav header fmt_sz[%d]!= 16, need adjust filepos by fseek [%d]bytes", header.fmt_sz, header.fmt_sz - 16);
        fseek(pWavFile, header.fmt_sz - 16, SEEK_CUR);
    }
    fread(&stSubChunkHeader, 1, sizeof(struct RIFFSubChunkHeader), pWavFile);
    //find data sub-chunk
    while (1) {
        if(0 != strncmp((char*)&stSubChunkHeader.mSubChunkId, "data", 4))
        {
            alogd("Be careful! wav header has chunk:[0x%x], size:%d, skip", stSubChunkHeader.mSubChunkId, stSubChunkHeader.mSubChunkSize);
            fseek(pWavFile, stSubChunkHeader.mSubChunkSize, SEEK_CUR);
            //read next sub-chunk
            fread(&stSubChunkHeader, 1, sizeof(struct RIFFSubChunkHeader), pWavFile);
        }
        else
        {
            break;
        }
    }
    if (pChnNum) {
        *pChnNum = header.num_chn;
    }
    if (pSampleRate) {
        *pSampleRate = header.sample_rate;
    }
    if (pBitsPerSample) {
        *pBitsPerSample = header.bits_per_sample;
    }
    nHeaderSize = ftell(pWavFile);
    return nHeaderSize;
}

static void write_wav_header(FILE *fp, struct audio_test_context *pAudioContext)
{
    struct WaveHeader{
        int riff_id;
        int riff_sz;
        int riff_fmt;
        int fmt_id;
        int fmt_sz;
        short audio_fmt;
        short num_chn;
        int sample_rate;
        int byte_rate;
        short block_align;
        short bits_per_sample;
        int data_id;
        int data_sz;
    };

    struct WaveHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(&header.riff_id, "RIFF", 4);
    int pcm_size = ftell(fp);
    header.riff_sz = pcm_size - 8;
    memcpy(&header.riff_fmt, "WAVE", 4);
    memcpy(&header.fmt_id, "fmt ", 4);
    header.fmt_sz = 16;
    header.audio_fmt = 1;       // s16le
    header.num_chn = pAudioContext->ai_chn_attr.mChnCnt;
    header.sample_rate = pAudioContext->capture_sample_rate;

    if(pAudioContext->capture_bit_width == 24) // the data captured from driver is 32bits when set 24 bitdepth
    {
        header.byte_rate = pAudioContext->capture_sample_rate * pAudioContext->ai_chn_attr.mChnCnt * 32 / 8;
        header.block_align = pAudioContext->ai_chn_attr.mChnCnt * 32 / 8;
        header.bits_per_sample = 32;
    }
    else
    {
        header.byte_rate = pAudioContext->capture_sample_rate * pAudioContext->ai_chn_attr.mChnCnt * pAudioContext->capture_bit_width / 8;
        header.block_align = pAudioContext->ai_chn_attr.mChnCnt * pAudioContext->capture_bit_width / 8;
        header.bits_per_sample = pAudioContext->capture_bit_width;
    }
    memcpy(&header.data_id, "data", 4);
    header.data_sz = pcm_size;

    fseek(fp, 0, SEEK_SET);
    fwrite(&header, 1, sizeof(struct WaveHeader), fp);
}

static void *audio_capture_task(void *arg)
{
    FILE *fp = NULL;
    ERRORTYPE ret;
    int file_cnt = 0;
    unsigned long long pre_timestamp = 0;
    struct audio_test_context *pAudioContext = (struct audio_test_context *)arg;
    char strThreadName[32];
    sprintf(strThreadName, "audiocap-ai%d-%d", pAudioContext->ai_dev, pAudioContext->ai_chn);
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);

    pAudioContext->capture_task_running = 1;
    while (1) {
        if (pAudioContext->capture_task_exit)
            break;

        AUDIO_FRAME_S frame;
        memset(&frame, 0, sizeof(AUDIO_FRAME_S));
        ret = AW_MPI_AI_GetFrame(pAudioContext->ai_dev, pAudioContext->ai_chn, &frame, NULL, 20);
        if (ret != SUCCESS) {
            usleep(10*1000);
            continue;
        }

        if (strlen(pAudioContext->capture_save_file)) {
            if (!pre_timestamp) {
                char file[MAX_FILE_PATH_SIZE] = {0};
                sprintf(file, "%s%d.wav", pAudioContext->capture_save_file, file_cnt);
                fp = fopen(file, "wb");
                if (!fp)
                    aloge("open file %s fail!", file);
                alogd("open file %s", file);
                if (fp)
                   fseek(fp, 44, SEEK_SET);
                file_cnt++;
                pre_timestamp = frame.mTimeStamp;
            } else {
                if ((frame.mTimeStamp - pre_timestamp) >= pAudioContext->capture_save_file_duration*1000*1000) {
                    alogd("frame timestamp %lld pre %lld file duration %d", frame.mTimeStamp, pre_timestamp, pAudioContext->capture_save_file_duration);
                    if (fp) {
                        write_wav_header(fp, pAudioContext);
                        fclose(fp);
                    }
                    char file[MAX_FILE_PATH_SIZE] = {0};
                    if (file_cnt >= pAudioContext->capture_save_file_max_cnt)
                        file_cnt = 0;
                    sprintf(file, "%s%d.wav", pAudioContext->capture_save_file, file_cnt);
                    fp = fopen(file, "wb");
                    if (!fp)
                        aloge("open file %s fail!", file);
                    alogd("open file %s", file);
                    if (fp)
                       fseek(fp, 44, SEEK_SET);
                    file_cnt++;
                    pre_timestamp = frame.mTimeStamp;
                }
            }

            if (fp)
                fwrite(frame.mpAddr, 1, frame.mLen, fp);
        }

        AW_MPI_AI_ReleaseFrame(pAudioContext->ai_dev, pAudioContext->ai_chn, &frame, NULL);
    }

    if (fp)
        fclose(fp);
    return (void *)NULL;
}

static void *audio_playback_task(void *arg)
{
    struct audio_test_context *pAudioContext = (struct audio_test_context *)arg;

    char strThreadName[32];
    sprintf(strThreadName, "audioplay-ao%d-%d", pAudioContext->ao_dev, pAudioContext->ao_chn);
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);

    pAudioContext->playback_task_running = 1;

    FILE *fp = fopen(pAudioContext->playback_file, "rb");
    if (!fp) {
        aloge("open file %s fail!", pAudioContext->playback_file);
        return (void *)NULL;
    }
    int chn, sample_rate, bits_per_sample;
    int header_size = parser_wav_header(fp, &chn, &sample_rate, &bits_per_sample);
    int want_read_len = chn * bits_per_sample / 8 * 1024;
    char *buf = malloc(want_read_len);
    if (!buf)
        aloge("alloc buf len %d fail!", want_read_len);
    while (1) {
        if (pAudioContext->playback_task_exit)
            break;

        if (feof(fp)) {
            fseek(fp, header_size, SEEK_SET);
        }

        AUDIO_FRAME_S frame;
        memset(&frame, 0, sizeof(frame));
        frame.mBitwidth = map_AUDIO_BIT_WIDTH_E_to_BitWidth(bits_per_sample);
        frame.mSamplerate = map_AUDIO_SAMPLE_RATE_E_to_SampleRate(sample_rate);
        frame.mSoundmode = (chn == 1) ? AUDIO_SOUND_MODE_MONO : AUDIO_SOUND_MODE_STEREO;
        int read_len = fread(buf, 1, want_read_len, fp);
        frame.mLen = read_len;
        frame.mpAddr = buf;
        AW_MPI_AO_SendFrameSync(pAudioContext->ao_dev, pAudioContext->ao_chn, &frame);
    }
    if (buf)
        free(buf);
    fclose(fp);
    return (void *)NULL;
}

static void audio_capture_init(struct audio_test_context *pAudioContext)
{
    AW_MPI_AI_SetPubAttr(pAudioContext->ai_dev, &pAudioContext->ai_chn_attr);

    AI_CHN_ATTR_S ai_chn_attr;
    memset(&ai_chn_attr, 0, sizeof(ai_chn_attr));
    ai_chn_attr.nFrameSize = 1024;
    AW_MPI_AI_CreateChn(pAudioContext->ai_dev, pAudioContext->ai_chn, &ai_chn_attr);
    AW_MPI_AI_EnableChn(pAudioContext->ai_dev, pAudioContext->ai_chn);

    pthread_create(&pAudioContext->capture_task_trd, NULL, audio_capture_task, (void *)pAudioContext);
}

static void audio_capture_exit(struct audio_test_context *pAudioContext)
{
    pAudioContext->capture_task_exit = 1;
    if (pAudioContext->capture_task_running)
        pthread_join(pAudioContext->capture_task_trd, NULL);
    AW_MPI_AI_DisableChn(pAudioContext->ai_dev, pAudioContext->ai_chn);
    AW_MPI_AI_DestroyChn(pAudioContext->ai_dev, pAudioContext->ai_chn);
}

static void audio_playback_init(struct audio_test_context *pAudioContext)
{
    AW_MPI_AO_CreateChn(pAudioContext->ao_dev, pAudioContext->ao_chn);
    AW_MPI_AO_StartChn(pAudioContext->ao_dev, pAudioContext->ao_chn);
    AW_MPI_AO_SetDevVolume(pAudioContext->ao_dev, pAudioContext->playback_volume);

    pthread_create(&pAudioContext->playback_task_trd, 0, audio_playback_task, (void *)pAudioContext);
}

static void audio_playback_exit(struct audio_test_context *pAudioContext)
{
    pAudioContext->playback_task_exit = 1;
    if (pAudioContext->playback_task_running)
        pthread_join(pAudioContext->playback_task_trd, NULL);
    AW_MPI_AO_StopChn(pAudioContext->ao_dev, pAudioContext->ao_chn);
    AW_MPI_AO_DestroyChn(pAudioContext->ao_dev, pAudioContext->ao_chn);
}

static void audio_test_init(struct audio_test_context *pAudioContext)
{
    audio_capture_init(pAudioContext);
    audio_playback_init(pAudioContext);
}

static void audio_test_exit(struct audio_test_context *pAudioContext)
{
    audio_capture_exit(pAudioContext);
    audio_playback_exit(pAudioContext);
}

static int aw_audio_init(struct demo_video_rtsp_context *context)
{
    int ret = 0;
    // prepare
    MPP_SYS_CONF_S stSysConf;
    memset(&stSysConf, 0, sizeof(MPP_SYS_CONF_S));
    stSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&stSysConf);
    ret = AW_MPI_SYS_Init();
    if (ret < 0)
    {
        aw_loge("fatal error! sys Init failed! ret=%d", ret);
        return ret;
    }

    audio_construct(&context->audio_test_context);
    audio_test_init(&context->audio_test_context);

    return ret;
}

static int aw_audio_exit(struct demo_video_rtsp_context *context)
{
    int ret = 0;

    audio_test_exit(&context->audio_test_context);

    ret = AW_MPI_SYS_Exit();
    if (ret != SUCCESS)
    {
        aloge("fatal error! sys exit failed!");
    }

    return ret;
}
#endif

static int catch_jpeg(catch_jpeg_config *p_jpg_config, int jpg_num, char *path)
{
    char *buf = NULL;
    int bufLen = p_jpg_config->width*p_jpg_config->height / 2;
    int ret = 0;
    int count = 0;
    AWVideoInput_State channel_state = 0;

    buf = malloc(bufLen);
    if(buf == NULL)
    {
        aw_logd("catch_jpeg, error: malloc failed");
        return -1;
    }
    memset(buf, 0, bufLen);

    int cur_len = bufLen;
    AWVideoInput_CatchJpegConfig(p_jpg_config);
    AWVideoInput_CatchJpeg_start(p_jpg_config->channel_id);
    int x = 64;
    int qp = 80;
    int64_t cur_time = get_cur_time_us();
    while (!g_context->mbExitFlag)
    {
        channel_state = AWVideoInput_Get_channel_state(p_jpg_config->channel_id);
        if (AWVideoInput_Get_csi_status(p_jpg_config->channel_id) == 0 || channel_state != VIDEO_INPUT_STATE_EXCUTING) {
            usleep(200*1000);
            aw_logd("channel %d jpg wait start", p_jpg_config->channel_id);
            continue;
        }

        if (get_cur_time_us() >= (cur_time + 10 * 1000 * 1000)) {
            cur_time = get_cur_time_us();
            cur_len = bufLen;
            int64_t time_start = get_cur_time_us() / 1000;
            ret = AWVideoInput_CatchJpeg_Take(buf, &cur_len, p_jpg_config->channel_id);
            int64_t time_end = get_cur_time_us() / 1000;
            if (ret != 0) {
                aw_loge("channel %d catch jpeg failed\n", p_jpg_config->channel_id);
                usleep(200*1000);
                continue;
            }

            char str_file_path[MAX_FILE_PATH_SIZE];
            if (count >= jpg_num)
                count = 0;

            snprintf(str_file_path, MAX_FILE_PATH_SIZE, "%s_%d.jpg", path, count);
            FILE *fpPic = fopen(str_file_path, "wb");
            if (fpPic != NULL) {
                if(ret == 0 && cur_len > 0)
                    fwrite(buf, 1, cur_len, fpPic);
                count++;
                fclose(fpPic);
                aw_logw("catch jpeg in file[%s], cost time: %lld ms, size:%d", str_file_path, time_end - time_start, cur_len);
            }

            aw_logd("channel %d, catch jpeg: buf = %p, size = %d, ret = %d, w = %d, h = %d, cnt = %d\n", p_jpg_config->channel_id,
                buf, cur_len, ret, p_jpg_config->width, p_jpg_config->height, count);
        } else {
            usleep(100 * 1000);
        }

    }
    AWVideoInput_CatchJpeg_Stop(p_jpg_config->channel_id);

    free(buf);

    return 0;
}

static void *catch_jpeg_thread(void* param)
{
    catch_jpeg_config jpg_config = *((catch_jpeg_config *)param);
    char strThreadName[32];
    sprintf(strThreadName, "catch-jpeg-chn%d", jpg_config.channel_id);
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);

    catch_jpeg(&jpg_config, 10, OUT_PUT_FILE_JPEG);

    return 0;
}

int main(int argc, char *argv[])
{
    demo_SetLogLevel(AW_LOG_LEVEL_DEBUG);
    int ret = 0;

    struct demo_video_rtsp_context *context = create_context();
    int i = 0;
    if (!context)
    {
        aw_loge("create demo video rtsp context fail!");
        return -1;
    }

    int channelId_0 = MAIN_CHANNEL_CHANNEL_ID;
    int channelId_1 = 4;
    int channelId_2 = 4;

    demo_video_param mparam;
    memset(&mparam, 0, sizeof(demo_video_param));
    mparam.c0_encoder_format = -1;
    mparam.c1_encoder_format = -1;
    mparam.pixelformat = RT_PIXEL_NUM;
    mparam.pixelformat_1 = RT_PIXEL_NUM;
    mparam.pixelformat_2 = RT_PIXEL_NUM;
    mparam.use_vipp_num = 0;
    mparam.use_vipp_num_1 = 1;
    mparam.use_vipp_num_2 = 4;
    mparam.share_buf_num = 2;
    mparam.share_buf_num_1 = 2;
    mparam.enable_sharp = 0;
    mparam.enable_tdm_raw = MAIN_CHANNEL_TDM_RAW_ENABLE;
    mparam.tdm_rxbuf_cnt = MAIN_CHANNEL_TDM_RXBUF_CNT;
    mparam.src_fps = MAIN_CHANNEL_FPS;
    mparam.dst_fps = MAIN_CHANNEL_FPS;
    mparam.product_mode = MAIN_CHANNEL_PRODUCT_MODE;
    /******** begin parse the config paramter ********/
    if (argc >= 2)
    {
        aw_logd("******************************\n");
        for(i = 1; i < (int)argc; i += 2)
        {
            ParseArgument(&mparam, argv[i], argv[i + 1]);
        }
        aw_logd("******************************\n");
    }
    else
    {
        aw_logd(" we need more arguments \n");
        PrintDemoUsage();
        //return 0;
    }

    check_param(&mparam);

    aw_logd("*demo param: c0: w&h = %d, %d; encode_format = %d, bitrate = %d",
            mparam.c0_src_w, mparam.c0_src_h, mparam.c0_encoder_format, mparam.c0_bitrate);
    aw_logd("*demo param: c1: w&h = %d, %d; encode_format = %d, bitrate = %d",
            mparam.c1_src_w, mparam.c1_src_h, mparam.c1_encoder_format, mparam.c1_bitrate);

    if(mparam.encoder_num > 0)
        max_bitstream_count = mparam.encoder_num;
    else
        max_bitstream_count = SAVE_BITSTREAM_COUNT;
    channelId_0 = mparam.use_vipp_num;
    channelId_1 = mparam.use_vipp_num_1;
    channelId_2 = mparam.use_vipp_num_2;
    VideoInputConfig config_0;
    memset(&config_0, 0, sizeof(VideoInputConfig));
    config_0.channelId = channelId_0;
    config_0.fps     = mparam.src_fps;
    config_0.dst_fps = mparam.dst_fps;
    config_0.gop     = MAIN_CHANNEL_GOP;
    config_0.product_mode = mparam.product_mode;
    config_0.mRcMode = mparam.rc_mode;
    if (config_0.mRcMode == AW_VBR)
    {
        config_0.vbr_param.uMaxBitRate = mparam.c0_bitrate; //* kb
        config_0.vbr_param.nMovingTh = 20;
        config_0.vbr_param.nQuality = 10;
        config_0.vbr_param.nIFrmBitsCoef = 10;
        config_0.vbr_param.nPFrmBitsCoef = 10;
        config_0.vbr_opt_enable = 1;
    }
#if ENABLE_GET_MOTION_SEARCH_RESULT
    if (!(config_0.mRcMode == AW_VBR ||
        PRODUCT_STATIC_IPC == config_0.product_mode ||
        PRODUCT_MOVING_IPC == config_0.product_mode ||
        PRODUCT_DOORBELL == config_0.product_mode))
    {
        aw_logw("channel %d MOTION SEARCH only for VBR mode or IPC or DOORBELL, vbr=%d, product_mode=%d",
            channelId_0, config_0.mRcMode, config_0.product_mode);
    }
#endif
    config_0.qp_range.nMinqp = MAIN_CHANNEL_I_MIN_QP;
    config_0.qp_range.nMaxqp = MAIN_CHANNEL_I_MAX_QP;
    config_0.qp_range.nMinPqp = MAIN_CHANNEL_P_MIN_QP;
    config_0.qp_range.nMaxPqp = MAIN_CHANNEL_P_MAX_QP;
    config_0.qp_range.nQpInit = MAIN_CHANNEL_INIT_QP;
    config_0.profile = VENC_H264ProfileMain;
    config_0.level   = VENC_H264Level51;
    config_0.pixelformat = mparam.pixelformat;
    config_0.enable_sharp = mparam.enable_sharp;
    config_0.vin_buf_num = mparam.vin_buf_num;
    config_0.bonline_channel = mparam.bonline_channel;
    config_0.share_buf_num = mparam.share_buf_num;
    config_0.en_16_align_fill_data = 0;
    config_0.breduce_refrecmem = MAIN_CHANNEL_REDUCE_REFREC_MEM;
    config_0.enable_tdm_raw = mparam.enable_tdm_raw;
    config_0.tdm_rxbuf_cnt = mparam.tdm_rxbuf_cnt;
    aw_logd("ch%d enable_tdm_raw:%d, tdm_rxbuf_cnt:%d", config_0.channelId,
        config_0.enable_tdm_raw, config_0.tdm_rxbuf_cnt);
    init_color_space(&config_0.venc_video_signal);
    if (mparam.tdm_spdn_en) {
        aw_logd("ch%d enable_tdm_spdn_en, tdm_spdn_vaild_num:%d, tdm_spdn_invaild_num:%d", config_0.channelId,
                mparam.tdm_spdn_vaild_num,  mparam.tdm_spdn_invaild_num);
        config_0.tdm_spdn_cfg.tdm_speed_down_en = 1;
        config_0.tdm_spdn_cfg.tdm_tx_valid_num = mparam.tdm_spdn_vaild_num;
        config_0.tdm_spdn_cfg.tdm_tx_invalid_num = mparam.tdm_spdn_invaild_num;
    }
    config_0.output_mode = OUTPUT_MODE_STREAM;
    config_0.width      = mparam.c0_src_w;
    config_0.height     = mparam.c0_src_h;
    config_0.dst_width      = mparam.c0_dst_w;
    config_0.dst_height     = mparam.c0_dst_h;
    config_0.bitrate    = mparam.c0_bitrate;
    config_0.encodeType = mparam.c0_encoder_format;
    config_0.drop_frame_num = 0;
    config_0.enable_wdr = 0;
    config_0.dma_merge_mode = mparam.dma_merge_mode;
    aw_logd("mparam.dma_merge_mode = %d\n", mparam.dma_merge_mode);
    if (config_0.bonline_channel && (config_0.dma_merge_mode >= DMA_STITCH_HORIZONTAL)) {
        config_0.bEnableMultiOnlineSensor = 1;
        config_0.bEnableImageStitching = 1;
    }
    /* Only RTVI_DMA_STITCH_VERTICAL support insert dma overlay */
    if (config_0.dma_merge_mode == DMA_STITCH_VERTICAL) {
        if (mparam.dma_overlay_enable) {
            config_0.dma_overlay_ctx.dma_overlay_en = 1;
            if (mparam.dma_overlay_width == 0 || mparam.dma_overlay_height == 0) {
                aw_logd("mparam.dma_overlay: (%d, %d), set default 1920*336!\n", mparam.dma_overlay_width, mparam.dma_overlay_height);
                config_0.dma_overlay_ctx.overlay_width = 1920;
                config_0.dma_overlay_ctx.overlay_height = 336;
            } else {
                config_0.dma_overlay_ctx.overlay_width = mparam.dma_overlay_width;
                config_0.dma_overlay_ctx.overlay_height = mparam.dma_overlay_height;
            }
            aw_logd("It will set dma_overlay: (%d, %d)\n", config_0.dma_overlay_ctx.overlay_width,
                config_0.dma_overlay_ctx.overlay_height);
            config_0.dma_overlay_ctx.length = config_0.dma_overlay_ctx.overlay_width * config_0.dma_overlay_ctx.overlay_height
                * 3 / 2;
            config_0.dma_overlay_ctx.overlay_data = (unsigned char *)malloc(config_0.dma_overlay_ctx.length);
            if (config_0.dma_overlay_ctx.overlay_data) {
                create_yuv_for_test_dma_overlay(&config_0.dma_overlay_ctx);
            } else {
                aw_loge("overlay_data malloc failed!\n");
            }
        } else {
            aw_logw("It will not set dma overlay, please ensure that the resolution is correct\n");
        }
    }
    config_0.dma_merge_scaler_cfg.scaler_en = mparam.scaler_en;
    if (config_0.dma_merge_scaler_cfg.scaler_en) {
        config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.width = mparam.dma_merge_scaler_sensorA_width;
        config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.height = mparam.dma_merge_scaler_sensorA_height;
        config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.width = mparam.dma_merge_scaler_sensorB_width;
        config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.height = mparam.dma_merge_scaler_sensorB_height;
        aw_logd("channelId:%d, SensorA: %dx%d, SensorB: %dx%d\n", config_0.channelId, config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.width,
            config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.height, config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.width,
            config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.height);
    }

#if ENABLE_TEST_SET_CAMERA_MOVE_STATUS
    config_0.enable_isp2ve_linkage = 1;
    config_0.enable_ve2isp_linkage = 1;
#else
    config_0.enable_isp2ve_linkage = 1;
    config_0.enable_ve2isp_linkage = 1;
#endif
    if (config_0.encodeType == 1)   //jpg encode
    {
        config_0.jpg_quality = 80;
        if (mparam.encoder_num > 1)
        {
            config_0.jpg_mode = mparam.jpg_mode = 1;
            config_0.bitrate = 12*1024*1024;
            config_0.bit_rate_range.bitRateMin = 10*1024*1024;
            config_0.bit_rate_range.bitRateMax = 14*1024*1024;
        }
    }

    init_obj_config(context);
    struct sigaction act;
    act.sa_handler = handle_exit;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;

    if (sigaction(SIGINT, &act, NULL) < 0)
        aw_loge("install signal error\n");

    g_context = context;
    sem_init(&context->wait_sem, 0, 0);

    AWVideoInput_Init();

    struct demo_video_rtsp_obj *obj = &context->obj[config_0.channelId];
    if (0 != start_obj(obj, &config_0))
        goto _exit1;

    aw_logd("awChn[%d] 3dnr:%d", config_0.channelId, mparam.en_3d_nr);
    AWVideoInput_Set3dNR(config_0.channelId, mparam.en_3d_nr);

    if (mparam.enable_p_intra_refresh) {
        VencCyclicIntraRefresh sIntraRefresh;
        sIntraRefresh.bEnable = 1;
        sIntraRefresh.nBlockNumber = 10;
        AWVideoInput_SetPIntraRefresh(config_0.channelId, &sIntraRefresh);
    }

#ifdef SUPPORT_MOTION_SEARCH
    memset(&obj->motion_search_param, 0, sizeof(VencMotionSearchParam));
    obj->motion_search_param.en_motion_search = 1;
    obj->motion_search_param.update_interval = 3;
    obj->motion_search_param.dis_default_para = 0;

    AWVideoInput_SetMotionSearchParam(config_0.channelId, &obj->motion_search_param);

    AWVideoInput_GetMotionSearchParam(config_0.channelId, &obj->motion_search_param);
    unsigned int size = obj->motion_search_param.hor_region_num * obj->motion_search_param.ver_region_num * sizeof(VencMotionSearchRegion);
    if (0 < size) {
        obj->motion_result.region = (VencMotionSearchRegion *)malloc(size);
        if (NULL == obj->motion_result.region)
        {
            aw_loge("fatal error! malloc region failed! size=%d", size);
        }
        else
        {
            memset(obj->motion_result.region, 0, size);
        }
    }
    else
    {
        aw_loge("fatal error! invalid size=%d, hor_region_num:%d, ver_region_num:%d",
            size, obj->motion_search_param.hor_region_num, obj->motion_search_param.ver_region_num);
    }
#endif

    VideoInputConfig config_1;
    memset(&config_1, 0, sizeof(VideoInputConfig));
    if (mparam.en_second_channel)
    {
        config_1.channelId = mparam.use_vipp_num_1;
        config_1.fps     = mparam.src_fps;
        config_1.gop     = mparam.dst_fps;
        config_1.product_mode = mparam.product_mode;;
        config_1.mRcMode     = mparam.rc_mode;;
        if (config_1.mRcMode == AW_VBR)
        {
            config_1.vbr_param.uMaxBitRate = mparam.c1_bitrate; //* kb
            config_1.vbr_param.nMovingTh = 20;
            config_1.vbr_param.nQuality = 10;
            config_1.vbr_param.nIFrmBitsCoef = 10;
            config_1.vbr_param.nPFrmBitsCoef = 10;
        }
        config_1.qp_range.nMinqp = MAIN_CHANNEL_I_MIN_QP;
        config_1.qp_range.nMaxqp = MAIN_CHANNEL_I_MAX_QP;
        config_1.qp_range.nMinPqp = MAIN_CHANNEL_P_MIN_QP;
        config_1.qp_range.nMaxPqp = MAIN_CHANNEL_P_MAX_QP;
        config_1.qp_range.nQpInit = MAIN_CHANNEL_INIT_QP;
        config_1.profile = VENC_H264ProfileMain;
        config_1.level   = VENC_H264Level51;

        init_color_space(&config_1.venc_video_signal);
        config_1.output_mode = OUTPUT_MODE_STREAM;
        config_1.width      = mparam.c1_src_w;
        config_1.height     = mparam.c1_src_h;
        config_1.bitrate    = mparam.c1_bitrate;
        if (config_1.fps)
        {
            config_1.vbv_thresh_size = config_1.bitrate / 8 / config_1.fps * 15;
        }
        config_1.vbv_buf_size = config_1.bitrate / 8 * VE_VBV_CACHE_TIME + config_1.vbv_thresh_size;
        config_1.encodeType = mparam.c1_encoder_format;
        config_1.pixelformat = mparam.pixelformat_1;
        config_1.enable_sharp = 1;
        config_1.bonline_channel = mparam.bonline_channel_1;
        config_1.share_buf_num = mparam.share_buf_num_1;
        config_1.vin_buf_num = mparam.vin_buf_num;//for example, not set, kernel will set to 3
        config_1.breduce_refrecmem = 1;
#if ENABLE_TEST_SET_CAMERA_MOVE_STATUS
        config_1.enable_ve2isp_linkage = 1;
#else
        config_1.enable_ve2isp_linkage = 0;
#endif
        if (config_1.encodeType == 1)   //jpg encode
        {
            config_1.jpg_quality = 80;
            if (mparam.encoder_num > 1)
            {
                config_1.jpg_mode = mparam.jpg_mode = 1;
                config_1.bitrate = 12*1024*1024;
                config_1.bit_rate_range.bitRateMin = 10*1024*1024;
                config_1.bit_rate_range.bitRateMax = 14*1024*1024;
            }
        }

        config_1.dma_merge_mode = mparam.dma_merge_mode_1;
        aw_logd("config_1.dma_merge_mode = %d\n", config_1.dma_merge_mode);
        if (config_1.bonline_channel && (config_1.dma_merge_mode >= DMA_STITCH_HORIZONTAL)) {
            config_1.bEnableMultiOnlineSensor = 1;
            config_1.bEnableImageStitching = 1;
        }
        config_1.dma_merge_scaler_cfg.scaler_en = mparam.scaler_en_1;
        config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.width = mparam.dma_merge_scaler_sensorA_width_1;
        config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.height = mparam.dma_merge_scaler_sensorA_height_1;
        config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.width = mparam.dma_merge_scaler_sensorB_width_1;
        config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.height = mparam.dma_merge_scaler_sensorB_height_1;
        aw_logd("channelId:%d, SensorA: %dx%d, SensorB: %dx%d\n", config_1.channelId, config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.width,
            config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.height, config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.width,
            config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.height);

        if (0 != start_obj(&context->obj[config_1.channelId], &config_1))
            goto _exit0;
    }

#ifdef SUPPORT_AUDIO_TEST
    aw_audio_init(context);
#endif

    if (mparam.en_third_channel) {
        static catch_jpeg_config jpg_config;
        memset(&jpg_config, 0, sizeof(catch_jpeg_config));
        jpg_config.channel_id = channelId_2;
        jpg_config.width = mparam.jpg_width;
        jpg_config.height = mparam.jpg_heigh;
        jpg_config.qp = 80;

#if 1
        memset(&jpg_config.overlay_info, 0, sizeof(VideoInputOSD));
        jpg_config.overlay_info.osd_num = 1;

        int index = 0;
        jpg_config.overlay_info.item_info[index].osd_type = COVER_OVERLAY;
        jpg_config.overlay_info.item_info[index].start_x = 64;
        jpg_config.overlay_info.item_info[index].start_y = 128;
        jpg_config.overlay_info.item_info[index].widht    = 64;
        jpg_config.overlay_info.item_info[index].height = 32;
        jpg_config.overlay_info.item_info[index].cover_yuv.cover_y = 0;
        jpg_config.overlay_info.item_info[index].cover_yuv.cover_u = 0;
        jpg_config.overlay_info.item_info[index].cover_yuv.cover_v = 0x64;
        ret |= init_overlay_info(&jpg_config.overlay_info, index);
#endif

        pthread_create(&context->catch_jpeg_thread, NULL, catch_jpeg_thread, (void*)&jpg_config);
    }

#ifdef SUPPORT_PDET
    // pdet
    w_ratio_0 =  (double)PDET_VI_INPUT_W / PDET_INPUT_W;
    h_ratio_0 =  (double)PDET_VI_INPUT_H / PDET_INPUT_H;

    w_ratio_1 =  (double)mparam.c0_src_w / PDET_VI_INPUT_W;
    h_ratio_1 =  (double)mparam.c0_src_h / PDET_VI_INPUT_H;

    VideoInputConfig config_2;
    memset(&config_2, 0, sizeof(VideoInputConfig));
    config_2.channelId = channelId_2;
    config_2.gop     = 30;
    config_2.pixelformat = 14;

    init_color_space(&config_2.venc_video_signal);
    config_2.output_mode = OUTPUT_MODE_YUV;
    config_2.width      = PDET_VI_INPUT_W;
    config_2.height     = PDET_VI_INPUT_H;
    config_2.bitrate    = 1024; //* kb
    config_2.encodeType = 0;    //0:h264 1:mjpeg 2:h265

    SampleDewbInfo mDewbInfo;
    memset(&mDewbInfo, 0, sizeof(SampleDewbInfo));
    mDewbInfo.mInputInfo.mWidth = config_2.width;
    mDewbInfo.mInputInfo.mHeight = config_2.height;
    mDewbInfo.mOutputInfo.mWidth = PDET_INPUT_W;
    mDewbInfo.mOutputInfo.mHeight = PDET_INPUT_H;

    SamplePdetInfo mPdetInfo;
    memset(&mPdetInfo, 0, sizeof(SamplePdetInfo));
    mPdetInfo.pdet_conf_thres = 0.3;
    mPdetInfo.pdet_input_w = PDET_INPUT_W;
    mPdetInfo.pdet_input_h = PDET_INPUT_H;
    mPdetInfo.pdet_input_c = PDET_INPUT_C;

    MotionPdetParam *pMotionPdetParam = &context->pdet_test_context.motion_pdet_param;
    MotionDetectContext *pMotionDetectContext = &pMotionPdetParam->mMotionDetectContext;

    pMotionPdetParam->pDewbInfo = &mDewbInfo;
    pMotionPdetParam->pPdetInfo = &mPdetInfo;

    context->pdet_test_context.channel_id = config_2.channelId;
    pMotionDetectContext->mMdStaCfg.nPicWidth = rt_ALIGN_XXB(16, config_2.width);
    pMotionDetectContext->mMdStaCfg.nPicStride = rt_ALIGN_XXB(16, config_2.width);
    pMotionDetectContext->mMdStaCfg.nPicHeight = rt_ALIGN_XXB(16, config_2.height);
    pMotionDetectContext->mMdDynCfg.nHorRegionNum = pMotionDetectContext->mMdStaCfg.nPicWidth / 16;
    pMotionDetectContext->mMdDynCfg.nVerRegionNum = pMotionDetectContext->mMdStaCfg.nPicHeight / 16;
    pMotionDetectContext->mMdDynCfg.bDefaultCfgDis = 1;
    pMotionDetectContext->mMdDynCfg.bMorphologEn = 0;
    pMotionDetectContext->mMdDynCfg.nLargeMadTh = 10;
    pMotionDetectContext->mMdDynCfg.nBackgroundWeight = 0;
    pMotionDetectContext->mMdDynCfg.fLargeMadRatioTh = 10.0;

    pMotionDetectContext->mJudgeMotionNum = 50;
    pMotionDetectContext->mMotionDynamicThres = 0.43;
    pMotionDetectContext->mMotionPdetThres = 0.4;

    motion_pdet_set_sensitivity(pMotionPdetParam, MOTION_PDET_SENSITIVITY_MIDDLE);

    aw_logd("mDewbInfo, in w:%d, h:%d, out w:%d, h:%d\n", mDewbInfo.mInputInfo.mWidth, mDewbInfo.mInputInfo.mHeight,
                mDewbInfo.mOutputInfo.mWidth, mDewbInfo.mOutputInfo.mHeight);
    aw_logd("mPdetInfo, w:%d h:%d\n", mPdetInfo.pdet_input_w, mPdetInfo.pdet_input_h);

    motion_pdet_init(pMotionPdetParam);
    pthread_create(&context->pdet_test_thread, NULL, runPdet, (void *)context);
#endif

    sem_wait(&context->wait_sem);

#ifdef SUPPORT_AUDIO_TEST
    aw_audio_exit(context);
#endif
#ifdef SUPPORT_PDET
    pthread_join(context->pdet_test_thread, NULL);
#endif
_exit0:
    if (mparam.en_third_channel) {
        pthread_join(context->catch_jpeg_thread, NULL);
    }
    for (i = 0; i < DEMO_VIDEO_RTSP_MAX_OBJ_NUM; i++)
        stop_obj(&context->obj[i]);
_exit1:
#ifdef SUPPORT_PDET
    motion_pdet_deinit(pMotionPdetParam);
#endif
    AWVideoInput_DeInit();
    sem_destroy(&context->wait_sem);
    destroy_context(context);

    return 0;
}
