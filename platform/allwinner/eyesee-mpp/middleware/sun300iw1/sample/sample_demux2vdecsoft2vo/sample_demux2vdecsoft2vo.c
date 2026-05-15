
#define LOG_TAG "SampleDemux2Vdecsoft2Vo"

#include "sample_demux2vdecsoft2vo.h"

#include <fcntl.h>
#include <mpi_clock.h>
#include <mpi_demux.h>
#include <mpi_vdec.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>

#include "hwdisplay.h"
#include "plat_log.h"
#include "sample_demux2vdecsoft2vo_common.h"

#define DMX2VDEC2SOFTVO_DEFAULT_SRC_FILE "/mnt/extsd/test.mp4"

static SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData;

static ERRORTYPE InitDemux2Vdecsoft2VoData(void)
{
    pDemux2VdecSoft2VoData =
        (SAMPLE_DEMUX2VDECSOFT2VO_S *)malloc(sizeof(SAMPLE_DEMUX2VDECSOFT2VO_S));
    if (pDemux2VdecSoft2VoData == NULL) {
        aloge("malloc struct fail");
        return FAILURE;
    }

    memset(pDemux2VdecSoft2VoData, 0, sizeof(SAMPLE_DEMUX2VDECSOFT2VO_S));

    pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pDemux2VdecSoft2VoData->mConfigPara.mMaxVdecOutputWidth = 1920;
    pDemux2VdecSoft2VoData->mConfigPara.mMaxVdecOutputHeight = 1080;

    pDemux2VdecSoft2VoData->mDmxChn = MM_INVALID_CHN;
    pDemux2VdecSoft2VoData->mVdecSoftChn = MM_INVALID_CHN;
    pDemux2VdecSoft2VoData->mClockChn = MM_INVALID_CHN;

    pDemux2VdecSoft2VoData->mVoDev = MM_INVALID_DEV;
    pDemux2VdecSoft2VoData->mVoLayer = MM_INVALID_CHN;
    pDemux2VdecSoft2VoData->mVoChn = MM_INVALID_CHN;
    pDemux2VdecSoft2VoData->mUILayer = MM_INVALID_CHN;

    return SUCCESS;
}

static int parseCmdLine(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData, int argc, char **argv)
{
    int ret = -1;

    while (*argv) {
        if (!strcmp(*argv, "-path")) {
            argv++;
            if (*argv) {
                ret = 0;
                if (strlen(*argv) >= MAX_FILE_PATH_LEN) {
                    aloge("fatal error! file path[%s] too long:!", *argv);
                }

                strncpy(pDemux2VdecSoft2VoData->mCmdLinePara.mConfigFilePath, *argv,
                        MAX_FILE_PATH_LEN - 1);
                pDemux2VdecSoft2VoData->mCmdLinePara.mConfigFilePath[MAX_FILE_PATH_LEN - 1] = '\0';
            }
        } else if (!strcmp(*argv, "-h")) {
            printf(
                "CmdLine param:\n"
                "\t-path /home/sample_demux2vdecsoft2vo.conf\n");
            break;
        } else if (*argv) {
            argv++;
        }
    }

    return ret;
}

