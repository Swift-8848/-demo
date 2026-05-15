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
  rtmedia在kernel启动时会自启动，本demo演示在这种情况下进行AI眼镜的录制模式和拍照模式。
  录制模式：从rtmedia获取视频编码流，从MPP获取音频编码流，使用mpi_muxer组件封装为mp4文件。
  拍照模式：从rtmedia获取大图，保存到指定目录。

配置：勾选对应配置后，编译时会将其拷贝到/bin目录下。

```
make menuconfig
Allwinner-> rt_media demo selection -> demo_av_aiglass
```

测试命令示例：

```
/mnt/extsd/demo_av_aiglass -path /mnt/extsd/demo_av_aiglass.conf

```
*/
#define LOG_TAG "demo_avmuxer_photo"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/prctl.h>
#include <sys/time.h>

#include <linux/videodev2.h>
#include <media/sunxi_camera_v2.h>

#include <plat_log.h>
#include <confparser.h>
#include <aenc_sw_lib.h>
#include <mm_comm_venc.h>
#include <media_common_aio.h>
#include <media_common_vcodec.h>
#include <mpi_sys.h>
#include <mpi_mux.h>
#include <mpi_ai.h>
#include <mpi_aenc.h>

#include <AW_VideoInput_API.h>
#include <aw_util.h>

#include "demo_avmuxer_photo_config.h"
#include "demo_avmuxer_photo.h"

typedef enum
{
    DemoAvAIGlass_Stop = 0,
}DemoAvAIGlassMsgType;

DemoAvAIGlassContext *gpDemoAvAIGlassContext = NULL;

static void handle_exit(int signo)
{
    alogd("user want to exit!");
    if(gpDemoAvAIGlassContext != NULL)
    {
        cdx_sem_up(&gpDemoAvAIGlassContext->finish_sem);
    }
}

/**
  create directory. if directory is exist, return success.

  @return
    0: success
    -1: fail
*/
static int CreateFolder(const char* pStrFolderPath)
{
    if(NULL == pStrFolderPath || 0 == strlen(pStrFolderPath))
    {
        aloge("folder path is wrong!");
        return FAILURE;
    }
    //check folder existence
    struct stat sb;
    if (stat(pStrFolderPath, &sb) == 0)
    {
        if(S_ISDIR(sb.st_mode))
        {
            return SUCCESS;
        }
        else
        {
            aloge("fatal error! [%s] is exist, but mode[0x%x] is not directory!", pStrFolderPath, (int)sb.st_mode);
            return FAILURE;
        }
    }
    //create folder if necessary
    int ret = mkdir(pStrFolderPath, S_IRWXU | S_IRWXG | S_IRWXO);
    if(!ret)
    {
        alogd("create folder[%s] success", pStrFolderPath);
        return SUCCESS;
    }
    else
    {
        aloge("fatal error! create folder[%s] failed!", pStrFolderPath);
        return FAILURE;
    }
}

static ERRORTYPE MPPCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event, void *pEventData)
{
    DemoAvAIGlassContext *pCtx = (DemoAvAIGlassContext*)cookie;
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
                int nMuxChn = *(int*)pEventData;
                alogd("muxChn[%d-%d] record file done.", pCtx->nMuxChn, nMuxChn);
                break;
            }
            case MPP_EVENT_NEED_NEXT_FD:
            {
                int nMuxChn = *(int*)pEventData;
                alogd("muxChn[%d-%d] need next fd.", pCtx->nMuxChn, nMuxChn);
                break;
            }
            case MPP_EVENT_BSFRAME_AVAILABLE:
            {
                alogd("mux bs frame available");
                break;
            }
            case MPP_EVENT_WRITE_DISK_ERROR:
            {
                int nMuxChn = *(int*)pEventData;
                alogd("muxChn[%d] write disk error!", nMuxChn);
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
        alogw("unknown mpp module:0x%x", pChn->mModId);
    }

    return SUCCESS;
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

