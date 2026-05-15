/******************************************************************************
  Copyright (C), 2001-2017, Allwinner Tech. Co., Ltd.
 ******************************************************************************
  File Name     : sample_pdet.c
  Version       : Initial Draft
  Author        : Allwinner BU3-PD2 Team
  Created       : 2017/1/5
  Last Modified :
  Description   : mpp component implement
  Function List :
  History       :
******************************************************************************/

#include <endian.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/prctl.h>

#include <utils/plat_log.h>
#include "media/mpi_sys.h"
#include "media/mm_comm_vi.h"
#include "media/mpi_vi.h"
#include "media/mpi_isp.h"
#include <utils/VIDEO_FRAME_INFO_S.h>
#include <mpi_videoformat_conversion.h>
#include <confparser.h>
#include <cdx_list.h>

#include "sample_pdet.h"
#include "sample_pdet_config.h"

SamplePDETContext *gpSamplePDETContext = NULL;

static unsigned int getSysTickMs()
{
    unsigned int ms = 0;
    struct timeval tv;
    gettimeofday(&tv,NULL);
    ms = tv.tv_sec*1000 + tv.tv_usec/1000;
    return ms;
}

static void handle_exit()
{
    alogd("user want to exit!");
    if(NULL != gpSamplePDETContext)
    {
        cdx_sem_up(&gpSamplePDETContext->mSemExit);
    }
}

static int ParseCmdLine(int argc, char **argv, SamplePDETCmdLineParam *pCmdLinePara)
{
    alogd("sample pdet path:[%s], arg number is [%d]", argv[0], argc);
    int ret = 0;
    int i=1;
    memset(pCmdLinePara, 0, sizeof(SamplePDETCmdLineParam));
    while(i < argc)
    {
        if(!strcmp(argv[i], "-path"))
        {
            if(++i >= argc)
            {
                aloge("fatal error! use -h to learn how to set parameter!!!");
                ret = -1;
                break;
            }
            if(strlen(argv[i]) >= MAX_FILE_PATH_SIZE)
            {
                aloge("fatal error! file path[%s] too long: [%d]>=[%d]!", argv[i], strlen(argv[i]), MAX_FILE_PATH_SIZE);
            }
            strncpy(pCmdLinePara->mConfigFilePath, argv[i], MAX_FILE_PATH_SIZE-1);
            pCmdLinePara->mConfigFilePath[MAX_FILE_PATH_SIZE-1] = '\0';
        }
        else if(!strcmp(argv[i], "-h"))
        {
            alogd("CmdLine param:\n"
                "\t-path /home/sample_pdet.conf\n");
            ret = 1;
            break;
        }
        else
        {
            alogd("ignore invalid CmdLine param:[%s], type -h to get how to set parameter!", argv[i]);
        }
        i++;
    }
    return ret;
}

