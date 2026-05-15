
#define LOG_TAG "SampleDemux2VdecSoftSaveFrame"

#include "sample_demux2vdecsoft_saveFrame.h"

#include <ClockCompPortIndex.h>
#include <errno.h>
#include <fcntl.h>
#include <file_common.h>
#include <mpi_clock.h>
#include <mpi_demux.h>
#include <mpi_vdecsoft.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "mm_comm_clock.h"
#include "plat_log.h"
#include "sample_demux2vdecsoft_saveFrame_config.h"

static SampleDemux2VdecSoftSaveFrameContext gSampleDemux2VdecSoftSaveFrameContext;

static ERRORTYPE SampleDemux2VdecSoftSaveFrameContext_Init(
    SampleDemux2VdecSoftSaveFrameContext *pContext)
{
    memset(pContext, 0, sizeof(SampleDemux2VdecSoftSaveFrameContext));
    pContext->mDmxChn = MM_INVALID_CHN;
    pContext->mVdecSoftChn = MM_INVALID_CHN;
    pContext->mClockChn = MM_INVALID_CHN;
    return SUCCESS;
}

static ERRORTYPE SampleDemux2VdecSoftSaveFrameContext_Destroy(
    SampleDemux2VdecSoftSaveFrameContext *pContext)
{
    if (pContext->mDmxChn != MM_INVALID_CHN) {
        aloge("fatal error! dmxChn[%d] is not destruct", pContext->mDmxChn);
    }
    if (pContext->mVdecSoftChn != MM_INVALID_CHN) {
        aloge("fatal error! vdecChn[%d] is not destruct", pContext->mVdecSoftChn);
    }
    if (pContext->mClockChn != MM_INVALID_CHN) {
        aloge("fatal error! clockChn[%d] is not destruct", pContext->mClockChn);
    }
    return SUCCESS;
}

static int ParseCmdLine(int argc, char *argv[],
                        SampleDemux2VdecSoftSaveFrameCmdLineParam *pCmdLinePara)
{
    alogd("sample_demux2vdecsoft_saveFrame path:[%s], arg number is [%d]", argv[0], argc);
    int ret = 0;
    int i = 1;
    memset(pCmdLinePara, 0, sizeof(SampleDemux2VdecSoftSaveFrameCmdLineParam));
    while (i < argc) {
        if (!strcmp(argv[i], "-path")) {
            if (++i >= argc) {
                aloge("fatal error! use -h to learn how to set parameter!!!");
                ret = -1;
                break;
            }
            if (strlen(argv[i]) >= MAX_FILE_PATH_SIZE) {
                aloge("fatal error! file path[%s] too long: [%d]>=[%d]!", argv[i], strlen(argv[i]),
                      MAX_FILE_PATH_SIZE);
            }
            strncpy(pCmdLinePara->mConfigFilePath, argv[i], MAX_FILE_PATH_SIZE - 1);
            pCmdLinePara->mConfigFilePath[MAX_FILE_PATH_SIZE - 1] = '\0';
        } else if (!strcmp(argv[i], "-h")) {
            printf(
                "CmdLine param example:\n"
                "\t ./sample_demux2vdecsoft_saveFrame -path "
                "/mnt/extsd/sample_demux2vdecsoft_saveFrame.conf\n");
            ret = 1;
            break;
        } else {
            alogd("ignore invalid CmdLine param:[%s], type -h to get how to set parameter!",
                  argv[i]);
        }
        i++;
    }
    return ret;
}

