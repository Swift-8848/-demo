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
  demonstrate rtmedia mjpeg dual stream function.

```
make menuconfig
Allwinner-> rt_media-mpp_demo selection -> demo_mjpeg_dual_stream
```

  one jpeg uses 3 APP Segments to contain h264/h265 frame, so one frame size should <= JPEG_MAX_APPSEG_DATA_LEN*3,
  start from M_APP7 = 0xe7, to APP9.
*/
#define LOG_TAG "demo_mjpeg_dual_stream"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <semaphore.h>
#include <signal.h>

//#include <linux/videodev2.h>
//#include <media/sunxi_camera_v2.h>

#include <plat_log.h>
#include <confparser.h>

#include <aw_util.h>

#include "demo_mjpeg_dual_stream.h"
#include "demo_mjpeg_dual_stream_config.h"

#define JPEG_MAX_APPSEG_DATA_LEN (65536 - 13)

DemoMjpegDualStreamContext *gpDemoMjpegDualStreamContext = NULL;

static void handle_exit(int signo)
{
    alogd("user want to exit!");
    if(NULL != gpDemoMjpegDualStreamContext)
    {
        cdx_sem_up(&gpDemoMjpegDualStreamContext->finish_sem);
    }
}

static void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
    int ret;
    DemoMjpegDualStreamContext *pContext = gpDemoMjpegDualStreamContext;

    if(stream_info->data0 != NULL && stream_info->size0 > 0)
    {
        uint64_t cur_time = get_cur_time_us();

        uint64_t pts = stream_info->pts; //unit:us
        uint64_t pts_in_seconds = pts/1000/1000;

        if(pContext->nStreamCount%15 == 0)
        {
            alogd("AWChn[%d] data-len:%p-%d,%p-%d,%p-%d, cnt = %d, kf = %d, exp_time=%dus, pts = %llu us(%llu s), diff = %llu ms,"
                "cur_time = %llu us, time-pts-diff = %llu ms",
                stream_info->channel_id, stream_info->data0, stream_info->size0, stream_info->data1, stream_info->size1,
                stream_info->data2, stream_info->size2, pContext->nStreamCount, stream_info->keyframe_flag, stream_info->exposureTime,
                pts, pts/1000000, (pts - pContext->pre_pts)/1000, cur_time, (cur_time - pts)/1000);
        }

        if(pts_in_seconds != pContext->pre_pts_in_seconds)
        {
            alogd("AWChn[%d] get video stream, fps:%d, streamCount:%d", stream_info->channel_id, pContext->cb_stream_cnt_in_seconds,
                pContext->nStreamCount);
            pContext->pre_pts_in_seconds = pts_in_seconds;
            pContext->cb_stream_cnt_in_seconds = 0;
        }
        pContext->cb_stream_cnt_in_seconds++;

        pContext->pre_pts = pts;

        if (NULL == pContext->pMainFile)
        {
            if (strlen(pContext->stConfig.strVideoFile) > 0)
            {
                pContext->pMainFile = fopen(pContext->stConfig.strVideoFile, "wb");
                if (NULL == pContext->pMainFile)
                {
                    aloge("fatal error! open file[%s] fail", pContext->stConfig.strVideoFile);
                }
            }
        }
        if (pContext->pMainFile)
        {
            if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
            {
                fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, pContext->pMainFile);
            }
            fwrite(stream_info->data0, stream_info->size0, 1, pContext->pMainFile);
            if (stream_info->size1)
                fwrite(stream_info->data1, 1, stream_info->size1, pContext->pMainFile);
            if (stream_info->size2)
                fwrite(stream_info->data2, 1, stream_info->size2, pContext->pMainFile);
        }
    }
    else
    {
        aloge("fatal error! stream data: data = %p, len = %d, streamCount:%d", stream_info->data0, stream_info->size0,
            pContext->nStreamCount);
        return;
    }
    pContext->nStreamCount++;
}

