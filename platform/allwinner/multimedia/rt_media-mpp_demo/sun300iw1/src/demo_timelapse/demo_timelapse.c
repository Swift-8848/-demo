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
  演示rtmedia的timelapse功能。

```
make menuconfig
Allwinner-> rt_media demo selection -> demo_timelapse
```

*/
#define LOG_TAG "demo_timelapse"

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

#include <linux/videodev2.h>
#include <media/sunxi_camera_v2.h>

#include <plat_log.h>
#include <aenc_sw_lib.h>
#include <mm_comm_venc.h>
#include <media_common_vcodec.h>
#include <mpi_sys.h>
#include <mpi_mux.h>
#include <confparser.h>

#include <aw_util.h>

#include "demo_timelapse.h"
#include "demo_timelapse_config.h"

DemoTimelapseContext *gpDemoTimelapseContext = NULL;

static void handle_exit(int signo)
{
    alogd("user want to exit!");
    if(NULL != gpDemoTimelapseContext)
    {
        cdx_sem_up(&gpDemoTimelapseContext->finish_sem);
    }
}

static ERRORTYPE MPPCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event, void *pEventData)
{
    DemoTimelapseContext *pCtx = (DemoTimelapseContext*)cookie;
    ERRORTYPE ret;
    if(MOD_ID_AI == pChn->mModId)
    {
        switch(event)
        {
            case MPP_EVENT_CAPTURE_AUDIO_DATA:
            {
                AISendDataInfo * pUserData = (AISendDataInfo *)pEventData;
                break;
            }
            default:
            {
                aloge("fatal error! unknown event[0x%x] from channel[0x%x][0x%x][0x%x]!", event, pChn->mModId, pChn->mDevId, pChn->mChnId);
                break;
            }
        }
    }
    else if(MOD_ID_AENC == pChn->mModId)
    {
        alogw("aencChn[%d] not support notify recorder by AEnc with event(%d)", pChn->mChnId, event);
    }
    else if(MOD_ID_MUX == pChn->mModId)
    {
        switch(event)
        {
            case MPP_EVENT_RECORD_DONE:
            {
                int nChnId = *(int*)pEventData;
                if (pCtx->nMuxChn != nChnId)
                {
                    aloge("fatal error! muxChn not match[%d!=%d]!", pCtx->nMuxChn, nChnId);
                }
                alogd("muxChn[%d] record file done.", pCtx->nMuxChn);
                break;
            }
            case MPP_EVENT_NEED_NEXT_FD:
            {
                int nChnId = *(int*)pEventData;
                if (pCtx->nMuxChn != nChnId)
                {
                    aloge("fatal error! muxChn not match[%d!=%d]!", pCtx->nMuxChn, nChnId);
                }
                alogd("muxChn[%d] need next fd.", pCtx->nMuxChn);
                break;
            }
            case MPP_EVENT_BSFRAME_AVAILABLE:
            {
                alogd("mux bs frame available");
                break;
            }
            case MPP_EVENT_WRITE_DISK_ERROR:
            {
                int nChnId = *(int*)pEventData;
                if (pCtx->nMuxChn != nChnId)
                {
                    aloge("fatal error! muxChn not match[%d!=%d]!", pCtx->nMuxChn, nChnId);
                }
                alogd("muxChn[%d] write disk error!", nChnId);
                break;
            }
            default:
            {
                aloge("fatal error! unknown event[0x%x]", event);
                break;
            }
        }
    }
    else
    {
        aloge("fatal error! unknown mpp module:0x%x", pChn->mModId);
    }
    
    return SUCCESS;
}

static MEDIA_FILE_FORMAT_E checkFileFormat(const char *pFilePath)
{
    MEDIA_FILE_FORMAT_E eFileFormat = MEDIA_FILE_FORMAT_MP4;
    char *ptr = strrchr(pFilePath, '.');
    if(NULL == ptr)
    {
        alogw("Be careful! not find file suffix, so use mp4 as default");
        return eFileFormat;
    }
    ptr += 1;
    if (!strcmp(ptr, "mp4"))
    {
        eFileFormat = MEDIA_FILE_FORMAT_MP4;
    }
    else if (!strcmp(ptr, "ts"))
    {
        eFileFormat = MEDIA_FILE_FORMAT_TS;
    }
    else
    {
        alogw("Unknown file format[%s]! use mp4 as default", ptr);
        eFileFormat = MEDIA_FILE_FORMAT_MP4;
    }
    return eFileFormat;
}