static ERRORTYPE LoadSampleDemux2VdecSoftSaveFrameConfig(
    SampleDemux2VdecSoftSaveFrameConfig *pConfig, const char *pConfPath)
{
    int ret;
    char *ptr;
    if (NULL == pConfPath || 0 == strlen(pConfPath)) {
        alogd("user don't set config file. use default test parameter!");
        strcpy(pConfig->mSrcFile, "/mnt/extsd/h264.mp4");
        pConfig->mSeekTime = 0;
        pConfig->mSaveNum = 1;
        strcpy(pConfig->mDstDir, "/mnt/extsd");
        return SUCCESS;
    }
    CONFPARSER_S stConfParser;
    ret = createConfParser(pConfPath, &stConfParser);
    if (ret < 0) {
        aloge("load conf fail");
        return FAILURE;
    }
    memset(pConfig, 0, sizeof(SampleDemux2VdecSoftSaveFrameConfig));
    char *pSrcFilePath =
        (char *)GetConfParaString(&stConfParser, SAMPLE_DMX2VDECSOFT_SAVEFRAME_KEY_SRC_FILE, NULL);
    strcpy(pConfig->mSrcFile, pSrcFilePath);
    pConfig->mSeekTime =
        GetConfParaInt(&stConfParser, SAMPLE_DMX2VDECSOFT_SAVEFRAME_KEY_SEEK_POSITION, 0);
    pConfig->mSaveNum =
        GetConfParaInt(&stConfParser, SAMPLE_DMX2VDECSOFT_SAVEFRAME_KEY_SAVE_NUM, 0);
    char *pDstDirPath =
        (char *)GetConfParaString(&stConfParser, SAMPLE_DMX2VDECSOFT_SAVEFRAME_KEY_DST_DIR, NULL);
    strcpy(pConfig->mDstDir, pDstDirPath);
    alogd("pConfig: srcFile[%s], seekTime[%d]ms, saveNum[%d], dstDir[%s]", pConfig->mSrcFile,
          pConfig->mSeekTime, pConfig->mSaveNum, pConfig->mDstDir);
    destroyConfParser(&stConfParser);
    return SUCCESS;
}

static ERRORTYPE SampleDemux2VdecSoftSaveFrame_MPPCallback(void *cookie, MPP_CHN_S *pChn,
                                                           MPP_EVENT_TYPE event, void *pEventData)
{
    SampleDemux2VdecSoftSaveFrameContext *pContext = (SampleDemux2VdecSoftSaveFrameContext *)cookie;

    if (pChn->mModId == MOD_ID_DEMUX) {
        switch (event) {
        case MPP_EVENT_NOTIFY_EOF: {
            alogd("demux to end of file");
            if (pContext->mVdecSoftChn >= 0) {
                alogd("set soft vdec streamEof");
            }
            pContext->mbEndFlag = TRUE;
            break;
        }
        default: {
            aloge("ignore demuxChn[%d] event[0x%x]", pChn->mChnId, event);
            break;
        }
        }
    } else if (pChn->mModId == MOD_ID_VDECSOFT) {
        switch (event) {
        case MPP_EVENT_NOTIFY_EOF: {
            alogd("soft vdec notify streamEof");
            pContext->mbEndFlag = TRUE;
            break;
        }
        default: {
            aloge("ignore vdecChn[%d] event[0x%x]", pChn->mChnId, event);
            break;
        }
        }
    } else if (pChn->mModId == MOD_ID_CLOCK) {
        alogd("ignore clockChn[%d] event[0x%x]", pChn->mChnId, event);
    } else {
        aloge("fatal error! mod[0x%x]?", pChn->mModId);
    }
    return SUCCESS;
}

static void SampleDemux2VdecSoftSaveFrame_HandleExit(int signo)
{
    alogd("user want to exit!");
    gSampleDemux2VdecSoftSaveFrameContext.mbUserExitFlag = TRUE;
}

ERRORTYPE
SampleDemux2VdecSoftSaveFrame_makeFrameName(char *pFrameName, int nFrameNameSize, int nNum,
                                            VDECSOFT_FRAME_INFO_S *pFrameInfo)
{
    char *pStrPixelFormat;
    switch (pFrameInfo->VFrame.mPixelFormat) {
    case MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420: {
        pStrPixelFormat = "nv21";
        break;
    }
    case MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420: {
        pStrPixelFormat = "nv12";
        break;
    }
    case MM_PIXEL_FORMAT_YVU_PLANAR_420: {
        pStrPixelFormat = "yv12";
        break;
    }
    case MM_PIXEL_FORMAT_YUV_PLANAR_420: {
        pStrPixelFormat = "yu12";
        break;
    }
    default: {
        pStrPixelFormat = "unknown";
        break;
    }
    }
    snprintf(pFrameName, nFrameNameSize, "frame[%dx%d][%02d].%s", pFrameInfo->VFrame.mWidth,
             pFrameInfo->VFrame.mHeight, nNum, pStrPixelFormat);
    return SUCCESS;
}