static int CreateMuxChn(DemoAvAIGlassContext *pContext)
{
    ERRORTYPE ret;
    const char *pFilePath = pContext->stConfig.strVideoFile;
    int nMediaFd = open(pFilePath, O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (nMediaFd < 0)
    {
        aloge("fatal error! failed to open %s", pFilePath);
    }
    pContext->nMuxChn = 0;
    memset(&pContext->stMuxChnAttr, 0, sizeof(MUX_CHN_ATTR_S));
    pContext->stMuxChnAttr.mVideoAttrValidNum = 1;
    pContext->stMuxChnAttr.mVideoAttr[0].mWidth = pContext->AWVideoInputChnConfig.dst_width;
    pContext->stMuxChnAttr.mVideoAttr[0].mHeight = pContext->AWVideoInputChnConfig.dst_height;
    pContext->stMuxChnAttr.mVideoAttr[0].mVideoFrmRate = pContext->AWVideoInputChnConfig.fps*1000;
    pContext->stMuxChnAttr.mVideoAttr[0].mMaxKeyInterval = pContext->AWVideoInputChnConfig.gop;
    pContext->stMuxChnAttr.mVideoAttr[0].mVideoEncodeType = map_RT_VENC_CODEC_TYPE_to_PAYLOAD_TYPE_E(
        pContext->AWVideoInputChnConfig.encodeType);
    pContext->stMuxChnAttr.mVideoAttr[0].mRotateDegree = 0;
    //we can do this, muxer use veChn to link spspps and streamId, muxer don't need to operate veChn.
    //so we can use any number as veChn.
    pContext->stMuxChnAttr.mVideoAttr[0].mVeChn = pContext->AWVideoInputChnConfig.channelId;

    if (pContext->stConfig.nPcmChnCnt > 0)
    {
        pContext->stMuxChnAttr.mChannels = pContext->stConfig.nPcmChnCnt;
        pContext->stMuxChnAttr.mBitsPerSample = pContext->stConfig.nPcmBitWidth;
        pContext->stMuxChnAttr.mSamplesPerFrame = MAXDECODESAMPLE;
        pContext->stMuxChnAttr.mSampleRate = pContext->stConfig.nPcmSampleRate;
        pContext->stMuxChnAttr.mAudioEncodeType = pContext->stConfig.eAudioEncodeType;
    }

    pContext->stMuxChnAttr.mTextEncodeType = PT_MAX;

    //pContext->mMuxChnAttr.mMuxerId = 0;
    pContext->stMuxChnAttr.mMediaFileFormat = pContext->eFileFormat;
    pContext->stMuxChnAttr.mMaxFileDuration = 0;
    pContext->stMuxChnAttr.mCallbackOutFlag = FALSE;
    pContext->stMuxChnAttr.mFsWriteMode = FSWRITEMODE_SIMPLECACHE;
    pContext->stMuxChnAttr.mSimpleCacheSize = 64*1024;
    pContext->stMuxChnAttr.mAddRepairInfo = 0;
    pContext->stMuxChnAttr.mMaxFrmsTagInterval = 0;
    ret = AW_MPI_MUX_CreateChn(pContext->nMuxChn, &pContext->stMuxChnAttr, nMediaFd, 0);
    if(ret != SUCCESS)
    {
        aloge("fatal error! create muxChn[%d] fail ret[0x%x]!", pContext->nMuxChn, ret);
    }
    close(nMediaFd);
    nMediaFd = -1;
    pContext->ePolicy = RecordFileDurationPolicy_MinDuration;
    ret = AW_MPI_MUX_SetSwitchFileDurationPolicy(pContext->nMuxChn, pContext->ePolicy);
    if(ret != SUCCESS)
    {
        aloge("fatal error! set file duration policy[%d] to muxChn[%d] fail!", pContext->ePolicy, pContext->nMuxChn);
    }
    ret = AW_MPI_MUX_SetVeChnBindStreamId(pContext->nMuxChn, pContext->AWVideoInputChnConfig.channelId, pContext->nMuxVideoStreamId);
    if(ret != SUCCESS)
    {
        aloge("fatal error! set VeChnBindStreamId to muxChn[%d] fail!", pContext->nMuxChn);
    }
    MPPCallbackInfo cbInfo;
    cbInfo.cookie = (void*)pContext;
    cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
    AW_MPI_MUX_RegisterCallback(pContext->nMuxChn, &cbInfo);
    return 0;
}

static int SetSpsppsToMuxer(DemoAvAIGlassContext *pContext)
{
    alogd("try to get spspps from rtmedia and set to muxChn");
    if(RT_VENC_CODEC_H264 == pContext->AWVideoInputChnConfig.encodeType)
    {
        sps_pps_data_info stSpsPpsInfo;
        int result = AWVideoInput_GetSpsPpsInfo(pContext->AWVideoInputChnConfig.channelId, &stSpsPpsInfo);
        if(0 == result)
        {
            VencHeaderData stH264SpsPpsInfo;
            memset(&stH264SpsPpsInfo,0,sizeof(stH264SpsPpsInfo));
            stH264SpsPpsInfo.pBuffer = stSpsPpsInfo.buf;
            stH264SpsPpsInfo.nLength = stSpsPpsInfo.size;
            alogd("AWVideoInputChn[%d]: H264SpsPpsInfo.nLength: %d", pContext->AWVideoInputChnConfig.channelId,
                stH264SpsPpsInfo.nLength);
            AW_MPI_MUX_SetH264SpsPpsInfo(pContext->nMuxChn, pContext->AWVideoInputChnConfig.channelId, &stH264SpsPpsInfo);
        }
        else
        {
            aloge("fatal error! get spspps from rtmedia channel[%d] fail", pContext->AWVideoInputChnConfig.channelId);
        }
    }
    else if(RT_VENC_CODEC_H265 == pContext->AWVideoInputChnConfig.encodeType)
    {
        sps_pps_data_info stSpsPpsInfo;
        int result = AWVideoInput_GetSpsPpsInfo(pContext->AWVideoInputChnConfig.channelId, &stSpsPpsInfo);
        if(0 == result)
        {
            VencHeaderData stH265SpsPpsInfo;
            memset(&stH265SpsPpsInfo,0,sizeof(stH265SpsPpsInfo));
            stH265SpsPpsInfo.pBuffer = stSpsPpsInfo.buf;
            stH265SpsPpsInfo.nLength = stSpsPpsInfo.size;
            alogd("AWVideoInputChn[%d]: H265SpsPpsInfo.nLength: %d", pContext->AWVideoInputChnConfig.channelId,
                stH265SpsPpsInfo.nLength);
            AW_MPI_MUX_SetH265SpsPpsInfo(pContext->nMuxChn, pContext->AWVideoInputChnConfig.channelId, &stH265SpsPpsInfo);
        }
        else
        {
            aloge("fatal error! get spspps from AWVideoInputChn[%d] fail", pContext->AWVideoInputChnConfig.channelId);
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

static void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
    ERRORTYPE ret;
    DemoAvAIGlassContext *pContext = gpDemoAvAIGlassContext;
    pthread_mutex_lock(&pContext->MuxChnLock);
    if(0 == pContext->bMuxChnSetSpsppsFlag)
    {
        SetSpsppsToMuxer(pContext);
        pContext->bMuxChnSetSpsppsFlag = 1;
        AW_MPI_MUX_StartChn(pContext->nMuxChn);
    }
    pthread_mutex_unlock(&pContext->MuxChnLock);

    if(stream_info->data0 != NULL && stream_info->size0 > 0)
    {
        uint64_t cur_time = get_cur_time_us();

        uint64_t pts = stream_info->pts; //unit:us
        uint64_t pts_in_seconds = pts/1000/1000;

        if(pContext->stream_count_0%15 == 0)
        {
            alogd("*data-len:%p-%d,%p-%d,%p-%d, cnt = %d, kf = %d, pts = %llu us(%llu s), diff = %llu ms,  cur_time = %llu us, time-pts-diff = %llu ms",
                stream_info->data0, stream_info->size0, stream_info->data1, stream_info->size1, stream_info->data2, stream_info->size2,
                pContext->stream_count_0, stream_info->keyframe_flag,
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
        stVencStream.mpPack[0].mPTS = pts;
        stVencStream.mpPack[0].mbFrameEnd = TRUE;
        if(RT_VENC_CODEC_H264 == pContext->AWVideoInputChnConfig.encodeType)
        {
            stVencStream.mpPack[0].mDataType.enH264EType = (stream_info->keyframe_flag) ? H264E_NALU_ISLICE : H264E_NALU_PSLICE;
        }
        else if(RT_VENC_CODEC_H265 == pContext->AWVideoInputChnConfig.encodeType)
        {
            stVencStream.mpPack[0].mDataType.enH265EType = (stream_info->keyframe_flag) ? H265E_NALU_ISLICE : H265E_NALU_PSLICE;
        }
        else if (RT_VENC_CODEC_JPEG == pContext->AWVideoInputChnConfig.encodeType)
        {
            stVencStream.mpPack[0].mDataType.enJPEGEType = JPEGE_PACK_PIC;
        }
        else
        {
            alogw("fatal error! unsupported encodeType:%d", pContext->AWVideoInputChnConfig.encodeType);
        }
        PAYLOAD_TYPE_E ePayloadType = map_RT_VENC_CODEC_TYPE_to_PAYLOAD_TYPE_E(pContext->AWVideoInputChnConfig.encodeType);
        stVencStream.mpPack[0].mDataNum = stream_info->nDataNum;
        for(int i=0; i<stream_info->nDataNum; i++)
        {
            stVencStream.mpPack[0].mPackInfo[i].mPackType = map_VENC_OUTPUT_PACK_TYPE_to_VENC_DATA_TYPE_U(
                stream_info->stPackInfo[i].uType, ePayloadType);
            stVencStream.mpPack[0].mPackInfo[i].mPackOffset = stream_info->stPackInfo[i].nOffset;
            stVencStream.mpPack[0].mPackInfo[i].mPackLength = stream_info->stPackInfo[i].nLength;
            //alogd("frmcnt[%d]:%d/%d:%d-%d-%d", pContext->stream_count_0, i, stream_info->stream_data->nDataNum,
            //    stVencStream.mpPack[0].mPackInfo[i].mPackType, stVencStream.mpPack[0].mPackInfo[i].mPackOffset,
            //    stVencStream.mpPack[0].mPackInfo[i].mPackLength);
        }
        stVencStream.mSeq = stream_info->id; //pContext->stream_count_0
        ret = AW_MPI_MUX_SendVideoStreamSync(pContext->nMuxChn, &stVencStream, pContext->nMuxVideoStreamId);
        if(ret != SUCCESS)
        {
            aloge("fatal error! send video stream to mux fail[0x%x]", ret);
        }
    }
    else
    {
        aloge("fatal error! stream data error: data = %p, len = %d, streamCount:%d", stream_info->data0, stream_info->size0,
            pContext->stream_count_0);
        return;
    }
    pContext->stream_count_0++;
}

static PAYLOAD_TYPE_E convertCodecTypeStringToPAYLOAD_TYPE_E(char *pStrCodecType)
{
    PAYLOAD_TYPE_E ePayloadType;
    if (!strcmp(pStrCodecType, "H.264"))
    {
        ePayloadType = PT_H264;
    }
    else if (!strcmp(pStrCodecType, "H.265"))
    {
        ePayloadType = PT_H265;
    }
    else if (!strcmp(pStrCodecType, "MJPEG"))
    {
        ePayloadType = PT_MJPEG;
    }
    else if (!strcmp(pStrCodecType, "aac"))
    {
        ePayloadType = PT_AAC;
    }
    else if (!strcmp(pStrCodecType, "mp3"))
    {
        ePayloadType = PT_MP3;
    }
    else if (!strcmp(pStrCodecType, "pcm"))
    {
        ePayloadType = PT_PCM_AUDIO;
    }
    else if (!strcmp(pStrCodecType, "g711a"))
    {
        ePayloadType = PT_G711A;
    }
    else if (!strcmp(pStrCodecType, "g711u"))
    {
        ePayloadType = PT_G711U;
    }
    else
    {
        aloge("fatal error! unknown codec type:%s", pStrCodecType);
        ePayloadType = PT_BUTT;
    }
    return ePayloadType;
}

static MEDIA_FILE_FORMAT_E convertSuffixStringToMEDIA_FILE_FORMAT_E(char *pStrSuffix)
{
    MEDIA_FILE_FORMAT_E eFileFormat;
    if(!strcmp(".mp4", pStrSuffix))
    {
        eFileFormat = MEDIA_FILE_FORMAT_MP4;
    }
    else if(!strcmp(".ts", pStrSuffix))
    {
        eFileFormat = MEDIA_FILE_FORMAT_TS;
    }
    else
    {
        alogd("unknown file suffix:[%s], use raw file format", pStrSuffix);
        eFileFormat = MEDIA_FILE_FORMAT_RAW;
    }
    return eFileFormat;
}

static int parseCmdLine(DemoAvAIGlassContext *pContext, int argc, char** argv)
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
                "\t-path /mnt/extsd/demo_av_aiglass.conf\n");
            break;
       }
       else if (*argv)
       {
          argv++;
       }
    }

    return ret;
}

static int loadConfigPara(DemoAvAIGlassContext *pContext, const char *pConfPath)
{
    int ret = 0;
    char *ptr = NULL;

    pContext->stConfig.eAIGlassMode = AIGlassMode_Picture;
    pContext->stConfig.nTakePictureNum = 1;
    pContext->stConfig.nPictureInterval = 1000;
    strcpy(pContext->stConfig.strPictureDir, "/mnt/extsd/aiglass");
    pContext->stConfig.nPcmChnCnt = 1;
    pContext->stConfig.nPcmBitWidth = 16;
    pContext->stConfig.nPcmSampleRate = 16000;
    pContext->stConfig.nAiVolume = 90;
    pContext->stConfig.eAudioEncodeType = PT_AAC;
    pContext->stConfig.nAudioBitrate = 32000;
    strcpy(pContext->stConfig.strVideoFile, "/mnt/extsd/aiglass.mp4");
    pContext->stConfig.nTestDuration = 10;

    if (pConfPath != NULL)
    {
        CONFPARSER_S stConf;
        memset(&stConf, 0, sizeof(CONFPARSER_S));
        ret = createConfParser(pConfPath, &stConf);
        if (ret < 0)
        {
            aloge("load conf fail");
            return -1;
        }

        pContext->stConfig.eAIGlassMode = (AIGlassMode)GetConfParaInt(&stConf, DEMO_AV_AIGLASS_AIGLASS_MODE, 0);
        pContext->stConfig.nTakePictureNum = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_TAKE_PICTURE_NUM, 0);
        pContext->stConfig.nPictureInterval = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_PICTURE_INTERVAL, 0);
        ptr = (char*)GetConfParaString(&stConf, DEMO_AV_AIGLASS_PICTURE_DIR, NULL);
        if (ptr != NULL)
        {
            strcpy(pContext->stConfig.strPictureDir, ptr);
        }
        pContext->stConfig.nPcmChnCnt = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_PCM_CHN_CNT, 0);
        pContext->stConfig.nPcmBitWidth = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_PCM_BIT_WIDTH, 0);
        pContext->stConfig.nPcmSampleRate = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_PCM_SAMPLE_RATE, 0);
        pContext->stConfig.nAiVolume = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_AI_VOLUME, 0);
        ptr = (char *)GetConfParaString(&stConf, DEMO_AV_AIGLASS_AUDIO_ENCODE_TYPE, NULL);
        pContext->stConfig.eAudioEncodeType = convertCodecTypeStringToPAYLOAD_TYPE_E(ptr);
        pContext->stConfig.nAudioBitrate = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_AUDIO_BITRATE, 0);
        ptr = (char *)GetConfParaString(&stConf, DEMO_AV_AIGLASS_VIDEO_FILE, NULL);
        if (ptr != NULL)
        {
            strcpy(pContext->stConfig.strVideoFile, ptr);
        }
        pContext->stConfig.nTestDuration = GetConfParaInt(&stConf, DEMO_AV_AIGLASS_TEST_DURATION, 0);

        destroyConfParser(&stConf);
    }
    //parse video file directory from video file path.
    char *pLastSlash = strrchr(pContext->stConfig.strVideoFile, '/');
    if(pLastSlash != NULL)
    {
        int dirLen = pLastSlash-pContext->stConfig.strVideoFile;
        strncpy(pContext->strVideoFileDir, pContext->stConfig.strVideoFile, dirLen);
        pContext->strVideoFileDir[dirLen] = '\0';

        char *pFileName = pLastSlash+1;
        strcpy(pContext->strVideoFileName, pFileName);
    }
    else
    {
        strcpy(pContext->strVideoFileDir, "");
        strcpy(pContext->strVideoFileName, pContext->stConfig.strVideoFile);
    }

    //get file format from suffix of file name.
    char *pLastDot = strrchr(pContext->stConfig.strVideoFile, '.');
    if(pLastDot != NULL)
    {
        pContext->eFileFormat = convertSuffixStringToMEDIA_FILE_FORMAT_E(pLastDot);
    }
    else
    {
        pContext->eFileFormat = MEDIA_FILE_FORMAT_RAW;
    }

    alogd("config params: mode:%d, picture:%d-%d-%s, audio:%d-%d-%d-%d-%d-%d, file:%s-%d", pContext->stConfig.eAIGlassMode,
        pContext->stConfig.nTakePictureNum, pContext->stConfig.nPictureInterval, pContext->stConfig.strPictureDir,
        pContext->stConfig.nPcmChnCnt, pContext->stConfig.nPcmBitWidth, pContext->stConfig.nPcmSampleRate,
        pContext->stConfig.nAiVolume, pContext->stConfig.eAudioEncodeType, pContext->stConfig.nAudioBitrate,
        pContext->stConfig.strVideoFile, pContext->stConfig.nTestDuration);
    return SUCCESS;
}