static ERRORTYPE loadConfigPara(SamplePDETContext *pContext, const char *conf_path)
{
    int ret = 0;
    char *ptr = NULL;
    SamplePDETConfig *pConfig = &pContext->mConfig;
    SamplePdetInfo *pPdetInfo = &pContext->mPdetInfo;
    SampleDewbInfo *pDewbInfo = &pContext->mDewbInfo;

    memset(pConfig, 0, sizeof(SamplePDETConfig));

    if (conf_path != NULL)
    {
        CONFPARSER_S stConfParser;
        ret = createConfParser(conf_path, &stConfParser);
        if(ret < 0)
        {
            aloge("load conf fail");
            return FAILURE;
        }

        pConfig->mIsp = GetConfParaInt(&stConfParser, SAMPLE_PDET_ISP_ID, 0);
        pConfig->mVipp = GetConfParaInt(&stConfParser, SAMPLE_PDET_VIPP_ID, 0);
        pConfig->mViChn = 0;
        pConfig->mPicWidth = GetConfParaInt(&stConfParser, SAMPLE_PDET_SRC_WIDTH, 0);
        pConfig->mPicHeight = GetConfParaInt(&stConfParser, SAMPLE_PDET_SRC_HEIGHT, 0);
        pConfig->mFrameRate = GetConfParaInt(&stConfParser, SAMPLE_PDET_FRAMERATE, 0);

        ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_PDET_SRC_PIXFMT, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "nv21"))
            {
                pConfig->mPicFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
            }
            else if (!strcmp(ptr, "yv12"))
            {
                pConfig->mPicFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
            }
            else if (!strcmp(ptr, "nv12"))
            {
                pConfig->mPicFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
            }
            else if (!strcmp(ptr, "yu12"))
            {
                pConfig->mPicFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
            }
            else
            {
                aloge("fatal error! wrong src pixfmt:%s", ptr);
                alogw("use the default pixfmt %d", pConfig->mPicFormat);
            }
        }

        ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_PDET_COLOR_SPACE, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "jpeg"))
            {
                pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
            }
            else if (!strcmp(ptr, "rec709"))
            {
                pConfig->mColorSpace = V4L2_COLORSPACE_REC709;
            }
            else if (!strcmp(ptr, "rec709_part_range"))
            {
                pConfig->mColorSpace = V4L2_COLORSPACE_REC709_PART_RANGE;
            }
            else
            {
                aloge("fatal error! wrong color space:%s", ptr);
                alogw("use the default color space %d", pConfig->mColorSpace);
            }
        }

        pConfig->mSavePicBufferNum = 3;

        alogd("srcPixFmt=%d, ColorSpace=%d", pConfig->mPicFormat, pConfig->mColorSpace);

        /* pdet info */
        memset(pPdetInfo, 0, sizeof(SamplePdetInfo));
        pPdetInfo->pdet_input_w = GetConfParaInt(&stConfParser, SAMPLE_PDET_INPUT_WIDTH, 0);
        pPdetInfo->pdet_input_h = GetConfParaInt(&stConfParser, SAMPLE_PDET_INPUT_HEIGHT, 0);
        pPdetInfo->pdet_input_c = GetConfParaInt(&stConfParser, SAMPLE_PDET_INPUT_CHANNEL, 0);
        pPdetInfo->pdet_conf_thres = GetConfParaDouble(&stConfParser, SAMPLE_PDET_CONF_THRES, 0);

        pConfig->mPdetRunInterval = GetConfParaDouble(&stConfParser, SAMPLE_PDET_RUN_INTERVAL, 0);

        /* DEWB info */
        memset(pDewbInfo, 0, sizeof(SampleDewbInfo));
        pDewbInfo->mInputInfo.mWidth = pConfig->mPicWidth;
        pDewbInfo->mInputInfo.mHeight = pConfig->mPicHeight;
        pDewbInfo->mOutputInfo.mWidth = pPdetInfo->pdet_input_w;
        pDewbInfo->mOutputInfo.mHeight = pPdetInfo->pdet_input_h;

        // input: nv21 nv12
        if (pConfig->mPicFormat == MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420 || pConfig->mPicFormat == MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420)
        {
            pDewbInfo->mInputInfo.ePixFmt = DISP_FORMAT_YUV420_SP_UVUV;
        }
        else
        {
            aloge("fatal error! PicFormat %d not support!", pConfig->mPicFormat);
        }
        // output: rgb888
        pDewbInfo->mOutputInfo.ePixFmtTpye = DISP_CSC_TYPE_RGB;
        pDewbInfo->mOutputInfo.ePixFmt = DISP_FORMAT_RGB_888;

        pContext->mTestDuration = GetConfParaInt(&stConfParser, SAMPLE_PDET_Test_Duration, 0);

        alogd("test duration[%d]", pContext->mTestDuration);

        destroyConfParser(&stConfParser);
    }
    else
    {
        aloge("fatal error! conf_path is NULL!");
        return FAILURE;
    }

    return SUCCESS;
}