static ERRORTYPE SampleDemux2VdecSoftSaveFrame_SaveVdecOutFrame(VDECSOFT_FRAME_INFO_S *pFrameInfo,
                                                                char *pDstFilePath)
{
    FILE *mFpDstFile = fopen(pDstFilePath, "ab");
    if (mFpDstFile != NULL) {
        if (pFrameInfo->VFrame.mPixelFormat == MM_PIXEL_FORMAT_YUV_PLANAR_420) {
            uint8_t *y_plane = (uint8_t *)(uintptr_t)pFrameInfo->VFrame.mpVirAddr[0];
            uint8_t *u_plane = (uint8_t *)(uintptr_t)pFrameInfo->VFrame.mpVirAddr[1];
            uint8_t *v_plane = (uint8_t *)(uintptr_t)pFrameInfo->VFrame.mpVirAddr[2];
            const int width = pFrameInfo->VFrame.mWidth;
            const int height = pFrameInfo->VFrame.mHeight;
            const int y_stride = pFrameInfo->VFrame.mStride[0];
            const int u_stride = pFrameInfo->VFrame.mStride[1];
            const int v_stride = pFrameInfo->VFrame.mStride[2];

            for (int i = 0; i < height; i++) {
                fwrite(y_plane, 1, width, mFpDstFile);
                y_plane += y_stride;
            }

            for (int i = 0; i < height / 2; i++) {
                fwrite(u_plane, 1, width / 2, mFpDstFile);
                u_plane += u_stride;
            }

            for (int i = 0; i < height / 2; i++) {
                fwrite(v_plane, 1, width / 2, mFpDstFile);
                v_plane += v_stride;
            }

        } else if (pFrameInfo->VFrame.mPixelFormat == MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
            uint8_t *y_data = (uint8_t *)pFrameInfo->VFrame.mpVirAddr[0];
            uint8_t *uv_data = (uint8_t *)pFrameInfo->VFrame.mpVirAddr[1];
            int y_stride = pFrameInfo->VFrame.mStride[0];
            int uv_stride = pFrameInfo->VFrame.mStride[1];
            int width = pFrameInfo->VFrame.mWidth;
            int height = pFrameInfo->VFrame.mHeight;

            for (int i = 0; i < height; i++) {
                fwrite(y_data, 1, width, mFpDstFile);
                y_data += y_stride;
            }

            for (int i = 0; i < height / 2; i++) {
                fwrite(uv_data, 1, width, mFpDstFile);
                uv_data += uv_stride;
            }
        }
        fclose(mFpDstFile);
        alogd("store frame in file[%s]", pDstFilePath);
    } else {
        aloge("fatal error! open file[%s] fail.", pDstFilePath);
    }
    return SUCCESS;
}