static ERRORTYPE loadConfigPara(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData,
                                const char *conf_path)
{
    int ret;
    char *ptr;
    CONFPARSER_S mConf;

    strcpy(pDemux2VdecSoft2VoData->mConfigPara.srcFile, "/mnt/extsd/test.mp4");
    pDemux2VdecSoft2VoData->mConfigPara.seekTime = 0;
    pDemux2VdecSoft2VoData->mConfigPara.mMaxVdecOutputWidth = 1920;
    pDemux2VdecSoft2VoData->mConfigPara.mMaxVdecOutputHeight = 1080;
    pDemux2VdecSoft2VoData->mConfigPara.mInitRotation = 0;
    pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat =
        MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;  // MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420
    pDemux2VdecSoft2VoData->mConfigPara.mTestDuration = 0;
    pDemux2VdecSoft2VoData->mConfigPara.mDisplayX = 0;
    pDemux2VdecSoft2VoData->mConfigPara.mDisplayY = 0;
    pDemux2VdecSoft2VoData->mConfigPara.mDisplayWidth = 480;
    pDemux2VdecSoft2VoData->mConfigPara.mDisplayHeight = 640;

    if (conf_path != NULL) {
        ret = createConfParser(conf_path, &mConf);
        if (ret < 0) {
            aloge("load conf fail");
            return FAILURE;
        }

        ptr = (char *)GetConfParaString(&mConf, DMX2VDECSOFT2VO_CFG_SRC_FILE_STR, NULL);
        strcpy(pDemux2VdecSoft2VoData->mConfigPara.srcFile, ptr);

        pDemux2VdecSoft2VoData->mConfigPara.seekTime =
            GetConfParaInt(&mConf, DMX2VDECSOFT2VO_CFG_SEEK_POSITION, 0);
        pDemux2VdecSoft2VoData->mConfigPara.mTestDuration =
            GetConfParaInt(&mConf, DMX2VDECSOFT2VO_CFG_TEST_DURATION, 0);
        ptr = (char *)GetConfParaString(&mConf, DMX2VDECSOFT2VO_CFG_VDECSOFT_PIXEL_FORMAT, NULL);
        if (!strcmp(ptr, "yu12")) {
            pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat =
                MM_PIXEL_FORMAT_YUV_PLANAR_420;
        } else if (!strcmp(ptr, "nv12")) {
            pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat =
                MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
        } else if (!strcmp(ptr, "nv21")) {
            pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat =
                MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        } else {
            aloge("fatal error! unknown pixel format:%s", ptr);
            pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat =
                MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        }
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayX =
            GetConfParaInt(&mConf, DMX2VDECSOFT2VO_CFG_DISPLAY_X, 0);
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayY =
            GetConfParaInt(&mConf, DMX2VDECSOFT2VO_CFG_DISPLAY_Y, 0);
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayWidth =
            GetConfParaInt(&mConf, DMX2VDECSOFT2VO_CFG_DISPLAY_WIDTH, 0);
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayHeight =
            GetConfParaInt(&mConf, DMX2VDEC2SOFTVO_CFG_DISPLAY_HEIGHT, 0);
        pDemux2VdecSoft2VoData->mConfigPara.nVoChnFrameRate =
            GetConfParaInt(&mConf, DMX2VDEC2SOFTVO_CFG_VOCHN_FRAMERATE, 0);

        alogd("src_file:%s, seek_time:%d, test_time=%d",
              pDemux2VdecSoft2VoData->mConfigPara.srcFile,
              pDemux2VdecSoft2VoData->mConfigPara.seekTime,
              pDemux2VdecSoft2VoData->mConfigPara.mTestDuration);

        destroyConfParser(&mConf);
    }
    return SUCCESS;
}

static ERRORTYPE MPPCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event,
                                    void *pEventData)
{
    SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData = (SAMPLE_DEMUX2VDECSOFT2VO_S *)cookie;

    if (pChn->mModId == MOD_ID_DEMUX) {
        switch (event) {
        case MPP_EVENT_NOTIFY_EOF:
            alogd("demux to end of file");
            cdx_sem_up(&pDemux2VdecSoft2VoData->mSemExit);
            break;

        default:
            // aloge("mModId=%d, event=%d", pChn->mModId, event);
            break;
        }
    } else if (pChn->mModId == MOD_ID_VDECSOFT) {
        switch (event) {
        case MPP_EVENT_NOTIFY_EOF:
            alogd("vdec to the end of file");
            // cdx_sem_up(&pDemux2VdecSoft2VoData->mSemExit);
            break;

        default:
            // aloge("mModId=%d, event=%d", pChn->mModId, event);
            break;
        }
    } else if (pChn->mModId == MOD_ID_VOU) {
        switch (event) {
        case MPP_EVENT_NOTIFY_EOF:
            alogd("vo to the end of file");
            // cdx_sem_up(&pDemux2VdecSoft2VoData->mSemExit);
            break;

        case MPP_EVENT_RENDERING_START:
            alogd("vo start to rendering");
            break;

        default:
            // aloge("mModId=%d, event=%d", pChn->mModId, event);
            break;
        }
    }

    return SUCCESS;
}