static void video_substream_cb(const AWVideoInput_StreamInfo* stream_info)
{
    int ret;
    DemoMjpegDualStreamContext *pContext = gpDemoMjpegDualStreamContext;

    if(stream_info->data0 != NULL && stream_info->size0 > 0)
    {
        uint64_t cur_time = get_cur_time_us();

        uint64_t pts = stream_info->pts; //unit:us
        uint64_t pts_in_seconds = pts/1000/1000;

        if(pContext->nSubStreamCount%15 == 0)
        {
            alogd("AWChn[%d] data-len:%p-%d,%p-%d,%p-%d, cnt = %d, kf = %d, exp_time=%dus, pts = %llu us(%llu s), diff = %llu ms,"
                "cur_time = %llu us, time-pts-diff = %llu ms",
                stream_info->channel_id, stream_info->data0, stream_info->size0, stream_info->data1, stream_info->size1,
                stream_info->data2, stream_info->size2, pContext->nSubStreamCount, stream_info->keyframe_flag,
                stream_info->exposureTime, pts, pts/1000000, (pts - pContext->pre_subpts)/1000, cur_time, (cur_time - pts)/1000);
        }

        if(pts_in_seconds != pContext->pre_subpts_in_seconds)
        {
            alogd("AWChn[%d] get video stream, fps:%d, subStreamCount:%d", stream_info->channel_id,
                pContext->cb_substream_cnt_in_seconds, pContext->nSubStreamCount);
            pContext->pre_subpts_in_seconds = pts_in_seconds;
            pContext->cb_substream_cnt_in_seconds = 0;
        }
        pContext->cb_substream_cnt_in_seconds++;

        pContext->pre_subpts = pts;

        int nDataLen = stream_info->size0 + stream_info->size1 + stream_info->size2;
        if (stream_info->keyframe_flag)
        {
            if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
            {
                nDataLen += stream_info->sps_pps_size;
            }
            else
            {
                aloge("fatal error! why encType[%d] spspps[%d-%d-%p] not ready?", pContext->stSubChnConfig.encodeType,
                    stream_info->b_insert_sps_pps, stream_info->sps_pps_size, stream_info->sps_pps_buf);
            }
        }
        if (nDataLen > RT_MAX_INSERT_FRAME_LEN)
        {
            aloge("fatal error! stream data too long[%d>%d], jpeg Appn will not support!", nDataLen, RT_MAX_INSERT_FRAME_LEN);
        }
        if (NULL == pContext->pSubStreamBuf)
        {
            pContext->pSubStreamBuf = (char *)malloc(nDataLen);
            if (pContext->pSubStreamBuf)
            {
                alogd("malloc [%d]bytes for sub stream buf", nDataLen);
                pContext->nSubStreamBufSize = nDataLen;
            }
            else
            {
                aloge("fatal error! malloc [%d]bytes fail", nDataLen);
                pContext->nSubStreamBufSize = 0;
            }
        }
        else
        {
            if (pContext->nSubStreamBufSize < nDataLen)
            {
                char *pNewBuf = (char *)realloc((void *)pContext->pSubStreamBuf, nDataLen);
                if (pNewBuf != NULL)
                {
                    alogd("realloc [%d->%d]bytes, %p->%p", pContext->nSubStreamBufSize, nDataLen, pContext->pSubStreamBuf, pNewBuf);
                    pContext->pSubStreamBuf = pNewBuf;
                    pContext->nSubStreamBufSize = nDataLen;
                }
                else
                {
                    aloge("fatal error! realloc [%d]bytes fail!", nDataLen);
                }
            }
        }
        char *p = pContext->pSubStreamBuf;
        if (stream_info->keyframe_flag)
        {
            memcpy(p, stream_info->sps_pps_buf, stream_info->sps_pps_size);
            p += stream_info->sps_pps_size;
        }
        if (stream_info->size0 > 0)
        {
            memcpy(p, stream_info->data0, stream_info->size0);
            p += stream_info->size0;
        }
        if (stream_info->size1 > 0)
        {
            memcpy(p, stream_info->data1, stream_info->size1);
            p += stream_info->size1;
        }
        if (stream_info->size2 > 0)
        {
            memcpy(p, stream_info->data2, stream_info->size2);
            p += stream_info->size2;
        }

        //insert to main mjpeg stream, if stream_len <= RT_MAX_INSERT_FRAME_LEN, then  must insert success, because h264 stream
        // can't lost frame, or else will lead to decoding error. But if stream_len is too large, we should discard it.
        if (pContext->stConfig.bEnableInsertSubStream)
        {
            int nWaitNum = 0;
            while (1)
            {
                VENC_BUF_STATUS eStatus = BUF_IDLE;
                ret = AWVideoInput_GetInsertDataBufStatus(pContext->stMainChnConfig.channelId, &eStatus);
                if (0 == ret)
                {
                    if (BUF_IDLE == eStatus)
                    {
                        VencInsertData InsertData;
                        memset(&InsertData, 0, sizeof(InsertData));
                        InsertData.pBuffer = (unsigned char *)pContext->pSubStreamBuf;
                        InsertData.nDataLen = nDataLen;
                        InsertData.nFrameRate = pContext->stConfig.nSubVideoFrameRate;
                        alogv("status:%d, buf:%p, len:%d, framerate:%d", InsertData.eStatus, InsertData.pBuffer, InsertData.nDataLen,
                            InsertData.nFrameRate);
                        ret = AWVideoInput_SetInsertData(pContext->stMainChnConfig.channelId, &InsertData);
                        if (ret != 0)
                        {
                            aloge("fatal error! AWChn[%d] SetInsertData failed:%d!", pContext->stMainChnConfig.channelId, ret);
                        }
                        if (nWaitNum > 0)
                        {
                            alogw("Be careful! AWChn[%d] wait jpeg enc bufStatus idle %dms!", pContext->stMainChnConfig.channelId, nWaitNum*10);
                        }
                        break;
                    }
                    else
                    {
                        usleep(10*1000);
                        nWaitNum++;
                        continue;
                    }
                }
                else
                {
                    aloge("fatal error! AWChn[%d] GetInsertDataBufStatus failed:%d!", pContext->stMainChnConfig.channelId, ret);
                    usleep(10*1000);
                    nWaitNum++;
                    continue;
                }
            }
        }

        if (NULL == pContext->pSubFile)
        {
            if (strlen(pContext->stConfig.strSubVideoFile) > 0)
            {
                pContext->pSubFile = fopen(pContext->stConfig.strSubVideoFile, "wb");
                if (NULL == pContext->pSubFile)
                {
                    aloge("fatal error! open file[%s] fail", pContext->stConfig.strSubVideoFile);
                }
            }
        }
        if (pContext->pSubFile)
        {
            fwrite(pContext->pSubStreamBuf, 1, nDataLen, pContext->pSubFile);
        }
    }
    else
    {
        aloge("fatal error! stream data: data = %p, len = %d, streamCount:%d", stream_info->data0, stream_info->size0,
            pContext->nSubStreamCount);
        return;
    }
    pContext->nSubStreamCount++;
}