static int runPdet(SampleDewbInfo *pDewbInfo, SamplePdetInfo *pPdetInfo)
{
    int ret = 0;
    unsigned int tm0 = 0, tm1 = 0, tm2 = 0, tm3 = 0, tm4 = 0;

    tm0 = getSysTickMs();

    /* DE scale */
    ret = De_Wb_Scale(pDewbInfo);
    if(ret < 0)
    {
        aloge("fatal error! De_Wb_Scale fail! \n");
        // when De_Wb_Scale fail, reset DE.
        ret = De_reset(pDewbInfo);
        if (ret != 0)
        {
            aloge("fatal error! De_reset fail! ret = [%d] \n", ret);
        }

        // when De_Wb_Scale fail and DE reset, skip this frame of data.
        return -1;
    }

    tm1 = getSysTickMs();

    /*  create pdet input buffer */
    AW_Img input_img = aw_make_rgb_image(pDewbInfo->mOutputInfo.pVirtAddr, pPdetInfo->pdet_input_w, pPdetInfo->pdet_input_h, 3);

    tm2 = getSysTickMs();

    /* run person detect and print detect result */
    pdet_run(pPdetInfo, &input_img);

    tm3 = getSysTickMs();

    /* free pdet input buffer */
    aw_free_image(&input_img);

    tm4 = getSysTickMs();

    alogd("cost time(ms): De_Wb_Scale:%d, aw_make_rgb_image:%d, pdet_run:%d, aw_free_image:%d", tm1 - tm0, tm2 - tm1, tm3 - tm2, tm4 - tm3);

    return 0;
}

static void *RunPersonDetectThread(void *pThreadData)
{
    int ret = 0;
    SamplePDETContext *pContext = (SamplePDETContext *)pThreadData;
    SamplePDETSaveBufMgr *pBufMgr = pContext->mpSaveBufMgr;
    SamplePDETSaveBufNode *pEntry = NULL;
    SamplePDETConfig *pConfig = &pContext->mConfig;
    SampleDewbInfo *pDewbInfo = &pContext->mDewbInfo;
    SamplePdetInfo *pPdetInfo = &pContext->mPdetInfo;

    char strThreadName[32];
    sprintf(strThreadName, "run-pdet");
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);

    /**
     * data path: vipp(yuv420, w*h) -> de resize(rgb, 288*160) -> pdet(r/g/b 3ch, 288*160)
     * De input : yuv420 format, buf size w*h*3/2
     * De output: rgb format, buf size w*h*c
     */
    pDewbInfo->mInputInfo.nBufSize = pDewbInfo->mInputInfo.mWidth * pDewbInfo->mInputInfo.mHeight * 3 / 2;
    ret = AW_MPI_SYS_MmzAlloc_Cached(&pDewbInfo->mInputInfo.nPhyAddr, &pDewbInfo->mInputInfo.pVirtAddr, pDewbInfo->mInputInfo.nBufSize);
    if (ret != SUCCESS)
    {
        aloge("fatal error! malloc fail!");
        goto exit;
    }
    pDewbInfo->mInputInfo.mIonFd = AW_MPI_SYS_MmzGetBufferFd(pDewbInfo->mInputInfo.pVirtAddr);

    pDewbInfo->mOutputInfo.nBufSize = pDewbInfo->mOutputInfo.mWidth * pDewbInfo->mOutputInfo.mHeight * pPdetInfo->pdet_input_c;
    ret = AW_MPI_SYS_MmzAlloc_Cached(&pDewbInfo->mOutputInfo.nPhyAddr, &pDewbInfo->mOutputInfo.pVirtAddr, pDewbInfo->mOutputInfo.nBufSize);
    if (ret != SUCCESS)
    {
        aloge("fatal error! malloc fail!\n");
        goto exit;
    }
    pDewbInfo->mOutputInfo.mIonFd = AW_MPI_SYS_MmzGetBufferFd(pDewbInfo->mOutputInfo.pVirtAddr);

    int nRunLoop = 0;
    unsigned int tm0 = 0, tm1 = 0;

    while (FALSE == pContext->mbExitFlag)
    {
        pEntry = list_first_entry_or_null(&pBufMgr->mReadyList, SamplePDETSaveBufNode, mList);
        if (pEntry)
        {
            alogv("got frm %d from SaveBufNode", pEntry->mId);
            if (pDewbInfo->mInputInfo.nBufSize >= pEntry->mFrmLen)
            {
                memcpy(pDewbInfo->mInputInfo.pVirtAddr, pEntry->mpDataVirAddr, pEntry->mFrmLen);
                tm0 = getSysTickMs();
                runPdet(pDewbInfo, pPdetInfo);
                tm1 = getSysTickMs();
                alogd("pdet cost time: %d ms, run_loop: %d", tm1 - tm0, nRunLoop);
                nRunLoop++;
            }
            else
            {
                alogw("de input buf is too small, buf size %s < frm len %d", pDewbInfo->mInputInfo.nBufSize, pEntry->mFrmLen);
            }

            pthread_mutex_lock(&pBufMgr->mListLock);
            list_move_tail(&pEntry->mList, &pBufMgr->mIdleList);
            pthread_mutex_unlock(&pBufMgr->mListLock);
        }
        else
        {
            usleep(10*1000);
        }
    }