static ERRORTYPE createClockChn(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;
    BOOL bSuccessFlag = FALSE;

    pDemux2VdecSoft2VoData->mClockChn = 0;
    while (pDemux2VdecSoft2VoData->mClockChn < CLOCK_MAX_CHN_NUM) {
        ret = AW_MPI_CLOCK_CreateChn(pDemux2VdecSoft2VoData->mClockChn,
                                     &pDemux2VdecSoft2VoData->mClockChnAttr);
        if (SUCCESS == ret) {
            bSuccessFlag = TRUE;
            alogd("create clock channel[%d] success!", pDemux2VdecSoft2VoData->mClockChn);
            break;
        } else if (ERR_CLOCK_EXIST == ret) {
            alogd("clock channel[%d] is exist, find next!", pDemux2VdecSoft2VoData->mClockChn);
            pDemux2VdecSoft2VoData->mClockChn++;
        } else {
            alogd("create clock channel[%d] ret[0x%x]!", pDemux2VdecSoft2VoData->mClockChn, ret);
            break;
        }
    }

    if (FALSE == bSuccessFlag) {
        pDemux2VdecSoft2VoData->mClockChn = MM_INVALID_CHN;
        aloge("fatal error! create clock channel fail!");
        return FAILURE;
    } else {
        return SUCCESS;
    }
}

static ERRORTYPE configDmxChnAttr(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    // pDemux2VdecSoft2VoData->mDmxChnAttr.mStreamType = STREAMTYPE_LOCALFILE;
    pDemux2VdecSoft2VoData->mDmxChnAttr.mSourceType = SOURCETYPE_FD;
    pDemux2VdecSoft2VoData->mDmxChnAttr.mSourceUrl = NULL;
    pDemux2VdecSoft2VoData->mDmxChnAttr.mFd = pDemux2VdecSoft2VoData->srcFd;
    pDemux2VdecSoft2VoData->mDmxChnAttr.mDemuxDisableTrack = pDemux2VdecSoft2VoData->mTrackDisFlag =
        DEMUX_DISABLE_SUBTITLE_TRACK | DEMUX_DISABLE_AUDIO_TRACK;

    return SUCCESS;
}

static ERRORTYPE createDemuxChn(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;
    BOOL nSuccessFlag = FALSE;

    configDmxChnAttr(pDemux2VdecSoft2VoData);

    pDemux2VdecSoft2VoData->mDmxChn = 0;
    while (pDemux2VdecSoft2VoData->mDmxChn < DEMUX_MAX_CHN_NUM) {
        ret = AW_MPI_DEMUX_CreateChn(pDemux2VdecSoft2VoData->mDmxChn,
                                     &pDemux2VdecSoft2VoData->mDmxChnAttr);
        if (SUCCESS == ret) {
            nSuccessFlag = TRUE;
            alogd("create demux channel[%d] success!", pDemux2VdecSoft2VoData->mDmxChn);
            break;
        } else if (ERR_DEMUX_EXIST == ret) {
            alogd("demux channel[%d] is exist, find next!", pDemux2VdecSoft2VoData->mDmxChn);
            pDemux2VdecSoft2VoData->mDmxChn++;
        } else {
            alogd("create demux channel[%d] ret[0x%x]!", pDemux2VdecSoft2VoData->mDmxChn, ret);
            break;
        }
    }

    if (FALSE == nSuccessFlag) {
        pDemux2VdecSoft2VoData->mDmxChn = MM_INVALID_CHN;
        aloge("fatal error! create demux channel fail!");
        return FAILURE;
    } else {
        MPPCallbackInfo cbInfo;
        cbInfo.cookie = (void *)pDemux2VdecSoft2VoData;
        cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
        AW_MPI_DEMUX_RegisterCallback(pDemux2VdecSoft2VoData->mDmxChn, &cbInfo);
        return SUCCESS;
    }
}