static void* StreamDispatchThread(void *pThreadData)
{
    DemoAvAIGlassContext *pContext = (DemoAvAIGlassContext *)pThreadData;
    int result = 0;
    ERRORTYPE ret;
    message_t stCmdMsg;
    handle_set rdFds;
    prctl(PR_SET_NAME, (unsigned long)"StrmDispatch", 0, 0, 0);

    int nAeChnFd = AW_MPI_AENC_GetHandle(pContext->nAEncChnId);
    int nMaxFd = nAeChnFd;
    int nReadyCnt;

    while(1)
    {
    PROCESS_MESSAGE:
        if (get_message(&pContext->StreamDispatchCmdQueue, &stCmdMsg) == 0)
        {
            alogv("StreamDispatch Thread receive command:%d", stCmdMsg.command);
            if (DemoAvAIGlass_Stop == stCmdMsg.command)
            {
                // Kill thread
                goto EXIT;
            }
            else
            {
                aloge("fatal error! unknown command:%d", stCmdMsg.command);
            }
            //precede to process message
            goto PROCESS_MESSAGE;
        }

        AW_MPI_SYS_HANDLE_ZERO(&rdFds);
        AW_MPI_SYS_HANDLE_SET(nAeChnFd, &rdFds);
        nReadyCnt = AW_MPI_SYS_HANDLE_Select(nMaxFd+1, &rdFds, 200);
        if(nReadyCnt > 0)
        {
            if(AW_MPI_SYS_HANDLE_ISSET(nAeChnFd, &rdFds))
            {
                AUDIO_STREAM_S stAudioStream;
                ret = AW_MPI_AENC_GetStream(pContext->nAEncChnId, &stAudioStream, 0);
                if (SUCCESS == ret)
                {
                    ret = AW_MPI_MUX_SendAudioStreamSync(pContext->nMuxChn, &stAudioStream, pContext->nMuxAudioStreamId);
                    if(ret != SUCCESS)
                    {
                        aloge("fatal error! send audio stream to mux fail[0x%x]", ret);
                    }
                    ret = AW_MPI_AENC_ReleaseStream(pContext->nAEncChnId, &stAudioStream);
                    if(ret != SUCCESS)
                    {
                        aloge("fatal error! why aenc release stream fail[0x%x]?", ret);
                    }
                }
                else
                {
                    aloge("fatal error! aenc get stream fail[0x%x]!", ret);
                }
            }
            else
            {
                aloge("fatal error! IsSet fail?");
            }
        }
        else
        {
            alogd("handle_select timeout! fd cnts:%d", nReadyCnt);
        }
    }

EXIT:
    alogd("StreamDispatch thread exit");
    return (void*)result;
}