exit:
    if (pDewbInfo->mInputInfo.pVirtAddr)
    {
        AW_MPI_SYS_MmzFree(pDewbInfo->mInputInfo.nPhyAddr, pDewbInfo->mInputInfo.pVirtAddr);
        pDewbInfo->mInputInfo.pVirtAddr = NULL;
        pDewbInfo->mInputInfo.nPhyAddr = 0;
        pDewbInfo->mInputInfo.nBufSize = 0;
    }

    if (pDewbInfo->mOutputInfo.pVirtAddr)
    {
        AW_MPI_SYS_MmzFree(pDewbInfo->mOutputInfo.nPhyAddr, pDewbInfo->mOutputInfo.pVirtAddr);
        pDewbInfo->mOutputInfo.pVirtAddr = NULL;
        pDewbInfo->mOutputInfo.nPhyAddr = 0;
        pDewbInfo->mOutputInfo.nBufSize = 0;
    }

    alogd("RunPersonDetect Thread exit!");
    return NULL;
}

static int copyVideoFrame(VIDEO_FRAME_INFO_S *pSrc, SamplePDETSaveBufNode *pNode)
{
    unsigned int nFrmsize[3] = {0,0,0};
    void *pTmp = pNode->mpDataVirAddr;
    unsigned int dataWidth  = pSrc->VFrame.mOffsetRight - pSrc->VFrame.mOffsetLeft;
    unsigned int dataHeight = pSrc->VFrame.mOffsetBottom - pSrc->VFrame.mOffsetTop;
    alogv("dataWidth:%d, dataHeight:%d", dataWidth, dataHeight);

    pNode->mFrmLen = 0;

    switch(pSrc->VFrame.mPixelFormat)
    {
        case MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420: // nv12
        case MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420: // nv21
        case MM_PIXEL_FORMAT_AW_NV21M:
            nFrmsize[0] = dataWidth*dataHeight;
            nFrmsize[1] = dataWidth*dataHeight/2; // 1/4u and 1/4v interleaved storage
            nFrmsize[2] = 0;
            break;
        case MM_PIXEL_FORMAT_YVU_PLANAR_420: // yv12
        case MM_PIXEL_FORMAT_YUV_PLANAR_420: // yu12
            nFrmsize[0] = dataWidth*dataHeight;
            nFrmsize[1] = dataWidth*dataHeight/4;
            nFrmsize[2] = dataWidth*dataHeight/4;
            break;
        default:
            aloge("fatal error! not support pixel format[0x%x]", pSrc->VFrame.mPixelFormat);
            return -1;
    }

    if (pNode->mDataLen < (nFrmsize[0]+nFrmsize[1]+nFrmsize[2]))
    {
        aloge("fatal error! buffer len[%d] < frame len[%d]", pNode->mDataLen, nFrmsize[0]+nFrmsize[1]+nFrmsize[2]);
        return -1;
    }

    for (int i = 0; i < 3; i++)
    {
        if (pSrc->VFrame.mpVirAddr[i])
        {
            memcpy(pTmp, pSrc->VFrame.mpVirAddr[i], nFrmsize[i]);
            pTmp += nFrmsize[i];
            pNode->mFrmLen += nFrmsize[i];
        }
    }

    return 0;
}