static ERRORTYPE ConfigVdecSoftChnAttr(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData,
                                       DEMUX_VIDEO_STREAM_INFO_S *pStreamInfo)
{
    memset(&pDemux2VdecSoft2VoData->mVdecChnAttr, 0, sizeof(VDECSOFT_CHN_ATTR_S));
    pDemux2VdecSoft2VoData->mVdecChnAttr.mType = pStreamInfo->mCodecType;
    pDemux2VdecSoft2VoData->mVdecChnAttr.mOutputPixelFormat =
        pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat;
    // 使用内存池缓存图片，需占用一定空间
    pDemux2VdecSoft2VoData->mVdecChnAttr.useBufferPoll = TRUE;

    return SUCCESS;
}

static ERRORTYPE createVdecSoftChn(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;
    BOOL nSuccessFlag = FALSE;

    if ((pDemux2VdecSoft2VoData->mDemuxMediaInfo.mVideoNum > 0) &&
        !(pDemux2VdecSoft2VoData->mDmxChnAttr.mDemuxDisableTrack & DEMUX_DISABLE_VIDEO_TRACK)) {
        ConfigVdecSoftChnAttr(
            pDemux2VdecSoft2VoData,
            &pDemux2VdecSoft2VoData->mDemuxMediaInfo
                 .mVideoStreamInfo[pDemux2VdecSoft2VoData->mDemuxMediaInfo.mVideoIndex]);
        pDemux2VdecSoft2VoData->mVdecSoftChn = 0;
        while (pDemux2VdecSoft2VoData->mVdecSoftChn < VDECSOFT_MAX_CHN_NUM) {
            ret = AW_MPI_VDECSOFT_CreateChn(pDemux2VdecSoft2VoData->mVdecSoftChn,
                                            &pDemux2VdecSoft2VoData->mVdecChnAttr);
            if (SUCCESS == ret) {
                nSuccessFlag = TRUE;
                alogd("create soft vdec channel[%d] success!",
                      pDemux2VdecSoft2VoData->mVdecSoftChn);
                break;
            } else if (ERR_VDEC_EXIST == ret) {
                alogd("soft vdec channel[%d] is exist, find next!",
                      pDemux2VdecSoft2VoData->mVdecSoftChn);
                pDemux2VdecSoft2VoData->mVdecSoftChn++;
            } else {
                alogd("soft create vdec channel[%d] ret[0x%x]!",
                      pDemux2VdecSoft2VoData->mVdecSoftChn, ret);
                break;
            }
        }

        if (FALSE == nSuccessFlag) {
            pDemux2VdecSoft2VoData->mVdecSoftChn = MM_INVALID_CHN;
            aloge("fatal error! create soft vdec channel fail!");
            return FAILURE;
        } else {
            alogd("add call back");
            MPPCallbackInfo cbInfo;
            cbInfo.cookie = (void *)pDemux2VdecSoft2VoData;
            cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
            AW_MPI_VDECSOFT_RegisterCallback(pDemux2VdecSoft2VoData->mVdecSoftChn, &cbInfo);
            return SUCCESS;
        }
    } else {
        return FAILURE;
    }
}