static int parseCmdLine(DemoMjpegDualStreamContext *pContext, int argc, char** argv)
{
    int ret = FAILURE;

    if(argc <= 1)
    {
        alogd("use default config.");
        return SUCCESS;
    }
    while (*argv)
    {
       if (!strcmp(*argv, "-path"))
       {
          argv++;
          if (*argv)
          {
              ret = SUCCESS;
              if (strlen(*argv) >= MAX_FILE_PATH_SIZE)
              {
                 aloge("fatal error! file path[%s] too long:!", *argv);
              }

              strncpy(pContext->stCmdLineParam.strConfigFilePath, *argv, MAX_FILE_PATH_SIZE-1);
              pContext->stCmdLineParam.strConfigFilePath[MAX_FILE_PATH_SIZE-1] = '\0';
          }
       }
       else if(!strcmp(*argv, "-h"))
       {
            printf("CmdLine param:\n"
                "\t-path /mnt/extsd/demo_mjpeg_dual_stream.conf\n");
            break;
       }
       else if (*argv)
       {
          argv++;
       }
    }

    return ret;
}

static RT_PIXELFORMAT_TYPE parsePixelFormat(char *ptr)
{
    RT_PIXELFORMAT_TYPE ePixFormat = RT_PIXEL_NUM;
    if (ptr != NULL)
    {
        if (!strcmp(ptr, "nv12"))
        {
            ePixFormat = RT_PIXEL_YUV420SP;
        }
        else if (!strcmp(ptr, "nv21"))
        {
            ePixFormat = RT_PIXEL_YVU420SP;
        }
        else if (!strcmp(ptr, "yu12"))
        {
            ePixFormat = RT_PIXEL_YUV420P;
        }
        else if (!strcmp(ptr, "yv12"))
        {
            ePixFormat = RT_PIXEL_YVU420P;
        }
        else if (!strcmp(ptr, "aw_lbc_2_5x"))
        {
            ePixFormat = RT_PIXEL_LBC_25X;
        }
        else if (!strcmp(ptr, "aw_lbc_2_0x"))
        {
            ePixFormat = RT_PIXEL_LBC_2X;
        }
        else
        {
            aloge("fatal error! wrong src pixfmt:%s", ptr);
        }
    }
    return ePixFormat;
}