static void *GetCSIFrameThread(void *pThreadData)
{
    int ret = 0;
    SamplePDETContext *pContext = (SamplePDETContext *)pThreadData;
    SamplePDETConfig *pConfig = &pContext->mConfig;
    SamplePDETSaveBufMgr *pBufMgr = pContext->mpSaveBufMgr;
    SamplePDETSaveBufNode *pEntry = NULL;

    char strThreadName[32];
    sprintf(strThreadName, "getcsifrm%d-%d", pConfig->mVipp, pConfig->mViChn);
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);

    VIDEO_FRAME_INFO_S stFrameInfo;
    memset(&stFrameInfo, 0, sizeof(VIDEO_FRAME_INFO_S));

    int frame_cnt = 0;
    int pdet_run_intv = pConfig->mFrameRate * 2;
    if (pConfig->mPdetRunInterval > 0)
    {
        pdet_run_intv = pConfig->mPdetRunInterval;
    }

    while (FALSE == pContext->mbExitFlag)
    {
        ret = AW_MPI_VI_GetFrame(pConfig->mVipp, pConfig->mViChn, &stFrameInfo, 4000);
        if (ret != 0)
        {
            aloge("fatal error! vipp%d vichn%d Get Frame failed! ret=%d", pConfig->mVipp, pConfig->mViChn, ret);
            continue;
        }

        if (0 == frame_cnt % pdet_run_intv)
        {
            pthread_mutex_lock(&pBufMgr->mListLock);
            pEntry = list_first_entry_or_null(&pBufMgr->mIdleList, SamplePDETSaveBufNode, mList);
            if (pEntry)
            {
                alogv("send frm %d to SaveBufNode", pEntry->mId);
                ret = copyVideoFrame(&stFrameInfo, pEntry);
                if (!ret)
                {
                    list_move_tail(&pEntry->mList, &pBufMgr->mReadyList);
                }
            }
            else
            {
                alogw("pEntry is NULL! lost frm");
            }
            pthread_mutex_unlock(&pBufMgr->mListLock);
        }
        frame_cnt++;

        AW_MPI_VI_ReleaseFrame(pConfig->mVipp, pConfig->mViChn, &stFrameInfo);
    }

    alogd("vipp%d vichn%d get csi frame trd exit!", pConfig->mVipp, pConfig->mViChn);
    return NULL;
}