int main(int argc, char *argv[])
{
    ERRORTYPE result = SUCCESS;
    BOOL bSuccessFlag;
    SampleDemux2VdecSoftSaveFrameContext *pContext = &gSampleDemux2VdecSoftSaveFrameContext;
    if (SampleDemux2VdecSoftSaveFrameContext_Init(pContext) != SUCCESS) {
        return FAILURE;
    }

    if (ParseCmdLine(argc, argv, &pContext->mCmdLinePara) != 0) {
        result = FAILURE;
        goto err_out_0;
    }

    if (LoadSampleDemux2VdecSoftSaveFrameConfig(
            &pContext->mConfigPara, pContext->mCmdLinePara.mConfigFilePath) != SUCCESS) {
        aloge("no config file or parse conf file fail");
        result = FAILURE;
        goto err_out_0;
    }

    // check folder existence, create folder if necessary
    if (SUCCESS != CreateFolder(pContext->mConfigPara.mDstDir)) {
        result = FAILURE;
        goto err_out_0;
    }
    /* register process function for SIGINT, to exit program. */
    if (signal(SIGINT, SampleDemux2VdecSoftSaveFrame_HandleExit) == SIG_ERR) {
        aloge("fatal error! can't catch SIGSEGV");
    }

    pContext->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->mSysConf);
    AW_MPI_SYS_Init();

    ERRORTYPE ret;
    // create mpi_demux.
    int fd = open(pContext->mConfigPara.mSrcFile, O_RDONLY);
    if (fd < 0) {
        aloge("Failed to open file %s(%s)", pContext->mConfigPara.mSrcFile, strerror(errno));
        result = FAILURE;
        goto err_out_1;
    }
    memset(&pContext->mDmxChnAttr, 0, sizeof(DEMUX_CHN_ATTR_S));
    // pContext->mDmxChnAttr.mStreamType = STREAMTYPE_LOCALFILE;
    pContext->mDmxChnAttr.mSourceType = SOURCETYPE_FD;
    pContext->mDmxChnAttr.mSourceUrl = NULL;
    pContext->mDmxChnAttr.mFd = fd;
    pContext->mDmxChnAttr.mDemuxDisableTrack =
        DEMUX_DISABLE_AUDIO_TRACK | DEMUX_DISABLE_SUBTITLE_TRACK;

    bSuccessFlag = FALSE;
    pContext->mDmxChn = 0;
    while (pContext->mDmxChn < DEMUX_MAX_CHN_NUM) {
        ret = AW_MPI_DEMUX_CreateChn(pContext->mDmxChn, &pContext->mDmxChnAttr);
        if (SUCCESS == ret) {
            bSuccessFlag = TRUE;
            alogd("create demux channel[%d] success!", pContext->mDmxChn);
            break;
        } else if (ERR_DEMUX_EXIST == ret) {
            alogd("demux channel[%d] is exist, try next!", pContext->mDmxChn);
            pContext->mDmxChn++;
        } else {
            alogd("create demux channel[%d] ret[0x%x]!", pContext->mDmxChn, ret);
            break;
        }
    }
    if (bSuccessFlag) {
        MPPCallbackInfo cbInfo;
        cbInfo.cookie = (void *)pContext;
        cbInfo.callback = (MPPCallbackFuncType)&SampleDemux2VdecSoftSaveFrame_MPPCallback;
        AW_MPI_DEMUX_RegisterCallback(pContext->mDmxChn, &cbInfo);
    } else {
        pContext->mDmxChn = MM_INVALID_CHN;
        aloge("fatal error! create demux channel fail!");
        result = FAILURE;
        goto err_out_2;
    }
    if (AW_MPI_DEMUX_GetMediaInfo(pContext->mDmxChn, &pContext->mDemuxMediaInfo) != SUCCESS) {
        aloge("fatal error! get media info fail!");
        result = FAILURE;
        goto err_out_3;
    }
    if (pContext->mDemuxMediaInfo.mVideoNum <= 0) {
        aloge("fatal error! videoNum[%d]<=0", pContext->mDemuxMediaInfo.mVideoNum);
        result = FAILURE;
        goto err_out_3;
    }

    // create mpi_vdec.
    memset(&pContext->mVdecSoftChnAttr, 0, sizeof(VDECSOFT_CHN_ATTR_S));
    pContext->mVdecSoftChnAttr.mType = pContext->mDemuxMediaInfo.mVideoStreamInfo[0].mCodecType;
    pContext->mVdecSoftChnAttr.mOutputPixelFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;  // yu12
    bSuccessFlag = FALSE;
    pContext->mVdecSoftChn = 0;
    while (pContext->mVdecSoftChn < VDECSOFT_MAX_CHN_NUM) {
        ret = AW_MPI_VDECSOFT_CreateChn(pContext->mVdecSoftChn, &pContext->mVdecSoftChnAttr);
        if (SUCCESS == ret) {
            bSuccessFlag = TRUE;
            alogd("create soft vdec channel[%d] success!", pContext->mVdecSoftChn);
            break;
        } else if (ERR_VDECSOFT_EXIST == ret) {
            alogd("soft vdec channel[%d] is exist, find next!", pContext->mVdecSoftChn);
            pContext->mVdecSoftChn++;
        } else {
            alogd("create soft vdec channel[%d] ret[0x%x]!", pContext->mVdecSoftChn, ret);
            break;
        }
    }
    if (bSuccessFlag) {
        MPPCallbackInfo cbInfo;
        cbInfo.cookie = (void *)pContext;
        cbInfo.callback = (MPPCallbackFuncType)&SampleDemux2VdecSoftSaveFrame_MPPCallback;
        AW_MPI_VDECSOFT_RegisterCallback(pContext->mVdecSoftChn, &cbInfo);
    } else {
        pContext->mVdecSoftChn = MM_INVALID_CHN;
        aloge("fatal error! create vdec channel fail!");
        result = FAILURE;
        goto err_out_3;
    }

    // create mpi_clock.
    memset(&pContext->mClockChnAttr, 0, sizeof(CLOCK_CHN_ATTR_S));
    pContext->mClockChnAttr.nWaitMask |= 1 << CLOCK_PORT_INDEX_VIDEO;
    bSuccessFlag = FALSE;
    pContext->mClockChn = 0;
    while (pContext->mClockChn < CLOCK_MAX_CHN_NUM) {
        ret = AW_MPI_CLOCK_CreateChn(pContext->mClockChn, &pContext->mClockChnAttr);
        if (SUCCESS == ret) {
            bSuccessFlag = TRUE;
            alogd("create clock channel[%d] success!", pContext->mClockChn);
            break;
        } else if (ERR_CLOCK_EXIST == ret) {
            alogd("clock channel[%d] is exist, find next!", pContext->mClockChn);
            pContext->mClockChn++;
        } else {
            alogd("create clock channel[%d] ret[0x%x]!", pContext->mClockChn, ret);
            break;
        }
    }

    if (bSuccessFlag) {
        MPPCallbackInfo cbInfo;
        cbInfo.cookie = (void *)pContext;
        cbInfo.callback = (MPPCallbackFuncType)&SampleDemux2VdecSoftSaveFrame_MPPCallback;
        AW_MPI_CLOCK_RegisterCallback(pContext->mClockChn, &cbInfo);
    } else {
        pContext->mClockChn = MM_INVALID_CHN;
        aloge("fatal error! create clock channel fail!");
        result = FAILURE;
        goto err_out_3;
    }

    // bind demux, vdec, clock.
    MPP_CHN_S DmxChn = {MOD_ID_DEMUX, 0, pContext->mDmxChn};
    MPP_CHN_S VdecSoftChn = {MOD_ID_VDECSOFT, 0, pContext->mVdecSoftChn};
    MPP_CHN_S ClockChn = {MOD_ID_CLOCK, 0, pContext->mClockChn};
    AW_MPI_SYS_Bind(&DmxChn, &VdecSoftChn);
    AW_MPI_SYS_Bind(&ClockChn, &DmxChn);

    // start to decode.
    if (pContext->mConfigPara.mSeekTime > 0) {
        ret = AW_MPI_DEMUX_Seek(pContext->mDmxChn, pContext->mConfigPara.mSeekTime);
        if (ret != SUCCESS) {
            aloge("fatal error! dmx seek to [%d]ms fail[0x%x]!", pContext->mConfigPara.mSeekTime,
                  ret);
        }
    }
    ret = AW_MPI_CLOCK_Start(pContext->mClockChn);
    if (ret != SUCCESS) {
        aloge("fatal error! clock start fail[0x%x]!", ret);
    }
    ret = AW_MPI_VDECSOFT_StartRecvStream(pContext->mVdecSoftChn);
    if (ret != SUCCESS) {
        aloge("fatal error! vdec start fail[0x%x]!", ret);
    }
    ret = AW_MPI_DEMUX_Start(pContext->mDmxChn);
    if (ret != SUCCESS) {
        aloge("fatal error! demux start fail[0x%x]!", ret);
    }

    // get decoded frame repeatedly util file end or user exit.
    int nSaveNum = 0;
    VDECSOFT_FRAME_INFO_S nFrameInfo;
    while (1) {
        ret = AW_MPI_VDECSOFT_GetImage(pContext->mVdecSoftChn, &nFrameInfo);
        if (SUCCESS == ret) {
#if 1
            if (nSaveNum < pContext->mConfigPara.mSaveNum) {
                char strDstFileName[128];
                char strDstFilePath[256];
                SampleDemux2VdecSoftSaveFrame_makeFrameName(strDstFileName, sizeof(strDstFileName),
                                                            nSaveNum, &nFrameInfo);
                snprintf(strDstFilePath, sizeof(strDstFilePath), "%s/%s",
                         pContext->mConfigPara.mDstDir, strDstFileName);
                SampleDemux2VdecSoftSaveFrame_SaveVdecOutFrame(&nFrameInfo, strDstFilePath);
                nSaveNum++;
            }
#else
            char strDstFileName[128];
            char strDstFilePath[256];
            SampleDemux2VdecSoftSaveFrame_makeFrameName(strDstFileName, sizeof(strDstFileName), 0,
                                                        &nFrameInfo);
            snprintf(strDstFilePath, sizeof(strDstFilePath), "%s/%s", pContext->mConfigPara.mDstDir,
                     strDstFileName);
            SampleDemux2VdecSoftSaveFrame_SaveVdecOutFrame(&nFrameInfo, strDstFilePath);
#endif
            ret = AW_MPI_VDECSOFT_ReleaseImage(pContext->mVdecSoftChn, &nFrameInfo);
            if (ret != SUCCESS) {
                aloge("fatal error! image get, but release fail[0x%x]", ret);
            }

            if (nSaveNum >= pContext->mConfigPara.mSaveNum) {
                usleep(20 * 1000);
                break;
            }
        } else if (ERR_VDECSOFT_NOBUF == ret) {
            if (pContext->mbEndFlag) {
                alogd("all frames are got, exit!");
                break;
            }
        } else {
            aloge("fatal error! ret[0x%x], exit!", ret);
            break;
        }
        if (pContext->mbUserExitFlag) {
            alogd("respond to user exit request!");
            break;
        }
    }

    // stop mpp components
    ret = AW_MPI_DEMUX_Stop(pContext->mDmxChn);
    if (ret != SUCCESS) {
        aloge("fatal error! demux stop fail[0x%x]!", ret);
    }

    usleep(20 * 1000);

    ret = AW_MPI_VDECSOFT_StopRecvStream(pContext->mVdecSoftChn);
    if (ret != SUCCESS) {
        aloge("fatal error! soft vdec stop fail[0x%x]!", ret);
    }

    usleep(20 * 1000);

    ret = AW_MPI_CLOCK_Stop(pContext->mClockChn);
    if (ret != SUCCESS) {
        aloge("fatal error! clock stop fail[0x%x]!", ret);
    }