static ERRORTYPE createVoChn(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;
    BOOL nSuccessFlag = FALSE;

    pDemux2VdecSoft2VoData->mVoDev = 0;
    pDemux2VdecSoft2VoData->mUILayer = HLAY(2, 0);

    AW_MPI_VO_Enable(pDemux2VdecSoft2VoData->mVoDev);
    AW_MPI_VO_AddOutsideVideoLayer(pDemux2VdecSoft2VoData->mUILayer);
    AW_MPI_VO_CloseVideoLayer(pDemux2VdecSoft2VoData->mUILayer);  // close ui layer.
    VO_PUB_ATTR_S spPubAttr;
    AW_MPI_VO_GetPubAttr(pDemux2VdecSoft2VoData->mVoDev, &spPubAttr);
    spPubAttr.enIntfType = VO_INTF_LCD;
    spPubAttr.enIntfSync = VO_OUTPUT_NTSC;
    AW_MPI_VO_SetPubAttr(pDemux2VdecSoft2VoData->mVoDev, &spPubAttr);

    // enable vo layer
    int hlay0 = 0;
    while (hlay0 < VO_MAX_LAYER_NUM) {
        if (SUCCESS == AW_MPI_VO_EnableVideoLayer(hlay0)) {
            break;
        }
        hlay0++;
    }

    if (hlay0 >= VO_MAX_LAYER_NUM) {
        aloge("fatal error! enable video layer fail!");
        pDemux2VdecSoft2VoData->mVoLayer = MM_INVALID_DEV;
        AW_MPI_VO_RemoveOutsideVideoLayer(pDemux2VdecSoft2VoData->mUILayer);
        AW_MPI_VO_Disable(pDemux2VdecSoft2VoData->mVoDev);
        return FAILURE;
    }

    pDemux2VdecSoft2VoData->mVoLayer = hlay0;
    AW_MPI_VO_GetVideoLayerAttr(pDemux2VdecSoft2VoData->mVoLayer,
                                &pDemux2VdecSoft2VoData->mVoLayerAttr);

    pDemux2VdecSoft2VoData->mVoLayerAttr.stDispRect.X =
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayX;
    pDemux2VdecSoft2VoData->mVoLayerAttr.stDispRect.Y =
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayY;
    pDemux2VdecSoft2VoData->mVoLayerAttr.stDispRect.Width =
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayWidth;
    pDemux2VdecSoft2VoData->mVoLayerAttr.stDispRect.Height =
        pDemux2VdecSoft2VoData->mConfigPara.mDisplayHeight;
    // pDemux2VdecSoft2VoData->mVoLayerAttr.enPixFormat =
    // pDemux2VdecSoft2VoData->mConfigPara.mUserSetPixelFormat;
    AW_MPI_VO_SetVideoLayerAttr(pDemux2VdecSoft2VoData->mVoLayer,
                                &pDemux2VdecSoft2VoData->mVoLayerAttr);

    pDemux2VdecSoft2VoData->mVoChn = 0;
    while (pDemux2VdecSoft2VoData->mVoChn < VO_MAX_CHN_NUM) {
        ret = AW_MPI_VO_CreateChn(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn);

        if (SUCCESS == ret) {
            nSuccessFlag = TRUE;
            alogd("create vo channel[%d] success!", pDemux2VdecSoft2VoData->mVoChn);
            break;
        } else if (ERR_VO_CHN_NOT_DISABLE == ret) {
            alogd("vo channel[%d] is exist, find next!", pDemux2VdecSoft2VoData->mVoChn);
            pDemux2VdecSoft2VoData->mVoChn++;
        } else {
            alogd("create vo channel[%d] ret[0x%x]!", pDemux2VdecSoft2VoData->mVoChn, ret);
            break;
        }
    }

    if (FALSE == nSuccessFlag) {
        pDemux2VdecSoft2VoData->mVoChn = MM_INVALID_CHN;
        aloge("fatal error! create vo channel fail!");
        return FAILURE;
    } else {
        MPPCallbackInfo cbInfo;
        cbInfo.cookie = (void *)pDemux2VdecSoft2VoData;
        cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
        AW_MPI_VO_RegisterCallback(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn,
                                   &cbInfo);
        AW_MPI_VO_SetChnDispBufNum(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn,
                                   2);
        AW_MPI_VO_SetChnFrameRate(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn,
                                  pDemux2VdecSoft2VoData->mConfigPara.nVoChnFrameRate);
        return SUCCESS;
    }
}