static SamplePDETSaveBufMgr *initSaveBufMgr(SamplePDETContext *pContext)
{
    SamplePDETConfig *pConfig = &pContext->mConfig;

    SamplePDETSaveBufMgr *pSaveBufMgr = malloc(sizeof(SamplePDETSaveBufMgr));
    if (NULL == pSaveBufMgr)
    {
        aloge("fatal error! save buffer mgr malloc fail!");
        return NULL;
    }
    memset(pSaveBufMgr, 0, sizeof(SamplePDETSaveBufMgr));

    INIT_LIST_HEAD(&pSaveBufMgr->mIdleList);
    INIT_LIST_HEAD(&pSaveBufMgr->mReadyList);
    pthread_mutex_init(&pSaveBufMgr->mListLock, NULL);

    int nSavePicBufferLen = pConfig->mPicWidth*pConfig->mPicHeight*3/2;

    for (int i = 0; i < pConfig->mSavePicBufferNum; i++)
    {
        SamplePDETSaveBufNode *pNode = malloc(sizeof(SamplePDETSaveBufNode));
        if (NULL == pNode)
        {
            aloge("fatal error! malloc save buf node fail!");
            return NULL;
        }
        memset(pNode, 0, sizeof(SamplePDETSaveBufNode));
        pNode->mId = i;
        pNode->mDataLen = nSavePicBufferLen;
        pNode->mpDataVirAddr = malloc(pNode->mDataLen);
        if (NULL == pNode->mpDataVirAddr) {
            aloge("fatal error! alloc buf[%d] fail!", i);
            return NULL;
        }
        memset(pNode->mpDataVirAddr, 0, pNode->mDataLen);
        alogd("node[%d] alloc data len[%d] vir addr[%p]", i, pNode->mDataLen, pNode->mpDataVirAddr);

        pthread_mutex_lock(&pSaveBufMgr->mListLock);
        list_add_tail(&pNode->mList, &pSaveBufMgr->mIdleList);
        pthread_mutex_unlock(&pSaveBufMgr->mListLock);
    }

    return pSaveBufMgr;
}

static int deinitSaveBufMgr(SamplePDETSaveBufMgr *pSaveBufMgr)
{
    if (NULL == pSaveBufMgr)
    {
        alogw("why save buf mgr is null");
        return -1;
    }

    SamplePDETSaveBufNode *pEntry = NULL, *pTmp = NULL;

    pthread_mutex_lock(&pSaveBufMgr->mListLock);
    if (list_empty(&pSaveBufMgr->mReadyList))
    {
        list_for_each_entry_safe(pEntry, pTmp, &pSaveBufMgr->mReadyList, mList)
        {
            list_move_tail(&pEntry->mList, &pSaveBufMgr->mIdleList);
        }
    }

    list_for_each_entry_safe(pEntry, pTmp, &pSaveBufMgr->mIdleList, mList)
    {
        if (NULL == pEntry)
            continue;

        if (NULL != pEntry->mpDataVirAddr)
        {
            alogd("node[%d] alloc data len[%d] vir addr[%p]", pEntry->mId, pEntry->mDataLen, pEntry->mpDataVirAddr);
            free(pEntry->mpDataVirAddr);
            pEntry->mpDataVirAddr = NULL;
        }
        list_del(&pEntry->mList);
        free(pEntry);
        pEntry = NULL;
    }
    pthread_mutex_unlock(&pSaveBufMgr->mListLock);

    pthread_mutex_destroy(&pSaveBufMgr->mListLock);

    return 0;
}

static void configViAttr(VI_ATTR_S *pViAttr, SamplePDETConfig *pConfig)
{
    pViAttr->type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    pViAttr->memtype = V4L2_MEMORY_MMAP;
    pViAttr->format.pixelformat = map_PIXEL_FORMAT_E_to_V4L2_PIX_FMT(pConfig->mPicFormat);
    pViAttr->format.field = V4L2_FIELD_NONE;
    pViAttr->format.colorspace = pConfig->mColorSpace;
    pViAttr->format.width = pConfig->mPicWidth;
    pViAttr->format.height = pConfig->mPicHeight;
    pViAttr->nbufs = 3;
    pViAttr->nplanes = 2;
    pViAttr->fps = pConfig->mFrameRate;
    pViAttr->use_current_win = 0;
    pViAttr->capturemode = V4L2_MODE_VIDEO;
}