static PAYLOAD_TYPE_E map_RT_VENC_CODEC_TYPE_to_PAYLOAD_TYPE_E(RT_VENC_CODEC_TYPE eRtVencType)
{
    PAYLOAD_TYPE_E ePayloadType;
    switch(eRtVencType)
    {
    case RT_VENC_CODEC_H264:
    {
        ePayloadType = PT_H264;
        break;
    }
    case RT_VENC_CODEC_H265:
    {
        ePayloadType = PT_H265;
        break;
    }
    case RT_VENC_CODEC_JPEG:
    {
        ePayloadType = PT_MJPEG;
        break;
    }
    default:
    {
        aloge("fatal error! unknown RT venc type:%d", eRtVencType);
        ePayloadType = PT_H264;
        break;
    }
    }
    return ePayloadType;
}

static int CreateMuxChn(DemoTimelapseContext *pCtx)
{
    ERRORTYPE ret;
    const char *pFilePath = pCtx->stConfig.strVideoFile;
    int nMediaFd = open(pFilePath, O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (nMediaFd < 0)
    {
        aloge("fatal error! failed to open %s", pFilePath);
    }
    pCtx->nMuxChn = 0;
    memset(&pCtx->stMuxChnAttr, 0, sizeof(MUX_CHN_ATTR_S));
    pCtx->stMuxChnAttr.mVideoAttrValidNum = 1;
    pCtx->stMuxChnAttr.mVideoAttr[0].mWidth = pCtx->stAWChnConfig.dst_width;
    pCtx->stMuxChnAttr.mVideoAttr[0].mHeight = pCtx->stAWChnConfig.dst_height;
    pCtx->stMuxChnAttr.mVideoAttr[0].mVideoFrmRate = pCtx->stAWChnConfig.dst_fps*1000;
    pCtx->stMuxChnAttr.mVideoAttr[0].mMaxKeyInterval = pCtx->stAWChnConfig.gop;
    switch(pCtx->stAWChnConfig.encodeType)
    {
    case RT_VENC_CODEC_H264:
        pCtx->stMuxChnAttr.mVideoAttr[0].mVideoEncodeType = PT_H264;
        break;
    case RT_VENC_CODEC_H265:
        pCtx->stMuxChnAttr.mVideoAttr[0].mVideoEncodeType = PT_H265;
        break;
    case RT_VENC_CODEC_JPEG:
        pCtx->stMuxChnAttr.mVideoAttr[0].mVideoEncodeType = PT_MJPEG;
        break;
    default:
        aloge("fatal error! use h264");
        pCtx->stMuxChnAttr.mVideoAttr[0].mVideoEncodeType = PT_H264;
        break;
    }
    pCtx->stMuxChnAttr.mVideoAttr[0].mRotateDegree = 0;
    //we can do this, muxer use veChn to link spspps and streamId, muxer don't need to operate veChn.
    //so we can use any number as veChn.
    pCtx->stMuxChnAttr.mVideoAttr[0].mVeChn = pCtx->stAWChnConfig.channelId;
    pCtx->stMuxChnAttr.mAudioEncodeType = PT_MAX;
    pCtx->stMuxChnAttr.mTextEncodeType = PT_MAX;

    //pCtx->mMuxChnAttr.mMuxerId = 0;
    pCtx->stMuxChnAttr.mMediaFileFormat = checkFileFormat(pFilePath);
    pCtx->stMuxChnAttr.mMaxFileDuration = 0;
    pCtx->stMuxChnAttr.mCallbackOutFlag = FALSE;
    pCtx->stMuxChnAttr.mFsWriteMode = FSWRITEMODE_SIMPLECACHE;
    pCtx->stMuxChnAttr.mSimpleCacheSize = 64*1024;
    pCtx->stMuxChnAttr.mAddRepairInfo = 0;
    pCtx->stMuxChnAttr.mMaxFrmsTagInterval = 0;
    ret = AW_MPI_MUX_CreateChn(pCtx->nMuxChn, &pCtx->stMuxChnAttr, nMediaFd, 0);
    if(ret != SUCCESS)
    {
        aloge("fatal error! create muxChn[%d] fail ret[0x%x]!", pCtx->nMuxChn, ret);
    }
    close(nMediaFd);
    nMediaFd = -1;
    pCtx->ePolicy = RecordFileDurationPolicy_MinDuration;
    ret = AW_MPI_MUX_SetSwitchFileDurationPolicy(pCtx->nMuxChn, pCtx->ePolicy);
    if(ret != SUCCESS)
    {
        aloge("fatal error! set file duration policy[%d] to mux[%d] fail!", pCtx->ePolicy, pCtx->nMuxChn);
    }
    ret = AW_MPI_MUX_SetVeChnBindStreamId(pCtx->nMuxChn, pCtx->stAWChnConfig.channelId, pCtx->nMuxVideoStreamId);
    if(ret != SUCCESS)
    {
        aloge("fatal error! set VeChnBindStreamId to muxChn[%d] fail!", pCtx->nMuxChn);
    }
    MPPCallbackInfo cbInfo;
    cbInfo.cookie = (void*)pCtx;
    cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
    AW_MPI_MUX_RegisterCallback(pCtx->nMuxChn, &cbInfo);
    return 0;
}

static int SetSpsppsToMuxer(DemoTimelapseContext *pContext)
{
    alogd("try to get spspps from rtmedia and set to muxChn");
    if(RT_VENC_CODEC_H264 == pContext->stAWChnConfig.encodeType)
    {
        sps_pps_data_info stSpsPpsInfo;
        int result = AWVideoInput_GetSpsPpsInfo(pContext->stAWChnConfig.channelId, &stSpsPpsInfo);
        if(0 == result)
        {
            VencHeaderData stH264SpsPpsInfo;
            memset(&stH264SpsPpsInfo,0,sizeof(stH264SpsPpsInfo));
            stH264SpsPpsInfo.pBuffer = stSpsPpsInfo.buf;
            stH264SpsPpsInfo.nLength = stSpsPpsInfo.size;
            alogd("AWChn[%d]: H264SpsPpsInfo.nLength: %d", pContext->stAWChnConfig.channelId, stH264SpsPpsInfo.nLength);
            AW_MPI_MUX_SetH264SpsPpsInfo(pContext->nMuxChn, pContext->stAWChnConfig.channelId, &stH264SpsPpsInfo);
        }
        else
        {
            aloge("fatal error! get spspps from rtmedia channel[%d] fail", pContext->stAWChnConfig.channelId);
        }
    }
    else if(RT_VENC_CODEC_H265 == pContext->stAWChnConfig.encodeType)
    {
        sps_pps_data_info stSpsPpsInfo;
        int result = AWVideoInput_GetSpsPpsInfo(pContext->stAWChnConfig.channelId, &stSpsPpsInfo);
        if(0 == result)
        {
            VencHeaderData stH265SpsPpsInfo;
            memset(&stH265SpsPpsInfo,0,sizeof(stH265SpsPpsInfo));
            stH265SpsPpsInfo.pBuffer = stSpsPpsInfo.buf;
            stH265SpsPpsInfo.nLength = stSpsPpsInfo.size;
            alogd("AWChn[%d]: H265SpsPpsInfo.nLength: %d", pContext->stAWChnConfig.channelId, stH265SpsPpsInfo.nLength);
            AW_MPI_MUX_SetH265SpsPpsInfo(pContext->nMuxChn, pContext->stAWChnConfig.channelId, &stH265SpsPpsInfo);
        }
        else
        {
            aloge("fatal error! get spspps from rtmedia channel[%d] fail", pContext->stAWChnConfig.channelId);
        }
    }
    return 0;
}

//static VENC_DATA_TYPE_U map_RT_VENC_DATA_TYPE_U_to_VENC_DATA_TYPE_U(RT_VENC_DATA_TYPE_U URTPackType)
//{
//    VENC_DATA_TYPE_U UVencPackType;
//    UVencPackType.enH264EType = (H264E_NALU_TYPE_E)URTPackType.enH264EType;
//    return UVencPackType;
//}

void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
    ERRORTYPE ret;
    DemoTimelapseContext *pContext = gpDemoTimelapseContext;
    pthread_mutex_lock(&pContext->MuxChnLock);
    if(0 == pContext->bMuxChnSetSpsppsFlag)
    {
        SetSpsppsToMuxer(pContext);
        pContext->bMuxChnSetSpsppsFlag = 1;
        AW_MPI_MUX_StartChn(pContext->nMuxChn);
    }
    pthread_mutex_unlock(&pContext->MuxChnLock);

    if(stream_info->data0 != NULL && stream_info->size0 > 0
        && ((pContext->nStreamCount < pContext->stConfig.nVideoMaxFrameNum) || (0 == pContext->stConfig.nVideoMaxFrameNum)))
    {
        uint64_t cur_time = get_cur_time_us();

        uint64_t pts = stream_info->pts; //unit:us
        uint64_t pts_in_seconds = pts/1000/1000;

        if(pContext->nStreamCount%15 == 0)
        {
            alogd("*data-len:%p-%d,%p-%d,%p-%d, cnt = %d, kf = %d, exp_time=%dus, pts = %llu us(%llu s), diff = %llu ms,  cur_time = %llu us, time-pts-diff = %llu ms",
                stream_info->data0, stream_info->size0, stream_info->data1, stream_info->size1, stream_info->data2, stream_info->size2,
                pContext->nStreamCount, stream_info->keyframe_flag, stream_info->exposureTime,
                pts, pts/1000000, (pts - pContext->pre_pts)/1000, cur_time, (cur_time - pts)/1000);
        }

        if(pts_in_seconds != pContext->pre_pts_in_seconds)
        {
            alogd("get video stream, fps = %d", pContext->cb_stream_cnt_in_seconds);
            pContext->pre_pts_in_seconds = pts_in_seconds;
            pContext->cb_stream_cnt_in_seconds = 0;
        }
        pContext->cb_stream_cnt_in_seconds++;

        pContext->pre_pts = pts;

        VENC_STREAM_S stVencStream;
        VENC_PACK_S stVencPack;
        memset(&stVencStream, 0, sizeof(stVencStream));
        memset(&stVencPack, 0, sizeof(stVencPack));
        stVencStream.mPackCount = 1;
        stVencStream.mpPack = &stVencPack;

        stVencStream.mpPack[0].mpAddr0 = stream_info->data0;
        stVencStream.mpPack[0].mLen0 = stream_info->size0;
        if(stream_info->size1 > 0)
        {
            stVencStream.mpPack[0].mpAddr1 = stream_info->data1;
            stVencStream.mpPack[0].mLen1 = stream_info->size1;
        }
        if(stream_info->size2 > 0)
        {
            stVencStream.mpPack[0].mpAddr2 = stream_info->data2;
            stVencStream.mpPack[0].mLen2 = stream_info->size2;
        }
        if (pContext->stConfig.nTimelapse > 0)
        {
            stVencStream.mpPack[0].mPTS = pContext->ptsForTimeLapse;
            pContext->ptsForTimeLapse += 1000*1000/pContext->stConfig.nVideoFrameRate;
        }
        else
        {
            stVencStream.mpPack[0].mPTS = pts;
        }
        
        stVencStream.mpPack[0].mbFrameEnd = TRUE;
        if(RT_VENC_CODEC_H264 == pContext->stAWChnConfig.encodeType)
        {
            stVencStream.mpPack[0].mDataType.enH264EType = (stream_info->keyframe_flag) ? H264E_NALU_ISLICE : H264E_NALU_PSLICE;
        }
        else if(RT_VENC_CODEC_JPEG == pContext->stAWChnConfig.encodeType)
        {
            stVencStream.mpPack[0].mDataType.enH265EType = (stream_info->keyframe_flag) ? H265E_NALU_ISLICE : H265E_NALU_PSLICE;
        }
        else if (RT_VENC_CODEC_H265 == pContext->stAWChnConfig.encodeType)
        {
            stVencStream.mpPack[0].mDataType.enJPEGEType = JPEGE_PACK_PIC;
        }
        else
        {
            alogw("fatal error! unsupported encodeType:%d", pContext->stAWChnConfig.encodeType);
        }
        PAYLOAD_TYPE_E ePayloadType = map_RT_VENC_CODEC_TYPE_to_PAYLOAD_TYPE_E(pContext->stAWChnConfig.encodeType);
        stVencStream.mpPack[0].mDataNum = stream_info->nDataNum;
        for(int i=0; i<stream_info->nDataNum; i++)
        {
            stVencStream.mpPack[0].mPackInfo[i].mPackType = map_VENC_OUTPUT_PACK_TYPE_to_VENC_DATA_TYPE_U(
                stream_info->stPackInfo[i].uType, ePayloadType);
            stVencStream.mpPack[0].mPackInfo[i].mPackOffset = stream_info->stPackInfo[i].nOffset;
            stVencStream.mpPack[0].mPackInfo[i].mPackLength = stream_info->stPackInfo[i].nLength;
            //alogd("frmcnt[%d]:%d/%d:%d-%d-%d", pContext->stream_count_0, i, stream_info->nDataNum,
            //    stVencStream.mpPack[0].mPackInfo[i].mPackType, stVencStream.mpPack[0].mPackInfo[i].mPackOffset,
            //    stVencStream.mpPack[0].mPackInfo[i].mPackLength);
        }
        stVencStream.mSeq = pContext->nStreamCount;
        ret = AW_MPI_MUX_SendVideoStreamSync(pContext->nMuxChn, &stVencStream, pContext->nMuxVideoStreamId);
        if(ret != SUCCESS)
        {
            aloge("fatal error! send video stream to mux fail[0x%x]", ret);
        }
    }
    else
    {
        alogd("stream data error: data = %p, len = %d, streamCount:%d >= %d", stream_info->data0, stream_info->size0,
            pContext->nStreamCount, pContext->stConfig.nVideoMaxFrameNum);
        return;
    }
    pContext->nStreamCount++;
    if(((pContext->nStreamCount >= pContext->stConfig.nVideoMaxFrameNum) && (pContext->stConfig.nVideoMaxFrameNum!=0))
        && !pContext->video_finish_flag)
    {
        pContext->video_finish_flag = 1;
        cdx_sem_up(&pContext->finish_sem);
    }
}