static ERRORTYPE prepare(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;
    DEMUX_MEDIA_INFO_S DemuxMediaInfo = {0};

    if (createDemuxChn(pDemux2VdecSoft2VoData) != SUCCESS) {
        aloge("create demux chn fail");
        return FAILURE;
    }

    alogd("prepare");
    if (AW_MPI_DEMUX_GetMediaInfo(pDemux2VdecSoft2VoData->mDmxChn, &DemuxMediaInfo) != SUCCESS) {
        aloge("fatal error! get media info fail!");
        return FAILURE;
    }

    if ((DemuxMediaInfo.mVideoNum > 0 && DemuxMediaInfo.mVideoIndex >= DemuxMediaInfo.mVideoNum) ||
        (DemuxMediaInfo.mAudioNum > 0 && DemuxMediaInfo.mAudioIndex >= DemuxMediaInfo.mAudioNum) ||
        (DemuxMediaInfo.mSubtitleNum > 0 &&
         DemuxMediaInfo.mSubtitleIndex >= DemuxMediaInfo.mSubtitleNum)) {
        alogd("fatal error, trackIndex wrong! [%d][%d],[%d][%d],[%d][%d]", DemuxMediaInfo.mVideoNum,
              DemuxMediaInfo.mVideoIndex, DemuxMediaInfo.mAudioNum, DemuxMediaInfo.mAudioIndex,
              DemuxMediaInfo.mSubtitleNum, DemuxMediaInfo.mSubtitleIndex);
        return FAILURE;
    }

    memcpy(&pDemux2VdecSoft2VoData->mDemuxMediaInfo, &DemuxMediaInfo, sizeof(DEMUX_MEDIA_INFO_S));

    pDemux2VdecSoft2VoData->mConfigPara.mMaxVdecOutputWidth =
        DemuxMediaInfo.mVideoStreamInfo[0].mWidth;
    pDemux2VdecSoft2VoData->mConfigPara.mMaxVdecOutputHeight =
        DemuxMediaInfo.mVideoStreamInfo[0].mHeight;

    if (DemuxMediaInfo.mVideoNum > 0) {
        ret = createVdecSoftChn(pDemux2VdecSoft2VoData);

        if (ret == SUCCESS) {
            alogd("bind demux & vdecsoft");
            MPP_CHN_S DmxChn = {MOD_ID_DEMUX, 0, pDemux2VdecSoft2VoData->mDmxChn};
            MPP_CHN_S VdecSoftChn = {MOD_ID_VDECSOFT, 0, pDemux2VdecSoft2VoData->mVdecSoftChn};
            AW_MPI_SYS_Bind(&DmxChn, &VdecSoftChn);
        } else {
            alogd("create vdec chn fail");
            return FAILURE;
        }

        ret = createVoChn(pDemux2VdecSoft2VoData);
        if (ret == SUCCESS) {
            alogd("bind vdecsoft & vo");
            MPP_CHN_S VdecSoftChn = {MOD_ID_VDECSOFT, 0, pDemux2VdecSoft2VoData->mVdecSoftChn};
            MPP_CHN_S VoChn = {MOD_ID_VOU, pDemux2VdecSoft2VoData->mVoLayer,
                               pDemux2VdecSoft2VoData->mVoChn};

            AW_MPI_SYS_Bind(&VdecSoftChn, &VoChn);
        } else {
            alogd("create vo chn fail");
            return FAILURE;
        }

        pDemux2VdecSoft2VoData->mClockChnAttr.nWaitMask |=
            1 << CLOCK_PORT_VIDEO;  // becareful this is too important!!!
        ret = createClockChn(pDemux2VdecSoft2VoData);
        if (ret == SUCCESS) {
            alogd("bind clock & demux");
            MPP_CHN_S ClockChn = {MOD_ID_CLOCK, 0, pDemux2VdecSoft2VoData->mClockChn};
            MPP_CHN_S DmxChn = {MOD_ID_DEMUX, 0, pDemux2VdecSoft2VoData->mDmxChn};
            MPP_CHN_S VoChn = {MOD_ID_VOU, pDemux2VdecSoft2VoData->mVoLayer,
                               pDemux2VdecSoft2VoData->mVoChn};

            AW_MPI_SYS_Bind(&ClockChn, &DmxChn);
            AW_MPI_SYS_Bind(&ClockChn, &VoChn);
        } else {
            alogd("create clock chn fail");
            return FAILURE;
        }

        return SUCCESS;
    } else {
        return FAILURE;
    }
}

static ERRORTYPE start(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;

    alogd("start stream");
    AW_MPI_CLOCK_Start(pDemux2VdecSoft2VoData->mClockChn);

    if (pDemux2VdecSoft2VoData->mVdecSoftChn >= 0) {
        AW_MPI_VDECSOFT_StartRecvStream(pDemux2VdecSoft2VoData->mVdecSoftChn);
    }

    if ((pDemux2VdecSoft2VoData->mVoLayer >= 0) && (pDemux2VdecSoft2VoData->mVoChn >= 0)) {
        AW_MPI_VO_StartChn(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn);
    }

    ret = AW_MPI_DEMUX_Start(pDemux2VdecSoft2VoData->mDmxChn);

    return ret;
}