static int prepare(SamplePDETContext *pContext)
{
    int ret = 0;
    unsigned int tm0 = 0, tm1 = 0, tm2 = 0;
    SamplePDETConfig *pConfig = &pContext->mConfig;

    tm0 = getSysTickMs();

    ret = De_Init(&pContext->mDewbInfo);
    if (ret < 0)
    {
        aloge("fatal error! de init fail.\n");
        goto exit;
    }

    tm1 = getSysTickMs();

    ret = pdet_init(&pContext->mPdetInfo);
    if (ret < 0)
    {
        aloge("fatal error! pdet alog init fail.\n");
        goto exit0;
    }

    tm2 = getSysTickMs();
    alogd("cost time(ms): De_Init:%d, pdet_init:%d", tm1 - tm0, tm2 - tm1);

    VI_ATTR_S stVIAttr;
    memset(&stVIAttr, 0, sizeof(VI_ATTR_S));
    configViAttr(&stVIAttr, pConfig);
    ret = AW_MPI_VI_CreateVipp(pConfig->mVipp);
    if (ret)
    {
        aloge("fatal error! vipp[%d] create fail!", pConfig->mVipp);
        goto exit1;
    }

    ret = AW_MPI_VI_SetVippAttr(pConfig->mVipp, &stVIAttr);
    if (ret)
    {
        aloge("fatal error! vipp[%d] set vipp attr fail!", pConfig->mVipp);
        goto exit2;
    }

    ret = AW_MPI_ISP_Run(pConfig->mIsp);
    if (ret)
    {
        aloge("fatal error! isp[%d] start fail!", pConfig->mIsp);
        goto exit2;
    }

    ret = AW_MPI_VI_EnableVipp(pConfig->mVipp);
    if (ret)
    {
        aloge("fatal error! vipp[%d] enable fail!", pConfig->mVipp);
        goto exit3;
    }

    ret = AW_MPI_VI_CreateVirChn(pConfig->mVipp, pConfig->mViChn, NULL);
    if (ret)
    {
        aloge("fatal error! vipp[%d] create vichn[%d] fail!", pConfig->mVipp, pConfig->mViChn);
        goto exit4;
    }

    alogd("create vipp[%d] vichn[%d] success!", pConfig->mVipp, pConfig->mViChn);
    return 0;

exit4:
    AW_MPI_VI_DisableVipp(pConfig->mVipp);
exit3:
    AW_MPI_ISP_Stop(pConfig->mIsp);
exit2:
    AW_MPI_VI_DestroyVipp(pConfig->mVipp);
exit1:
    pdet_deinit(&pContext->mPdetInfo);
exit0:
    De_Deinit(&pContext->mDewbInfo);
exit:
    alogd("create vipp[%d] vichn[%d] failed!", pConfig->mVipp, pConfig->mViChn);
    return -1;
}

static int start(SamplePDETContext *pContext)
{
    int ret = 0;
    SamplePDETConfig *pConfig = &pContext->mConfig;

    ret = AW_MPI_VI_EnableVirChn(pConfig->mVipp, pConfig->mViChn);
    if (ret)
    {
        aloge("fatal error! vipp[%d] vichn[%d] fail!", pConfig->mVipp, pConfig->mViChn);
        return -1;
    }

    return 0;
}

static int stop(SamplePDETContext *pContext)
{
    int ret = 0;
    SamplePDETConfig *pConfig = &pContext->mConfig;

    AW_MPI_VI_DisableVirChn(pConfig->mVipp, pConfig->mViChn);
    AW_MPI_VI_DestroyVirChn(pConfig->mVipp, pConfig->mViChn);

    AW_MPI_VI_DisableVipp(pConfig->mVipp);
    AW_MPI_ISP_Stop(pConfig->mIsp);
    AW_MPI_VI_DestroyVipp(pConfig->mVipp);

    pdet_deinit(&pContext->mPdetInfo);

    De_Deinit(&pContext->mDewbInfo);

    return 0;
}