static int parseCmdLine(DemoTimelapseContext *pContext, int argc, char** argv)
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
                "\t-path /mnt/extsd/demo_timelapse.conf\n");
            break;
       }
       else if (*argv)
       {
          argv++;
       }
    }

    return ret;
}

static int loadConfigPara(DemoTimelapseContext *pContext, const char *pConfPath)
{
	char *ptr = NULL;
    pContext->stConfig.nVippId = 0;
    pContext->stConfig.nVippBufNum = 3;
    pContext->stConfig.ePixFormat = RT_PIXEL_LBC_25X;
    pContext->stConfig.nVippCaptureWidth = 2560;
    pContext->stConfig.nVippCaptureHeight = 1440;
    pContext->stConfig.nVippFrameRate = 15;
    pContext->stConfig.nTimelapse = 1000000;
    pContext->stConfig.nVideoFrameRate = 15;
    pContext->stConfig.nVideoBitrate = 4000000;
    pContext->stConfig.nVideoWidth = 2560;
    pContext->stConfig.nVideoHeight = 1440;
    pContext->stConfig.eVideoEncoderType = RT_VENC_CODEC_H264;
    pContext->stConfig.eVideoRcMode = AW_VBR;
    strcpy(pContext->stConfig.strVideoFile, "/mnt/extsd/timelapse.mp4");
    pContext->stConfig.nVideoMaxFrameNum = 0;

    if (pConfPath != NULL)
    {
        CONFPARSER_S stConfParser;
        if (createConfParser(pConfPath, &stConfParser) != 0)
        {
            aloge("load conf fail!");
            return -1;
        }
        pContext->stConfig.nVippId = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIPP_ID, 0);
        pContext->stConfig.nVippBufNum = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIPP_BUF_NUM, 0);
        ptr = (char*)GetConfParaString(&stConfParser, DEMO_TIMELAPSE_VIPP_PIXFORMAT, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "nv12"))
            {
                pContext->stConfig.ePixFormat = RT_PIXEL_YUV420SP;
            }
            else if (!strcmp(ptr, "nv21"))
            {
                pContext->stConfig.ePixFormat = RT_PIXEL_YVU420SP;
            }
            else if (!strcmp(ptr, "yu12"))
            {
                pContext->stConfig.ePixFormat = RT_PIXEL_YUV420P;
            }
            else if (!strcmp(ptr, "yv12"))
            {
                pContext->stConfig.ePixFormat = RT_PIXEL_YVU420P;
            }
            else if (!strcmp(ptr, "aw_lbc_2_5x"))
            {
                pContext->stConfig.ePixFormat = RT_PIXEL_LBC_25X;
            }
            else if (!strcmp(ptr, "aw_lbc_2_0x"))
            {
                pContext->stConfig.ePixFormat = RT_PIXEL_LBC_2X;
            }
            else
            {
                aloge("fatal error! wrong src pixfmt:%s", ptr);
            }
        }
        pContext->stConfig.nVippCaptureWidth = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIPP_CAPTURE_WIDTH, 0);
        pContext->stConfig.nVippCaptureHeight = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIPP_CAPTURE_HEIGHT, 0);
        pContext->stConfig.nVippFrameRate = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIPP_FRAME_RATE, 0);
        pContext->stConfig.nTimelapse = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_TIMELAPSE, 0);
        pContext->stConfig.nVideoFrameRate = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIDEO_FRAME_RATE, 0);
        pContext->stConfig.nVideoBitrate = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIDEO_BITRATE, 0);
        pContext->stConfig.nVideoWidth = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIDEO_WIDTH, 0);
        pContext->stConfig.nVideoHeight = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIDEO_HEIGHT, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_TIMELAPSE_VIDEO_ENCODER_TYPE, NULL);
        if(!strcmp(ptr, "H.264"))
        {
            pContext->stConfig.eVideoEncoderType = RT_VENC_CODEC_H264;
        }
        else if(!strcmp(ptr, "MJPEG"))
        {
            pContext->stConfig.eVideoEncoderType = RT_VENC_CODEC_JPEG;
        }
        else if(!strcmp(ptr, "H.265"))
        {
            pContext->stConfig.eVideoEncoderType = RT_VENC_CODEC_H265;
        }
        else
        {
            aloge("fatal error! conf video encoder type[%s] is unsupported", ptr);
        }
        pContext->stConfig.eVideoRcMode = (VENC_RC_MODE)GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIDEO_RC_MODE, 0);
        ptr = (char *)GetConfParaString(&stConfParser, DEMO_TIMELAPSE_VIDEO_FILE, NULL);
        strcpy(pContext->stConfig.strVideoFile, ptr);
        pContext->stConfig.nVideoMaxFrameNum = GetConfParaInt(&stConfParser, DEMO_TIMELAPSE_VIDEO_MAX_FRAME_NUM, 0);

        destroyConfParser(&stConfParser);
    }
    pContext->eFileFormat = checkFileFormat(pContext->stConfig.strVideoFile);

    alogd("config params: vipp[%d],bufNum[%d],pixfmt[%d],srcCap[%d-%dx%d],timelapse[%d]us,dstEnc[%d-%dx%d],bitrate[%d]"
        "encType[%d],rcMode[%d],videoFile[%s],maxFrameNum[%d]", pContext->stConfig.nVippId, pContext->stConfig.nVippBufNum,
        pContext->stConfig.ePixFormat, pContext->stConfig.nVideoBitrate, pContext->stConfig.nVippCaptureWidth,
        pContext->stConfig.nVippCaptureHeight, pContext->stConfig.nTimelapse, pContext->stConfig.nVideoFrameRate,
        pContext->stConfig.nVideoWidth, pContext->stConfig.nVideoHeight, pContext->stConfig.nVideoBitrate,
        pContext->stConfig.eVideoEncoderType, pContext->stConfig.eVideoRcMode, pContext->stConfig.strVideoFile,
        pContext->stConfig.nVideoMaxFrameNum);
    return 0;
}