static ERRORTYPE pauseTranse(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    if (pDemux2VdecSoft2VoData->mDmxChn >= 0) {
        AW_MPI_DEMUX_Pause(pDemux2VdecSoft2VoData->mDmxChn);
    }

    if (pDemux2VdecSoft2VoData->mVdecSoftChn >= 0) {
        // no doing
    }

    if (pDemux2VdecSoft2VoData->mClockChn >= 0) {
        AW_MPI_CLOCK_Pause(pDemux2VdecSoft2VoData->mClockChn);
    }

    if ((pDemux2VdecSoft2VoData->mVoLayer >= 0) && (pDemux2VdecSoft2VoData->mVoChn >= 0)) {
        AW_MPI_VO_PauseChn(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn);
    }

    return SUCCESS;
}

static ERRORTYPE stop(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;

    // vo stop must before vdec stop (when vo stop, will return buffer to vdec, just all buffer
    // sync)
    if ((pDemux2VdecSoft2VoData->mVoLayer >= 0) && (pDemux2VdecSoft2VoData->mVoChn >= 0)) {
        AW_MPI_VO_StopChn(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn);
        alogd("stop vo chn");
        usleep(20 * 1000);
    }

    if (pDemux2VdecSoft2VoData->mVdecSoftChn >= 0) {
        AW_MPI_VDECSOFT_StopRecvStream(pDemux2VdecSoft2VoData->mVdecSoftChn);
        alogd("stop vdecsofr chn");
        usleep(20 * 1000);
    }

    ret = AW_MPI_DEMUX_Stop(pDemux2VdecSoft2VoData->mDmxChn);
    alogd("stop demux chn");
    usleep(20 * 1000);

    AW_MPI_CLOCK_Stop(pDemux2VdecSoft2VoData->mClockChn);
    return ret;
}

static ERRORTYPE seekto(SAMPLE_DEMUX2VDECSOFT2VO_S *pDemux2VdecSoft2VoData)
{
    ERRORTYPE ret;

    alogd("seek to");
    ret = AW_MPI_DEMUX_Seek(pDemux2VdecSoft2VoData->mDmxChn,
                            pDemux2VdecSoft2VoData->mConfigPara.seekTime);

    if (pDemux2VdecSoft2VoData->mVdecSoftChn >= 0) {
        // no doing
    }
    if ((pDemux2VdecSoft2VoData->mVoLayer >= 0) && (pDemux2VdecSoft2VoData->mVoChn >= 0)) {
        AW_MPI_VO_SetStreamEof(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn, 0);
    }

    if (pDemux2VdecSoft2VoData->mVdecSoftChn >= 0) {
        // no doing
    }
    if ((pDemux2VdecSoft2VoData->mVoLayer >= 0) && (pDemux2VdecSoft2VoData->mVoChn >= 0)) {
        AW_MPI_VO_Seek(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn);
    }

    return ret;
}

static void handle_exit(int signo)
{
    alogd("user want to exit!");
    if (NULL != pDemux2VdecSoft2VoData) {
        cdx_sem_up(&pDemux2VdecSoft2VoData->mSemExit);
    }
}