int main(int argc, char *argv[])
{
    int ret = 0;
    int result = 0;

    printf("Sample pdet test time = %s, %s.\r\n", __DATE__, __TIME__);
    SamplePDETContext *pContext = (SamplePDETContext*)malloc(sizeof(SamplePDETContext));
    if (pContext == NULL)
    {
        aloge("fatal error! malloc pContext failed! size=%d", sizeof(SamplePDETContext));
        result = -1;
        goto exit0;
    }
    memset(pContext, 0, sizeof(SamplePDETContext));
    gpSamplePDETContext = pContext;

    cdx_sem_init(&pContext->mSemExit, 0);
    if (signal(SIGINT, handle_exit) == SIG_ERR)
    {
        aloge("fatal error! can't catch SIGSEGV");
        result = -1;
        goto exit1;
    }

    char *pConfigFilePath = NULL;
    if (argc <= 1)
    {
        aloge("fatal error! please specify conf file");
        result = -1;
        goto exit2;
    }
    /* parse command line param,read sample_pdet.conf */
    if(ParseCmdLine(argc, argv, &pContext->mCmdLinePara) != 0)
    {
        aloge("fatal error! command line param is wrong, exit!");
        result = -1;
        goto exit2;
    }
    if(strlen(pContext->mCmdLinePara.mConfigFilePath) > 0)
    {
        pConfigFilePath = pContext->mCmdLinePara.mConfigFilePath;
    }
    else
    {
        pConfigFilePath = NULL;
    }

    /* parse config file. */
    if(loadConfigPara(pContext, pConfigFilePath) != SUCCESS)
    {
        aloge("fatal error! no config file or parse conf file fail");
        result = -1;
        goto exit2;
    }

    MPP_SYS_CONF_S stConf;
    memset(&stConf, 0, sizeof(MPP_SYS_CONF_S));
    AW_MPI_SYS_SetConf(&stConf);
    AW_MPI_SYS_Init();

    ret = prepare(pContext);
    if (ret)
    {
        aloge("fatal error! prepare fail!");
        result = -1;
        goto exit3;
    }

    ret = start(pContext);
    if (ret)
    {
        aloge("fatal error! start fail!");
        result = -1;
        goto exit3;
    }

    pContext->mpSaveBufMgr = initSaveBufMgr(pContext);
    if (NULL == pContext->mpSaveBufMgr)
    {
        aloge("fatal error! init save csi frame mgr fail!");
        result = -1;
        goto exit3;
    }

    pContext->mbExitFlag = FALSE;
    ret = pthread_create(&pContext->runPdetFrmTrd, NULL, RunPersonDetectThread, (void *)pContext);
    if (ret)
    {
        aloge("fatal error! create RunPersonDetectThread fail!");
        result = -1;
        goto exit4;
    }
    ret = pthread_create(&pContext->CSIFrameTrd, NULL, GetCSIFrameThread, (void *)pContext);
    if (ret)
    {
        aloge("fatal error! create GetCSIFrameThread fail!");
        result = -1;
        goto exit5;
    }

    if (pContext->mTestDuration > 0)
    {
        cdx_sem_down_timedwait(&pContext->mSemExit, pContext->mTestDuration*1000);
    }
    else
    {
        cdx_sem_wait(&pContext->mSemExit);
    }

exit5:
    alogd("stop test");
    pContext->mbExitFlag = TRUE;
    pthread_join(pContext->CSIFrameTrd, NULL);
    pthread_join(pContext->runPdetFrmTrd, NULL);

exit4:
    if (pContext->mpSaveBufMgr)
    {
        deinitSaveBufMgr(pContext->mpSaveBufMgr);
        free(pContext->mpSaveBufMgr);
        pContext->mpSaveBufMgr = NULL;
    }

exit3:
    ret = stop(pContext);
    if (ret)
    {
        aloge("fatal error! stop fail!");
    }
    AW_MPI_SYS_Exit();
exit2:
    cdx_sem_deinit(&pContext->mSemExit);
exit1:
    if (pContext)
    {
        free(pContext);
        pContext = NULL;
        gpSamplePDETContext = NULL;
    }
exit0:
    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    return result;
}