int main(int argc, char** argv)
{
    int result = 0;
    ERRORTYPE ret;
    int rc;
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

    alogd("demo_timelapse begin");
    DemoTimelapseContext *pContext = calloc(1, sizeof(DemoTimelapseContext));
    if(NULL == pContext)
    {
        aloge("fatal error! malloc fail");
    }
    gpDemoTimelapseContext = pContext;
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

    rc = pthread_mutex_init(&pContext->MuxChnLock, NULL);
    if (rc != 0)
    {
        aloge("fatal error! mutex init fail");
    }
    rc = cdx_sem_init(&pContext->finish_sem, 0);
    if (rc != 0)
    {
        aloge("fatal error! sem init fail");
    }
    pContext->nMuxVideoStreamId = 0;
    pContext->nStreamCount = 0;
    pContext->video_finish_flag = 0;

    AWVideoInput_SetLogLevel(AWRT_LOG_LEVEL_WARN);
    AWVideoInput_Init();

    pContext->SysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->SysConf);
    AW_MPI_SYS_Init();
    
    memset(&pContext->stAWChnConfig, 0, sizeof(VideoInputConfig));
    pContext->stAWChnConfig.channelId = pContext->stConfig.nVippId;
    pContext->stAWChnConfig.fps = pContext->stConfig.nVippFrameRate;
    pContext->stAWChnConfig.dst_fps = pContext->stConfig.nVideoFrameRate;
    pContext->stAWChnConfig.gop = pContext->stConfig.nVideoFrameRate;
    pContext->stAWChnConfig.mRcMode = pContext->stConfig.eVideoRcMode;
    pContext->stAWChnConfig.vbr_opt_enable = 1;
    pContext->stAWChnConfig.qp_range.nMinqp = 35;
    pContext->stAWChnConfig.qp_range.nMaxqp = 51;
    pContext->stAWChnConfig.qp_range.nMinPqp = 35;
    pContext->stAWChnConfig.qp_range.nMaxPqp = 51;
    pContext->stAWChnConfig.qp_range.nQpInit = 35;
    pContext->stAWChnConfig.pixelformat = pContext->stConfig.ePixFormat;
    pContext->stAWChnConfig.enable_sharp = 1;
    pContext->stAWChnConfig.bonline_channel = 0;
    pContext->stAWChnConfig.share_buf_num = 2;
    pContext->stAWChnConfig.vin_buf_num = pContext->stConfig.nVippBufNum;
    pContext->stAWChnConfig.breduce_refrecmem = 1;
    pContext->stAWChnConfig.venc_video_signal.video_format = DEFAULT;
    pContext->stAWChnConfig.venc_video_signal.full_range_flag = 1;
    pContext->stAWChnConfig.venc_video_signal.src_colour_primaries = VENC_BT709;
    pContext->stAWChnConfig.venc_video_signal.dst_colour_primaries = VENC_BT709;
    pContext->stAWChnConfig.output_mode = OUTPUT_MODE_STREAM;
    pContext->stAWChnConfig.width = pContext->stConfig.nVippCaptureWidth;
    pContext->stAWChnConfig.height = pContext->stConfig.nVippCaptureHeight;
    pContext->stAWChnConfig.dst_width = pContext->stConfig.nVideoWidth;
    pContext->stAWChnConfig.dst_height = pContext->stConfig.nVideoHeight;
    pContext->stAWChnConfig.bitrate    = pContext->stConfig.nVideoBitrate;
    pContext->stAWChnConfig.encodeType = pContext->stConfig.eVideoEncoderType;
    pContext->stAWChnConfig.drop_frame_num = 0;
    pContext->stAWChnConfig.enable_wdr = 0;
    if (pContext->stAWChnConfig.encodeType == RT_VENC_CODEC_JPEG)
    {//jpg encode
        alogd("config mjpeg for video stream.");
        pContext->stAWChnConfig.jpg_mode = 1;
        pContext->stAWChnConfig.jpg_quality = 80;
        pContext->stAWChnConfig.bit_rate_range.bitRateMax = pContext->stAWChnConfig.bitrate*2;
        pContext->stAWChnConfig.bit_rate_range.bitRateMin = pContext->stAWChnConfig.bitrate/2;
        pContext->stAWChnConfig.bit_rate_range.nQualityTh = 80;
        pContext->stAWChnConfig.bit_rate_range.nMinQuality = 10;
        pContext->stAWChnConfig.bit_rate_range.nMaxQuality = 100;
    }
    else if(pContext->stAWChnConfig.encodeType == RT_VENC_CODEC_H264)
    {
        pContext->stAWChnConfig.profile = VENC_H264ProfileMain;
        pContext->stAWChnConfig.level   = VENC_H264Level51;
    }
    else if(pContext->stAWChnConfig.encodeType == RT_VENC_CODEC_H265)
    {
        pContext->stAWChnConfig.profile = VENC_H265ProfileMain;
        pContext->stAWChnConfig.level   = VENC_H265LevelDefault;
    }
    pContext->stAWChnConfig.enable_isp2ve_linkage = 1;
    pContext->stAWChnConfig.enable_ve2isp_linkage = 1; //only main channel need enable ve2isp
    if (pContext->stConfig.nTimelapse > 0)
    {
        pContext->stAWChnConfig.limit_venc_recv_frame = true;
    }
    else
    {
        pContext->stAWChnConfig.limit_venc_recv_frame = false;
    }
    rc = AWVideoInput_Configure(pContext->stAWChnConfig.channelId, &pContext->stAWChnConfig);
    if(rc != 0)
    {
        aloge("fatal error! AWChn[%d] config err, exit!", pContext->stAWChnConfig.channelId);
        goto err_out_1;
    }
    CreateMuxChn(pContext);
    AWVideoInput_CallBack(pContext->stAWChnConfig.channelId, video_stream_cb, 0);

    rc = AWVideoInput_Start(pContext->stAWChnConfig.channelId, 1);
    if(rc != 0)
    {
        alogw("AWChn[%d] start fail[%d]", pContext->stAWChnConfig.channelId, rc);
        while (1)
        {
            if (AWVideoInput_Get_channel_state(pContext->stAWChnConfig.channelId) != VIDEO_INPUT_STATE_EXCUTING)
            {
                usleep(200*1000);
                alogw("AWChn[%d] wait start continue", pContext->stAWChnConfig.channelId);
                continue;
            }
            else
            {
                alogw("AWChn[%d] wait start success", pContext->stAWChnConfig.channelId);
                break;
            }
        }
    }

    pthread_mutex_lock(&pContext->MuxChnLock);
    if(0 == pContext->bMuxChnSetSpsppsFlag)
    {
        SetSpsppsToMuxer(pContext);
        pContext->bMuxChnSetSpsppsFlag = 1;
        AW_MPI_MUX_StartChn(pContext->nMuxChn);
    }
    pthread_mutex_unlock(&pContext->MuxChnLock);

    if (pContext->stConfig.nTimelapse > 0)
    {
        while (1)
        {
            rc = AWVideoInput_IncreaseEncodingFrames(pContext->stAWChnConfig.channelId, 1);
            if (rc != 0)
            {
                aloge("fatal error! AWChn[%d] incrase encoding frame fail:%d", pContext->stAWChnConfig.channelId, rc);
            }
            rc = cdx_sem_down_timedwait(&pContext->finish_sem, pContext->stConfig.nTimelapse/1000);
            if (0 == rc)
            {
                break;
            }
            else if (ETIMEDOUT == rc)
            {
                continue;
            }
            else
            {
                aloge("fatal error! cdx sem down timedwait fail:%d", rc);
                break;
            }
        }
    }
    else
    {
        //* wait for finish
        cdx_sem_down(&pContext->finish_sem);
    }

    //AWVideoInput_Start(pContext->stAWChnConfig.channelId, 0);
    AWVideoInput_Destroy(pContext->stAWChnConfig.channelId);

    pthread_mutex_lock(&pContext->MuxChnLock);
    alogd("destroy mux chn in main()");
    ret = AW_MPI_MUX_StopChn(pContext->nMuxChn, FALSE);
    if (ret != SUCCESS) 
    {
        alogd("fatal error! stop muxChn[%d] fail!", pContext->nMuxChn);
    }
    ret = AW_MPI_MUX_DestroyChn(pContext->nMuxChn);
    if(ret != SUCCESS)
    {
        aloge("fatal error! check code.");
    }
    pthread_mutex_unlock(&pContext->MuxChnLock);

    AWVideoInput_DeInit();
    AW_MPI_SYS_Exit();
    cdx_sem_deinit(&pContext->finish_sem);
    rc = pthread_mutex_destroy(&pContext->MuxChnLock);
    if (rc != 0)
    {
        aloge("fatal error! mutex destroy fail");
    }
    free(pContext);
    alogd("demo_timelapse finish!");
    log_quit();
    return 0;

err_out_1:
    AWVideoInput_DeInit();
    AW_MPI_SYS_Exit();
    cdx_sem_deinit(&pContext->finish_sem);
    rc = pthread_mutex_destroy(&pContext->MuxChnLock);
    if (rc != 0)
    {
        aloge("fatal error! mutex destroy fail");
    }
err_out_0:
    free(pContext);
    alogd("demo_timelapse error exit!");
    log_quit();
    return result;
}