static RT_VENC_CODEC_TYPE parseVencCodecType(char *ptr)
{
    RT_VENC_CODEC_TYPE eVideoEncodeType = RT_VENC_CODEC_H264;
    if(!strcmp(ptr, "H.264"))
    {
        eVideoEncodeType = RT_VENC_CODEC_H264;
    }
    else if(!strcmp(ptr, "MJPEG"))
    {
        eVideoEncodeType = RT_VENC_CODEC_JPEG;
    }
    else if(!strcmp(ptr, "H.265"))
    {
        eVideoEncodeType = RT_VENC_CODEC_H265;
    }
    else
    {
        aloge("fatal error! video encode type[%s] is unsupported", ptr);
    }
    return eVideoEncodeType;
}

static int loadConfigPara(DemoMjpegDualStreamContext *pContext, const char *pConfPath)
{
	char *ptr = NULL;
    pContext->stConfig.nVippId = 0;
    pContext->stConfig.nVippBufNum = 3;
    pContext->stConfig.ePixFormat = RT_PIXEL_LBC_25X;
    pContext->stConfig.nVippCaptureWidth = 1280;
    pContext->stConfig.nVippCaptureHeight = 720;
    pContext->stConfig.nVippFrameRate = 20;
    pContext->stConfig.nVideoFrameRate = 20;
    pContext->stConfig.nVideoWidth = 1280;
    pContext->stConfig.nVideoHeight = 720;
    pContext->stConfig.nVideoBitrate = 20000000;
    strcpy(pContext->stConfig.strVideoFile, "/mnt/extsd/test.raw");
    pContext->stConfig.bEnableInsertSubStream = true;
    pContext->stConfig.nSubVippId = 4;
    pContext->stConfig.nSubVippBufNum = 3;
    pContext->stConfig.eSubPixFormat = RT_PIXEL_YUV420SP;
    pContext->stConfig.nSubVippCaptureWidth = 640;
    pContext->stConfig.nSubVippCaptureHeight = 360;
    pContext->stConfig.nSubVippFrameRate = 20;
    pContext->stConfig.nSubVideoFrameRate = 10;
    pContext->stConfig.nSubVideoWidth = 640;
    pContext->stConfig.nSubVideoHeight = 360;
    pContext->stConfig.eSubVideoEncodeType = RT_VENC_CODEC_H264;
    pContext->stConfig.nSubVideoBitrate = 1000000;
    pContext->stConfig.eSubVideoProductMode = PRODUCT_STATIC_IPC;
    pContext->stConfig.eSubVideoRcMode = AW_VBR;
    strcpy(pContext->stConfig.strSubVideoFile, "/mnt/extsd/sub.raw");
    pContext->stConfig.nTestDuration = 10;

    if (pConfPath != NULL)
    {
        CONFPARSER_S stConfParser;
        if (createConfParser(pConfPath, &stConfParser) != 0)
        {
            aloge("load conf fail!");
            return -1;
        }
        pContext->stConfig.nVippId = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIPP_ID, 0);
        pContext->stConfig.nVippBufNum = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIPP_BUF_NUM, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIPP_PIXFORMAT, NULL);
        pContext->stConfig.ePixFormat = parsePixelFormat(ptr);
        pContext->stConfig.nVippCaptureWidth = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIPP_CAPTURE_WIDTH, 0);
        pContext->stConfig.nVippCaptureHeight = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIPP_CAPTURE_HEIGHT, 0);
        pContext->stConfig.nVippFrameRate = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIPP_FRAME_RATE, 0);
        pContext->stConfig.nVideoFrameRate = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIDEO_FRAME_RATE, 0);
        pContext->stConfig.nVideoWidth = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIDEO_WIDTH, 0);
        pContext->stConfig.nVideoHeight = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIDEO_HEIGHT, 0);
        pContext->stConfig.nVideoBitrate = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIDEO_BITRATE, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_MJPEG_DUAL_STREAM_VIDEO_FILE, NULL);
        strcpy(pContext->stConfig.strVideoFile, ptr);
        pContext->stConfig.bEnableInsertSubStream = (bool)GetConfParaInt(&stConfParser,
            DEMO_MJPEG_DUAL_STREAM_ENABLE_INSERT_SUB_STREAM, 0);
        pContext->stConfig.nSubVippId = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIPP_ID, 0);
        pContext->stConfig.nSubVippBufNum = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIPP_BUF_NUM, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIPP_PIXFORMAT, NULL);
        pContext->stConfig.eSubPixFormat = parsePixelFormat(ptr);
        pContext->stConfig.nSubVippCaptureWidth = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIPP_CAPTURE_WIDTH,
            0);
        pContext->stConfig.nSubVippCaptureHeight = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIPP_CAPTURE_HEIGHT,
            0);
        pContext->stConfig.nSubVippFrameRate = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIPP_FRAME_RATE, 0);
        pContext->stConfig.nSubVideoFrameRate = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_FRAME_RATE, 0);
        pContext->stConfig.nSubVideoWidth = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_WIDTH, 0);
        pContext->stConfig.nSubVideoHeight = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_HEIGHT, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_ENCODE_TYPE, 0);
        pContext->stConfig.eSubVideoEncodeType = parseVencCodecType(ptr);
        pContext->stConfig.nSubVideoBitrate = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_BITRATE, 0);
        pContext->stConfig.eSubVideoProductMode = (eVencProductMode)GetConfParaInt(&stConfParser,
            DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_PRODUCT_MODE, 0);
        pContext->stConfig.eSubVideoRcMode = (VENC_RC_MODE)GetConfParaInt(&stConfParser,
            DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_RC_MODE, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_MJPEG_DUAL_STREAM_SUB_VIDEO_FILE, NULL);
        strcpy(pContext->stConfig.strSubVideoFile, ptr);
        pContext->stConfig.nTestDuration = GetConfParaInt(&stConfParser, DEMO_MJPEG_DUAL_STREAM_TEST_DURATION, 0);
        destroyConfParser(&stConfParser);
    }

    alogd("config params: vipp[%d],bufNum[%d],pixfmt[%d],srcCap[%dx%d-%d],dstEnc[%dx%d-%d],bitrate[%d],videoFile[%s],"
        "enableInsert[%d], subStreamParam:%d-%d-%d-%dx%d-%d-%dx%d-%d,subEncType[%d],%d-%d-%d-[%s],duration:%d",
        pContext->stConfig.nVippId, pContext->stConfig.nVippBufNum, pContext->stConfig.ePixFormat,
        pContext->stConfig.nVippCaptureWidth, pContext->stConfig.nVippCaptureHeight, pContext->stConfig.nVippFrameRate,
        pContext->stConfig.nVideoWidth, pContext->stConfig.nVideoHeight, pContext->stConfig.nVideoFrameRate,
        pContext->stConfig.nVideoBitrate, pContext->stConfig.strVideoFile, pContext->stConfig.bEnableInsertSubStream,
        pContext->stConfig.nSubVippId, pContext->stConfig.nSubVippBufNum, pContext->stConfig.eSubPixFormat,
        pContext->stConfig.nSubVippCaptureWidth, pContext->stConfig.nSubVippCaptureHeight, pContext->stConfig.nSubVippFrameRate,
        pContext->stConfig.nSubVideoWidth, pContext->stConfig.nSubVideoHeight, pContext->stConfig.nSubVideoFrameRate,
        pContext->stConfig.eSubVideoEncodeType, pContext->stConfig.nSubVideoBitrate, pContext->stConfig.eSubVideoProductMode,
        pContext->stConfig.eSubVideoRcMode, pContext->stConfig.strSubVideoFile, pContext->stConfig.nTestDuration);
    return 0;
}