err_out_3:
    usleep(20 * 1000);
    alogd("destroyChn");
    if (pContext->mVdecSoftChn >= 0) {
        ret = AW_MPI_VDECSOFT_DestroyChn(pContext->mVdecSoftChn);
        if (ret != SUCCESS) {
            aloge("fatal error! soft vdec destruct fail[0x%x]!", ret);
        }
        pContext->mVdecSoftChn = MM_INVALID_CHN;
    }

    if (pContext->mDmxChn >= 0) {
        ret = AW_MPI_DEMUX_DestroyChn(pContext->mDmxChn);
        if (ret != SUCCESS) {
            aloge("fatal error! demux destruct fail[0x%x]!", ret);
        }
        pContext->mDmxChn = MM_INVALID_CHN;
    }

    if (pContext->mClockChn >= 0) {
        ret = AW_MPI_CLOCK_DestroyChn(pContext->mClockChn);
        if (ret != SUCCESS) {
            aloge("fatal error! clock destruct fail[0x%x]!", ret);
        }
        pContext->mClockChn = MM_INVALID_CHN;
    }
err_out_2:
    close(pContext->mDmxChnAttr.mFd);
    pContext->mDmxChnAttr.mFd = -1;
err_out_1:
    // exit mpp system
    AW_MPI_SYS_Exit();
err_out_0:
    SampleDemux2VdecSoftSaveFrameContext_Destroy(&gSampleDemux2VdecSoftSaveFrameContext);
    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    return result;
}