int main(int argc, char **argv)
{
    int result = -1;
    int ret = 0;

    if (InitDemux2Vdecsoft2VoData() != SUCCESS) {
        return -1;
    }

    cdx_sem_init(&pDemux2VdecSoft2VoData->mSemExit, 0);
    char *pConfFilePath = NULL;
    if (argc > 1) {
        if (parseCmdLine(pDemux2VdecSoft2VoData, argc, argv) != 0) {
            goto err_out_0;
        }
        pConfFilePath = pDemux2VdecSoft2VoData->mCmdLinePara.mConfigFilePath;
    } else {
        pConfFilePath = NULL;
    }

    if (loadConfigPara(pDemux2VdecSoft2VoData, pConfFilePath) != SUCCESS) {
        aloge("no config file or parse conf file fail");
        goto err_out_0;
    }

    /* register process function for SIGINT, to exit program. */
    if (signal(SIGINT, handle_exit) == SIG_ERR) aloge("can't catch SIGSEGV");

    pDemux2VdecSoft2VoData->srcFd = open(pDemux2VdecSoft2VoData->mConfigPara.srcFile, O_RDONLY);
    if (pDemux2VdecSoft2VoData->srcFd < 0) {
        aloge("ERROR: cannot open video src file");
        goto err_out_0;
    }

    pDemux2VdecSoft2VoData->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pDemux2VdecSoft2VoData->mSysConf);
    AW_MPI_SYS_Init();

    if (prepare(pDemux2VdecSoft2VoData) != SUCCESS) {
        aloge("prepare failed");
        goto err_out_1;
    }

    if (pDemux2VdecSoft2VoData->mConfigPara.seekTime > 0) {
        seekto(pDemux2VdecSoft2VoData);
    }

    if (start(pDemux2VdecSoft2VoData) != SUCCESS) {
        aloge("start play fail");
        goto err_out_2;
    }

    if (pDemux2VdecSoft2VoData->mConfigPara.mTestDuration > 0) {
        cdx_sem_down_timedwait(&pDemux2VdecSoft2VoData->mSemExit,
                               pDemux2VdecSoft2VoData->mConfigPara.mTestDuration * 1000);
    } else {
        cdx_sem_down(&pDemux2VdecSoft2VoData->mSemExit);
    }
    usleep(200 * 1000);
    pDemux2VdecSoft2VoData->mOverFlag = TRUE;

    if (stop(pDemux2VdecSoft2VoData) != SUCCESS) {
        alogw("stop fail");
    }
    result = 0;

err_out_2:
    // vo stop/destroy must before vdec stop (when vo destroy, will return buffer to vdec(2 frames),
    // just all buffer sync)
    alogd("destroy");
    if (pDemux2VdecSoft2VoData->mVoLayer >= 0) {
        if (pDemux2VdecSoft2VoData->mVoChn >= 0) {
            AW_MPI_VO_DestroyChn(pDemux2VdecSoft2VoData->mVoLayer, pDemux2VdecSoft2VoData->mVoChn);
            pDemux2VdecSoft2VoData->mVoChn = MM_INVALID_CHN;
        }

        AW_MPI_VO_DisableVideoLayer(pDemux2VdecSoft2VoData->mVoLayer);
        // wait hwdisplay kernel driver processing frame buffer, must guarantee this! Then vdec can
        // free frame buffer.
        usleep(50 * 1000);
        pDemux2VdecSoft2VoData->mVoLayer = MM_INVALID_CHN;
        AW_MPI_VO_RemoveOutsideVideoLayer(pDemux2VdecSoft2VoData->mUILayer);
        AW_MPI_VO_Disable(pDemux2VdecSoft2VoData->mVoDev);
        pDemux2VdecSoft2VoData->mVoDev = MM_INVALID_DEV;
    }
    if (pDemux2VdecSoft2VoData->mVdecSoftChn >= 0) {
        int ret = AW_MPI_VDECSOFT_DestroyChn(pDemux2VdecSoft2VoData->mVdecSoftChn);
        alogd("ret = %d", ret);
    }
    if (pDemux2VdecSoft2VoData->mDmxChn >= 0) {
        AW_MPI_DEMUX_DestroyChn(pDemux2VdecSoft2VoData->mDmxChn);
    }
    if (pDemux2VdecSoft2VoData->mClockChn >= 0) {
        AW_MPI_CLOCK_DestroyChn(pDemux2VdecSoft2VoData->mClockChn);
    }
err_out_1:
    // exit mpp system
    AW_MPI_SYS_Exit();

    close(pDemux2VdecSoft2VoData->srcFd);
err_out_0:
    cdx_sem_deinit(&pDemux2VdecSoft2VoData->mSemExit);
    free(pDemux2VdecSoft2VoData);
    pDemux2VdecSoft2VoData = NULL;

    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    return result;
}