DemoAvAIGlassContext *createDemoAvAIGlassContext()
{
    int result;
    DemoAvAIGlassContext *pContext = calloc(1, sizeof(DemoAvAIGlassContext));
    if(NULL == pContext)
    {
        aloge("fatal error! malloc fail");
        return NULL;
    }
    result = pthread_mutex_init(&pContext->MuxChnLock, NULL);
    if (result!=0)
    {
        aloge("fatal error! mutex init fail");
    }
    result = message_create(&pContext->StreamDispatchCmdQueue);
    if(result != 0)
    {
        aloge("fatal error! message create fail!");
    }
    cdx_sem_init(&pContext->finish_sem, 0);
    return pContext;
}

void deleteDemoAvAIGlassContext(DemoAvAIGlassContext *pContext)
{
    int result;
    cdx_sem_deinit(&pContext->finish_sem);
    message_destroy(&pContext->StreamDispatchCmdQueue);
    result = pthread_mutex_destroy(&pContext->MuxChnLock);
    if (result!=0)
    {
        aloge("fatal error! mutex destroy fail");
    }
    free(pContext);
}

static int configVideoInputConfigByPresetConfig(VideoInputConfig *pAWVideoInputConfig, PresetRtMediaChnConfig *pPresetConfig)
{
    memset(pAWVideoInputConfig, 0, sizeof(VideoInputConfig));
    pAWVideoInputConfig->channelId = pPresetConfig->ch_id;
    pAWVideoInputConfig->fps = pPresetConfig->fps;
    pAWVideoInputConfig->gop = pPresetConfig->gop;
    pAWVideoInputConfig->mRcMode = (0==pPresetConfig->vbr)?AW_CBR:AW_VBR;
    pAWVideoInputConfig->qp_range.nMinqp = pPresetConfig->qp_range.nMinqp;
    pAWVideoInputConfig->qp_range.nMaxqp = pPresetConfig->qp_range.nMaxqp;
    pAWVideoInputConfig->qp_range.nMinPqp = pPresetConfig->qp_range.nMinPqp;
    pAWVideoInputConfig->qp_range.nMaxPqp = pPresetConfig->qp_range.nMaxPqp;
    pAWVideoInputConfig->qp_range.nQpInit = pPresetConfig->qp_range.nQpInit;
    pAWVideoInputConfig->qp_range.bEnMbQpLimit = pPresetConfig->qp_range.bEnMbQpLimit;
    pAWVideoInputConfig->pixelformat = pPresetConfig->pix_fmt;
    pAWVideoInputConfig->enable_sharp = pPresetConfig->enable_sharp;
    pAWVideoInputConfig->bonline_channel = pPresetConfig->bonline_channel;
    pAWVideoInputConfig->share_buf_num = pPresetConfig->share_buf_num;
    pAWVideoInputConfig->vin_buf_num = pPresetConfig->vin_buf_num;
    pAWVideoInputConfig->breduce_refrecmem = pPresetConfig->reduce_refrec_mem;
    pAWVideoInputConfig->venc_video_signal.video_format = DEFAULT;
    pAWVideoInputConfig->venc_video_signal.full_range_flag = 1;
    pAWVideoInputConfig->venc_video_signal.src_colour_primaries = VENC_BT709;
    pAWVideoInputConfig->venc_video_signal.dst_colour_primaries = VENC_BT709;
    pAWVideoInputConfig->product_mode = pPresetConfig->product_mode;
    pAWVideoInputConfig->output_mode = pPresetConfig->out_mode;
    pAWVideoInputConfig->width = pPresetConfig->res_w;
    pAWVideoInputConfig->height = pPresetConfig->res_h;
    pAWVideoInputConfig->dst_width = pPresetConfig->res_w;
    pAWVideoInputConfig->dst_height = pPresetConfig->res_h;
    pAWVideoInputConfig->bitrate    = pPresetConfig->bit_rate*1024;
    pAWVideoInputConfig->encodeType = pPresetConfig->codec_type;
    pAWVideoInputConfig->drop_frame_num = 0;
    pAWVideoInputConfig->enable_wdr = 0;
    pAWVideoInputConfig->profile = VENC_H264ProfileMain;
    pAWVideoInputConfig->level   = VENC_H264Level51;
    pAWVideoInputConfig->enable_isp2ve_linkage = pPresetConfig->isp2ve_en;
    pAWVideoInputConfig->enable_ve2isp_linkage = pPresetConfig->ve2isp_en;
    pAWVideoInputConfig->vbr_param.nMovingTh = pPresetConfig->vbr_param.nMovingTh;
    pAWVideoInputConfig->vbr_param.nQuality = pPresetConfig->vbr_param.nQuality;
    pAWVideoInputConfig->vbr_param.nIFrmBitsCoef = pPresetConfig->vbr_param.nIFrmBitsCoef;
    pAWVideoInputConfig->vbr_param.nPFrmBitsCoef = pPresetConfig->vbr_param.nPFrmBitsCoef;
    pAWVideoInputConfig->vbr_opt_enable = pPresetConfig->vbr_opt_enable;
    pAWVideoInputConfig->enable_tdm_raw = pPresetConfig->enable_tdm_raw;
    pAWVideoInputConfig->tdm_rxbuf_cnt = pPresetConfig->tdm_rxbuf_cnt;
    pAWVideoInputConfig->dma_merge_mode = pPresetConfig->dma_merge_mode;

    return 0;
}