int main(int argc, char** argv)
{
    int result = 0;
    int ret;
    GLogConfig stGLogConfig =
    {
        .FLAGS_logtostderr = 1,
        .FLAGS_colorlogtostderr = 1,
        .FLAGS_stderrthreshold = _GLOG_WARN,
        .FLAGS_minloglevel = _GLOG_INFO,
        .FLAGS_logbuflevel = -1,
        .FLAGS_logbufsecs = 0,
        .FLAGS_max_log_size = 1,
        .FLAGS_stop_logging_if_full_disk = 1,
    };
    strcpy(stGLogConfig.LogDir, "/tmp/log");
    strcpy(stGLogConfig.InfoLogFileNameBase, "LOG-");
    strcpy(stGLogConfig.LogFileNameExtension, "IPC-");
    log_init(argv[0], &stGLogConfig);

    alogd("demo_mjpeg_dual stream begin");
    DemoMjpegDualStreamContext *pContext = calloc(1, sizeof(DemoMjpegDualStreamContext));
    if(NULL == pContext)
    {
        aloge("fatal error! malloc fail");
    }
    gpDemoMjpegDualStreamContext = pContext;
    /* register process function for SIGINT, to exit program. */
    if (signal(SIGINT, handle_exit) == SIG_ERR)
    {
        aloge("can't catch SIGSEGV");
    }
    char *pConfigFilePath = NULL;
    /* parse command line param */
    if (parseCmdLine(pContext, argc, argv) != SUCCESS)
    {
        aloge("fatal error! parse cmd line fail");
        result = -1;
        goto err_out_0;
    }
    pConfigFilePath = pContext->stCmdLineParam.strConfigFilePath;
    /* parse config file */
    if (loadConfigPara(pContext, pConfigFilePath) != 0)
    {
        aloge("fatal error! no config file or parse conf file fail");
        result = -1;
        goto err_out_0;
    }

    ret = cdx_sem_init(&pContext->finish_sem, 0);
    if (ret != 0)
    {
        aloge("fatal error! sem init fail");
    }
    pContext->nStreamCount = 0;
    pContext->nSubStreamCount = 0;

    AWVideoInput_SetLogLevel(AWRT_LOG_LEVEL_WARN);
    AWVideoInput_Init();

    memset(&pContext->stMainChnConfig, 0, sizeof(VideoInputConfig));
    pContext->stMainChnConfig.channelId = pContext->stConfig.nVippId;
    pContext->stMainChnConfig.encodeType = RT_VENC_CODEC_JPEG;
    alogd("config mjpeg for video stream.");
    pContext->stMainChnConfig.jpg_mode = 1;
    pContext->stMainChnConfig.jpg_quality = 80;
    pContext->stMainChnConfig.bit_rate_range.bitRateMax = pContext->stConfig.nVideoBitrate*2;
    pContext->stMainChnConfig.bit_rate_range.bitRateMin = pContext->stConfig.nVideoBitrate/2;
    pContext->stMainChnConfig.bit_rate_range.nQualityTh = 80;
    pContext->stMainChnConfig.bit_rate_range.nMinQuality = 10;
    pContext->stMainChnConfig.bit_rate_range.nMaxQuality = 100;
    pContext->stMainChnConfig.width = pContext->stConfig.nVippCaptureWidth;
    pContext->stMainChnConfig.height = pContext->stConfig.nVippCaptureHeight;
    pContext->stMainChnConfig.dst_width = pContext->stConfig.nVideoWidth;
    pContext->stMainChnConfig.dst_height = pContext->stConfig.nVideoHeight;
    pContext->stMainChnConfig.fps = pContext->stConfig.nVippFrameRate;
    pContext->stMainChnConfig.dst_fps = pContext->stConfig.nVideoFrameRate;
    pContext->stMainChnConfig.bitrate = pContext->stConfig.nVideoBitrate;
    pContext->stMainChnConfig.gop = pContext->stConfig.nVideoFrameRate;
    pContext->stMainChnConfig.mRcMode = AW_CBR;
    pContext->stMainChnConfig.vbr_opt_enable = 1;
    pContext->stMainChnConfig.drop_frame_num = 0;
    pContext->stMainChnConfig.qp_range.nMinqp = 35;
    pContext->stMainChnConfig.qp_range.nMaxqp = 51;
    pContext->stMainChnConfig.qp_range.nMinPqp = 35;
    pContext->stMainChnConfig.qp_range.nMaxPqp = 51;
    pContext->stMainChnConfig.qp_range.nQpInit = 35;
    pContext->stMainChnConfig.output_mode = OUTPUT_MODE_STREAM;
    pContext->stMainChnConfig.enable_wdr = 0;
    pContext->stMainChnConfig.pixelformat = pContext->stConfig.ePixFormat;
    pContext->stMainChnConfig.outputformat = VENC_OUTPUT_SAME_AS_INPUT;
    pContext->stMainChnConfig.bonline_channel = 0;
    pContext->stMainChnConfig.share_buf_num = 2;
    pContext->stMainChnConfig.venc_video_signal.video_format = DEFAULT;
    pContext->stMainChnConfig.venc_video_signal.full_range_flag = 1;
    pContext->stMainChnConfig.venc_video_signal.src_colour_primaries = VENC_BT709;
    pContext->stMainChnConfig.venc_video_signal.dst_colour_primaries = VENC_BT709;
    pContext->stMainChnConfig.product_mode = PRODUCT_STATIC_IPC;
    pContext->stMainChnConfig.enable_sharp = 1;
    pContext->stMainChnConfig.vin_buf_num = pContext->stConfig.nVippBufNum;
    pContext->stMainChnConfig.breduce_refrecmem = 1;
    pContext->stMainChnConfig.enable_isp2ve_linkage = 1;
    pContext->stMainChnConfig.enable_ve2isp_linkage = 1; //only main channel need enable ve2isp
    ret = AWVideoInput_Configure(pContext->stMainChnConfig.channelId, &pContext->stMainChnConfig);
    if(ret != 0)
    {
        aloge("fatal error! AWChn[%d] config err, exit!", pContext->stMainChnConfig.channelId);
        goto err_out_1;
    }
    AWVideoInput_CallBack(pContext->stMainChnConfig.channelId, video_stream_cb, 1);
    if (pContext->stConfig.nSubVippId >= 0)
    {
        memset(&pContext->stSubChnConfig, 0, sizeof(VideoInputConfig));
        pContext->stSubChnConfig.channelId = pContext->stConfig.nSubVippId;
        pContext->stSubChnConfig.encodeType = pContext->stConfig.eSubVideoEncodeType;;
        pContext->stSubChnConfig.width = pContext->stConfig.nSubVippCaptureWidth;
        pContext->stSubChnConfig.height = pContext->stConfig.nSubVippCaptureHeight;
        pContext->stSubChnConfig.dst_width = pContext->stConfig.nSubVideoWidth;
        pContext->stSubChnConfig.dst_height = pContext->stConfig.nSubVideoHeight;
        pContext->stSubChnConfig.fps = pContext->stConfig.nSubVippFrameRate;
        pContext->stSubChnConfig.dst_fps = pContext->stConfig.nSubVideoFrameRate;
        pContext->stSubChnConfig.bitrate = pContext->stConfig.nSubVideoBitrate;
        pContext->stSubChnConfig.gop = pContext->stConfig.nSubVideoFrameRate;
        pContext->stSubChnConfig.mRcMode = pContext->stConfig.eSubVideoRcMode;
        pContext->stSubChnConfig.vbr_opt_enable = 1;
        if(pContext->stSubChnConfig.encodeType == RT_VENC_CODEC_H264)
        {
            pContext->stSubChnConfig.profile = VENC_H264ProfileMain;
            pContext->stSubChnConfig.level   = VENC_H264Level51;
        }
        else if(pContext->stSubChnConfig.encodeType == RT_VENC_CODEC_H265)
        {
            pContext->stSubChnConfig.profile = VENC_H265ProfileMain;
            pContext->stSubChnConfig.level   = VENC_H265LevelDefault;
        }
        else
        {
            aloge("fatal error! wrong sub encode type:%d", pContext->stSubChnConfig.encodeType);
        }
        pContext->stSubChnConfig.drop_frame_num = 0;
        pContext->stSubChnConfig.qp_range.nMinqp = 35;
        pContext->stSubChnConfig.qp_range.nMaxqp = 51;
        pContext->stSubChnConfig.qp_range.nMinPqp = 35;
        pContext->stSubChnConfig.qp_range.nMaxPqp = 51;
        pContext->stSubChnConfig.qp_range.nQpInit = 35;
        pContext->stSubChnConfig.output_mode = OUTPUT_MODE_STREAM;
        pContext->stSubChnConfig.enable_wdr = 0;
        pContext->stSubChnConfig.pixelformat = pContext->stConfig.eSubPixFormat;
        pContext->stSubChnConfig.outputformat = VENC_OUTPUT_SAME_AS_INPUT;
        pContext->stSubChnConfig.bonline_channel = 0;
        pContext->stSubChnConfig.share_buf_num = 2;
        pContext->stSubChnConfig.venc_video_signal.video_format = DEFAULT;
        pContext->stSubChnConfig.venc_video_signal.full_range_flag = 1;
        pContext->stSubChnConfig.venc_video_signal.src_colour_primaries = VENC_BT709;
        pContext->stSubChnConfig.venc_video_signal.dst_colour_primaries = VENC_BT709;
        pContext->stSubChnConfig.product_mode = pContext->stConfig.eSubVideoProductMode;
        pContext->stSubChnConfig.enable_sharp = 1;
        pContext->stSubChnConfig.vin_buf_num = pContext->stConfig.nSubVippBufNum;
        pContext->stSubChnConfig.breduce_refrecmem = 1;
        pContext->stSubChnConfig.enable_isp2ve_linkage = 1;
        pContext->stSubChnConfig.enable_ve2isp_linkage = 0;
        ret = AWVideoInput_Configure(pContext->stSubChnConfig.channelId, &pContext->stSubChnConfig);
        if(ret != 0)
        {
            aloge("fatal error! AWChn[%d] config err, exit!", pContext->stSubChnConfig.channelId);
            goto err_out_1;
        }
        AWVideoInput_CallBack(pContext->stSubChnConfig.channelId, video_substream_cb, 1);
    }
    
    ret = AWVideoInput_Start(pContext->stMainChnConfig.channelId, 1);
    if(ret != 0)
    {
        alogw("AWChn[%d] start fail[%d]", pContext->stMainChnConfig.channelId, ret);
        while (1)
        {
            if (AWVideoInput_Get_channel_state(pContext->stMainChnConfig.channelId) != VIDEO_INPUT_STATE_EXCUTING)
            {
                usleep(200*1000);
                alogw("AWChn[%d] wait start continue", pContext->stMainChnConfig.channelId);
                continue;
            }
            else
            {
                alogw("AWChn[%d] wait start success", pContext->stMainChnConfig.channelId);
                break;
            }
        }
    }
    if (pContext->stConfig.nSubVippId >= 0)
    {
        ret = AWVideoInput_Start(pContext->stSubChnConfig.channelId, 1);
        if(ret != 0)
        {
            alogw("AWChn[%d] start fail[%d]", pContext->stSubChnConfig.channelId, ret);
            while (1)
            {
                if (AWVideoInput_Get_channel_state(pContext->stSubChnConfig.channelId) != VIDEO_INPUT_STATE_EXCUTING)
                {
                    usleep(200*1000);
                    alogw("AWChn[%d] wait start continue", pContext->stSubChnConfig.channelId);
                    continue;
                }
                else
                {
                    alogw("AWChn[%d] wait start success", pContext->stSubChnConfig.channelId);
                    break;
                }
            }
        }
    }

    if (pContext->stConfig.nTestDuration > 0)
    {
        cdx_sem_down_timedwait(&pContext->finish_sem, pContext->stConfig.nTestDuration*1000);
    }
    else
    {
        cdx_sem_down(&pContext->finish_sem);
    }

    if (pContext->stConfig.nSubVippId >= 0)
    {
        AWVideoInput_Destroy(pContext->stSubChnConfig.channelId);
    }
    AWVideoInput_Destroy(pContext->stMainChnConfig.channelId);

    AWVideoInput_DeInit();

    cdx_sem_deinit(&pContext->finish_sem);
    if (pContext->pMainFile)
    {
        fclose(pContext->pMainFile);
        pContext->pMainFile = NULL;
    }
    if (pContext->pSubFile)
    {
        fclose(pContext->pSubFile);
        pContext->pSubFile = NULL;
    }
    if (pContext->pSubStreamBuf)
    {
        free(pContext->pSubStreamBuf);
        pContext->pSubStreamBuf = NULL;
    }
    free(pContext);
    alogd("demo_mjpeg_dual_stream finish!");
    log_quit();
    return 0;

err_out_1:
    AWVideoInput_DeInit();
    cdx_sem_deinit(&pContext->finish_sem);
err_out_0:
    free(pContext);
    alogd("demo_mjpeg_dual_stream error exit!");
    log_quit();
    return result;
}