int main(int argc, char** argv)
{
    int result = 0;
    ERRORTYPE ret;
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

    alogd("demo_av_aiglass begin");
    DemoAvAIGlassContext *pContext = createDemoAvAIGlassContext();
    pContext->nMuxVideoStreamId = 0;
    pContext->nMuxAudioStreamId = 1;
    gpDemoAvAIGlassContext = pContext;

    /* register process function for SIGINT, to exit program. */
    if (signal(SIGINT, handle_exit) == SIG_ERR)
    {
        aloge("can't catch SIGSEGV");
    }

    if (parseCmdLine(pContext, argc, argv) != SUCCESS)
    {
        aloge("parse cmdline fail");
        result = -1;
        goto _err0;
    }
    char *pConfPath = NULL;
    if(argc > 1)
    {
        if (strlen(pContext->stCmdLineParam.strConfigFilePath) > 0)
        {
            pConfPath = pContext->stCmdLineParam.strConfigFilePath;
        }
    }

    if (loadConfigPara(pContext, pConfPath) != SUCCESS)
    {
        aloge("load config file fail");
        result = -1;
        goto _err0;
    }
    CreateFolder(pContext->stConfig.strPictureDir);
    CreateFolder(pContext->strVideoFileDir);

    pContext->stream_count_0 = 0;

    pContext->stSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->stSysConf);
    AW_MPI_SYS_Init();

    AWVideoInput_SetLogLevel(AWRT_LOG_LEVEL_DEBUG);
    result = AWVideoInput_Init();
    if (result != 0)
    {
        aloge("fatal error! AWVideoInput init fail:%d", result);
    }

    if (AIGlassMode_Record == pContext->stConfig.eAIGlassMode)
    {
        pContext->nChnId = 0;
        result = AWVideoInput_GetPresetConfig(pContext->nChnId, &pContext->presetChnConfig);
        if (result != 0)
        {
            aloge("fatal error! get AWVideoInputChn[%d] preset config fail:%d", pContext->nChnId, result);
        }
        if (pContext->nChnId != pContext->presetChnConfig.ch_id)
        {
            aloge("fatal error! AWVideoInputChn not match:%d!=%d", pContext->nChnId, pContext->presetChnConfig.ch_id);
        }
        if (0 == pContext->presetChnConfig.b_get_from_dts)
        {
            aloge("fatal error! AWVideoInputChn[%d] not enable[%d]?", pContext->nChnId, pContext->presetChnConfig.b_get_from_dts);
        }
        //use preset config to config VideoInputConfig.
        configVideoInputConfigByPresetConfig(&pContext->AWVideoInputChnConfig, &pContext->presetChnConfig);
        result = AWVideoInput_Configure(pContext->nChnId, &pContext->AWVideoInputChnConfig);
        if (result != 0)
        {
            aloge("fatal error! AWVideoInputChn[%d] configure fail:%d", pContext->nChnId, result);
        }
        if (pContext->stConfig.nPcmChnCnt > 0)
        {
            //prepare audio stream
            pContext->nAIDevId = 0;
            pContext->nAIChnId = 0;
            pContext->stAioAttr.enSamplerate = map_SampleRate_to_AUDIO_SAMPLE_RATE_E(pContext->stConfig.nPcmSampleRate);
            pContext->stAioAttr.enBitwidth = map_BitWidth_to_AUDIO_BIT_WIDTH_E(pContext->stConfig.nPcmBitWidth);
            pContext->stAioAttr.mChnCnt = pContext->stConfig.nPcmChnCnt;
            pContext->stAioAttr.mMicNum = 1;
            pContext->stAioAttr.ai_aec_en = 0;
            pContext->stAioAttr.ai_ans_en = 0;
            pContext->stAioAttr.ai_agc_en = 0;
            AW_MPI_AI_SetPubAttr(pContext->nAIDevId, &pContext->stAioAttr);
            AW_MPI_AI_Enable(pContext->nAIDevId);
            ret = AW_MPI_AI_CreateChn(pContext->nAIDevId, pContext->nAIChnId, NULL);
            if (ret != SUCCESS)
            {
                aloge("fatal error! create aiChn[%d-%d] fail", pContext->nAIDevId, pContext->nAIChnId);
            }
            MPPCallbackInfo cbInfo;
            cbInfo.cookie = (void*)pContext;
            cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
            AW_MPI_AI_RegisterCallback(pContext->nAIDevId, pContext->nAIChnId, &cbInfo);

            pContext->nAEncChnId = 0;
            pContext->stAEncAttr.AeAttr.Type = pContext->stConfig.eAudioEncodeType;
            pContext->stAEncAttr.AeAttr.channels = pContext->stConfig.nPcmChnCnt;
            pContext->stAEncAttr.AeAttr.bitsPerSample = pContext->stConfig.nPcmBitWidth;
            pContext->stAEncAttr.AeAttr.sampleRate = pContext->stConfig.nPcmSampleRate;
            pContext->stAEncAttr.AeAttr.bitRate = pContext->stConfig.nAudioBitrate;
            pContext->stAEncAttr.AeAttr.attachAACHeader = 0;
            pContext->stAEncAttr.AeAttr.mInBufSize = 0;
            pContext->stAEncAttr.AeAttr.mOutBufCnt = 0;
            ret = AW_MPI_AENC_CreateChn(pContext->nAEncChnId, &pContext->stAEncAttr);
            if (ret != SUCCESS)
            {
                aloge("fatal error! create aenc chn fail");
            }
            AW_MPI_AENC_RegisterCallback(pContext->nAEncChnId, &cbInfo);

            MPP_CHN_S stSrcAiChn = {MOD_ID_AI, pContext->nAIDevId, pContext->nAIChnId};
            MPP_CHN_S stDstAEncChn = {MOD_ID_AENC, 0, pContext->nAEncChnId};
            AW_MPI_SYS_Bind(&stSrcAiChn, &stDstAEncChn);
        }
        //prepare mux chn
        CreateMuxChn(pContext);

        //start to record
        AWVideoInput_CallBack(pContext->AWVideoInputChnConfig.channelId, video_stream_cb, 0);
        AWVideoInput_Start(pContext->AWVideoInputChnConfig.channelId, 1);
        pthread_mutex_lock(&pContext->MuxChnLock);
        if(0 == pContext->bMuxChnSetSpsppsFlag)
        {
            SetSpsppsToMuxer(pContext);
            pContext->bMuxChnSetSpsppsFlag = 1;
            AW_MPI_MUX_StartChn(pContext->nMuxChn);
        }
        pthread_mutex_unlock(&pContext->MuxChnLock);
        if (pContext->stConfig.nPcmChnCnt > 0)
        {
            AW_MPI_AI_EnableChn(pContext->nAIDevId, pContext->nAIChnId);
            AW_MPI_AENC_StartRecvPcm(pContext->nAEncChnId);
            result = pthread_create(&pContext->StreamDispatchThreadId, NULL, StreamDispatchThread, pContext);
            if(result != 0)
            {
                aloge("fatal error! pthread create fail!");
            }
        }

        //* wait for finish
        if (pContext->stConfig.nTestDuration > 0)
        {
            cdx_sem_down_timedwait(&pContext->finish_sem, pContext->stConfig.nTestDuration*1000);
        }
        else
        {
            cdx_sem_down(&pContext->finish_sem);
        }
        alogd("app will stop and exit now.");
        //AWVideoInput_Start(pContext->config_0.channelId, 0);
        result = AWVideoInput_Destroy(pContext->AWVideoInputChnConfig.channelId);
        if (result != 0)
        {
            aloge("fatal error! AWVideoInputChn[%d] destroy fail:%d", pContext->AWVideoInputChnConfig.channelId, result);
        }

        if (pContext->stConfig.nPcmChnCnt > 0)
        {
            message_t stMsg;
            InitMessage(&stMsg);
            stMsg.command = DemoAvAIGlass_Stop;
            put_message(&pContext->StreamDispatchCmdQueue, &stMsg);
            int StreamDispatchResult;
            result = pthread_join(pContext->StreamDispatchThreadId, (void**) &StreamDispatchResult);
            if(result != 0)
            {
                aloge("fatal error! pthread join fail[%d]", result);
            }

            //stop
            ret = AW_MPI_AI_DisableChn(pContext->nAIDevId, pContext->nAIChnId);
            if(ret != SUCCESS)
            {
                aloge("fatal error! ai disable chn fail[0x%x]", ret);
            }
            ret = AW_MPI_AENC_StopRecvPcm(pContext->nAEncChnId);
            if(ret != SUCCESS)
            {
                aloge("fatal error! aenc stop chn fail[0x%x]", ret);
            }
        }
        ret = AW_MPI_MUX_StopChn(pContext->nMuxChn, FALSE);
        if(ret != SUCCESS)
        {
            aloge("fatal error! muxChn stop fail[0x%x]", ret);
        }
        //destroy
        ret = AW_MPI_MUX_DestroyChn(pContext->nMuxChn);
        if(ret != SUCCESS)
        {
            aloge("fatal error! muxChn destroy fail[0x%x]", ret);
        }
        if (pContext->stConfig.nPcmChnCnt > 0)
        {
            ret = AW_MPI_AENC_DestroyChn(pContext->nAEncChnId);
            if(ret != SUCCESS)
            {
                aloge("fatal error! aenc destroy chn fail[0x%x]", ret);
            }
            ret = AW_MPI_AI_DestroyChn(pContext->nAIDevId, pContext->nAIChnId);
            if(ret != SUCCESS)
            {
                aloge("fatal error! ai destroy chn fail[0x%x]", ret);
            }
        }
    }
    else if (AIGlassMode_Picture == pContext->stConfig.eAIGlassMode)
    {
        pContext->nChnId = 0; // need change to chn1
        //1. main AWVideoInputChn will take picture.
        result = AWVideoInput_GetPresetConfig(pContext->nChnId, &pContext->presetChnConfig);
        if (result != 0)
        {
            aloge("fatal error! get AWVideoInputChn[%d] preset config fail:%d", pContext->nChnId, result);
        }
        if (pContext->nChnId != pContext->presetChnConfig.ch_id)
        {
            aloge("fatal error! AWVideoInputChn not match:%d!=%d", pContext->nChnId, pContext->presetChnConfig.ch_id);
        }
        if (0 == pContext->presetChnConfig.b_get_from_dts)
        {
            aloge("fatal error! AWVideoInputChn[%d] not enable[%d]?", pContext->nChnId, pContext->presetChnConfig.b_get_from_dts);
        }
        if (pContext->presetChnConfig.out_mode != OUTPUT_MODE_YUV)
        {
            aloge("fatal error! In aiglass picture mode, but AWVideoInputChn[%d] preset config output_mode[%d] is wrong!",
                pContext->nChnId, pContext->presetChnConfig.out_mode);
        }
        alogd("aiglass picture mode: AWVideoInputChn[%d] output_mode[%d], jpg[%d-%dx%d-%d]", pContext->nChnId,
            pContext->presetChnConfig.out_mode, pContext->presetChnConfig.catchjpg_en, pContext->presetChnConfig.jpg_w,
            pContext->presetChnConfig.jpg_h, pContext->presetChnConfig.jpg_qp);
        //use preset config to config VideoInputConfig.
        configVideoInputConfigByPresetConfig(&pContext->AWVideoInputChnConfig, &pContext->presetChnConfig);
        result = AWVideoInput_Configure(pContext->nChnId, &pContext->AWVideoInputChnConfig);
        if (result != 0)
        {
            aloge("fatal error! AWVideoInputChn[%d] configure fail:%d", pContext->nChnId, result);
        }
        result = AWVideoInput_Start(pContext->AWVideoInputChnConfig.channelId, 1);
        if (result != 0)
        {
            aloge("fatal error! AWVideoInputChn[%d] start fail:%d", pContext->nChnId, result);
        }

        if (pContext->presetChnConfig.b_get_from_dts)
        {
            int nJpegBufSize = pContext->presetChnConfig.jpg_w*pContext->presetChnConfig.jpg_h*3/2/3;
            char *pJpegBuf = (char *)malloc(nJpegBufSize);
            if(NULL == pJpegBuf)
            {
                aloge("fatal error! malloc %d bytes failed", nJpegBufSize);
            }
            memset(pJpegBuf, 0, nJpegBufSize);

            pContext->stCatchJpegConfig.channel_id = pContext->nChnId;
            pContext->stCatchJpegConfig.width = pContext->presetChnConfig.jpg_w;
            pContext->stCatchJpegConfig.height = pContext->presetChnConfig.jpg_h;
            pContext->stCatchJpegConfig.qp = pContext->presetChnConfig.jpg_qp;
            pContext->stCatchJpegConfig.b_enable_sharp = pContext->presetChnConfig.jpg_enable_sharp;
            AWVideoInput_CatchJpegConfig(&pContext->stCatchJpegConfig);
            int nJpegLen;
            for (int i=0; i<pContext->stConfig.nTakePictureNum; i++)
            {
                nJpegLen = nJpegBufSize;
                result = AWVideoInput_CatchJpeg(pJpegBuf, &nJpegLen, pContext->nChnId);
                if (0 == result)
                {
                    alogd("AWVideoInputChn[%d] catch jpeg: len=%d/%d, size=%dx%d, cnt=%d", pContext->nChnId, nJpegLen, nJpegBufSize,
                        pContext->stCatchJpegConfig.width, pContext->stCatchJpegConfig.height, i);
                    snprintf(pContext->strPicturePath, sizeof(pContext->strPicturePath), "%s/pic%d.jpg", pContext->stConfig.strPictureDir,
                        i);
                    FILE *pJpegFile = fopen(pContext->strPicturePath, "wb");
                    if (pJpegFile != NULL)
                    {
                        fwrite(pJpegBuf, 1, nJpegLen, pJpegFile);
                        fclose(pJpegFile);
                        alogd("catch jpeg store to file:%s", pContext->strPicturePath);
                    }
                    else
                    {
                        aloge("fatal error! fopen [%s] fail!", pContext->strPicturePath);
                    }
                }
                else
                {
                    aloge("fatal error! AWVideoInputChn[%d] catchJpeg fail:%d, jpgBufSize=%d", pContext->nChnId, result, nJpegBufSize);
                }

                if (i+1 < pContext->stConfig.nTakePictureNum)
                {
                    if (pContext->stConfig.nPictureInterval > 0)
                    {
                        alogd("wait %d ms to catch jpeg again!", pContext->stConfig.nPictureInterval);
                        usleep(pContext->stConfig.nPictureInterval*1000);
                    }
                }
            }

            if (pJpegBuf)
            {
                free(pJpegBuf);
                pJpegBuf = NULL;
            }
        }

        //2. thumb AWVideoInputChn must exit. We know it is chn4 or chn5
        int nThumbChn = 4; //need change to chn5.
        PresetRtMediaChnConfig stPresetThumbChnConfig;
        result = AWVideoInput_GetPresetConfig(nThumbChn, &stPresetThumbChnConfig);
        if (result != 0)
        {
            aloge("fatal error! get AWVideoInputChn[%d] preset config fail:%d", nThumbChn, result);
        }
        if (stPresetThumbChnConfig.b_get_from_dts)
        {
            if (nThumbChn != stPresetThumbChnConfig.ch_id)
            {
                aloge("fatal error! AWVideoInputChn not match:%d!=%d", nThumbChn, stPresetThumbChnConfig.ch_id);
            }
            if (stPresetThumbChnConfig.out_mode != OUTPUT_MODE_YUV)
            {
                aloge("fatal error! In aiglass picture mode, but AWVideoInputChn[%d] preset config output_mode[%d] is wrong!",
                    nThumbChn, stPresetThumbChnConfig.out_mode);
            }
            alogd("aiglass picture mode: AWVideoInputChn[%d] output_mode[%d], jpg[%d-%dx%d-%d]", nThumbChn,
                stPresetThumbChnConfig.out_mode, stPresetThumbChnConfig.catchjpg_en, stPresetThumbChnConfig.jpg_w,
                stPresetThumbChnConfig.jpg_h, stPresetThumbChnConfig.jpg_qp);
            //use preset config to config VideoInputConfig.
            VideoInputConfig stThumbChnConfig;
            configVideoInputConfigByPresetConfig(&stThumbChnConfig, &stPresetThumbChnConfig);
            result = AWVideoInput_Configure(nThumbChn, &stThumbChnConfig);
            if (result != 0)
            {
                aloge("fatal error! AWVideoInputChn[%d] configure fail:%d", nThumbChn, result);
            }
            result = AWVideoInput_Start(nThumbChn, 1);
            if (result != 0)
            {
                aloge("fatal error! AWVideoInputChn[%d] start fail:%d", nThumbChn, result);
            }
            if (stPresetThumbChnConfig.b_get_from_dts && stPresetThumbChnConfig.catchjpg_en)
            {
                pContext->stCatchJpegConfig.channel_id = nThumbChn;
                pContext->stCatchJpegConfig.width = stPresetThumbChnConfig.jpg_w;
                pContext->stCatchJpegConfig.height = stPresetThumbChnConfig.jpg_h;
                pContext->stCatchJpegConfig.qp = stPresetThumbChnConfig.jpg_qp;
                pContext->stCatchJpegConfig.b_enable_sharp = stPresetThumbChnConfig.jpg_enable_sharp;
                AWVideoInput_CatchJpegConfig(&pContext->stCatchJpegConfig);
                //we don't want to get thumb jpeg, but we must call AWVideoInput_CatchJpeg() to guarantee rt_media to destroy
                // rt_venc_component which encoded thumb jpeg.
                int nJpegLen = 0;
                result = AWVideoInput_CatchJpeg(NULL, &nJpegLen, nThumbChn);
                alogd("AWVideoInputChn[%d] catch thumbJpeg should be fail:%d, it is expected.", nThumbChn, result);
            }

            //close thumb chn first, then main chn.
            result = AWVideoInput_Destroy(nThumbChn);
            if (result != 0)
            {
                aloge("fatal error! AWVideoInputChn[%d] destroy fail:%d", nThumbChn, result);
            }
        }
        else
        {
            alogd("AWVideoInputChn[%d] not enable[%d] in kernel setup.", nThumbChn, stPresetThumbChnConfig.b_get_from_dts);
        }

        //3. destroy rt_media_chn.
        result = AWVideoInput_Destroy(pContext->nChnId);
        if (result != 0)
        {
            aloge("fatal error! AWVideoInputChn[%d] destroy fail:%d", pContext->nChnId, result);
        }
    }
    else if (AIGlassMode_Normal == pContext->stConfig.eAIGlassMode)
    {
        alogd("aiglass mode is normal, continue to do something");
    }

_exit:
    AWVideoInput_DeInit();
    AW_MPI_SYS_Exit();
    deleteDemoAvAIGlassContext(pContext);
    alogd("demo_av_aiglass finish!");
    log_quit();
    return result;

_err0:
    deleteDemoAvAIGlassContext(pContext);
    return result;
}

