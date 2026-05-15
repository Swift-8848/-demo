/******************************************************************************
  Copyright (C), 2001-2017, Allwinner Tech. Co., Ltd.
 ******************************************************************************
  File Name     : sample_takePicture.c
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

#include <utils/plat_log.h>
#include "media/mpi_sys.h"
#include "media/mm_comm_vi.h"
#include "media/mpi_vi.h"
#include "media/mpi_isp.h"
#include <mpi_venc.h>
#include <SystemBase.h>
#include <mpi_videoformat_conversion.h>
#include <utils/VIDEO_FRAME_INFO_S.h>
#include <confparser.h>
#include "sample_multi_takePicture.h"
#include "sample_multi_takePicture_config.h"
#include "../common/sample_common_venc.h"

#define ISP_RUN 1
#define TAKE_PICTURE_CHN 2

static int hal_virvi_start(VI_DEV ViDev, VI_CHN ViCh, void *pAttr)
{
    int ret = -1;

    ret = AW_MPI_VI_CreateVirChn(ViDev, ViCh, pAttr);
    if(ret < 0)
    {
        aloge("Create VI Chn failed,VIDev = %d,VIChn = %d",ViDev,ViCh);
        return ret ;
    }
    ret = AW_MPI_VI_SetVirChnAttr(ViDev, ViCh, pAttr);
    if(ret < 0)
    {
        aloge("Set VI ChnAttr failed,VIDev = %d,VIChn = %d",ViDev,ViCh);
        return ret ;
    }
    ret = AW_MPI_VI_EnableVirChn(ViDev, ViCh);
    if(ret < 0)
    {
        aloge("VI Enable VirChn failed,VIDev = %d,VIChn = %d",ViDev,ViCh);
        return ret ;
    }

    return 0;
}

static int hal_virvi_end(VI_DEV ViDev, VI_CHN ViCh)
{
    int ret = -1;
    ret = AW_MPI_VI_DisableVirChn(ViDev, ViCh);
    if(ret < 0)
    {
        aloge("Disable VI Chn failed,VIDev = %d,VIChn = %d",ViDev,ViCh);
        return ret ;
    }
    ret = AW_MPI_VI_DestroyVirChn(ViDev, ViCh);
    if(ret < 0)
    {
        aloge("Destory VI Chn failed,VIDev = %d,VIChn = %d",ViDev,ViCh);
        return ret ;
    }
    return 0;
}

static int ParseCmdLine(int argc, char **argv, SampleTakePictureCmdLineParam *pCmdLinePara)
{
    alogd("sample virvi path:[%s], arg number is [%d]", argv[0], argc);
    int ret = 0;
    int i=1;
    memset(pCmdLinePara, 0, sizeof(SampleTakePictureCmdLineParam));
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
                "\t-path /home/sample_takePicture.conf\n");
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

static char *parserKeyCfg(char *pKeyCfg, int nKey)
{
    static char keyCfg[MAX_FILE_PATH_SIZE] = {0};

    if (pKeyCfg)
    {
        sprintf(keyCfg, "%s_%d", pKeyCfg, nKey);
        return keyCfg;
    }

    aloge("fatal error! key cfg is null key num[%d]", nKey);
    return NULL;
}

static ERRORTYPE loadConfigPara(SampleTakePictureContext *pContext, const char *conf_path)
{
    int ret = 0;
    char *ptr = NULL;
    SampleTakePictureConfig *pConfig = &pContext->privCap[0][0].mConfigPara;

    memset(pConfig, 0, sizeof(SampleTakePictureConfig));
    pConfig->DevNum = 0;
    pConfig->FrameRate = 60;
    pConfig->SrcWidth = 1920;
    pConfig->SrcHeight = 1080;
    pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pConfig->OutputFormat = VENC_OUTPUT_SAME_AS_INPUT;
    pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
    pConfig->mJpegWidth = pConfig->SrcWidth;
    pConfig->mJpegHeight = pConfig->SrcHeight;
    strcpy(pConfig->mStoreDirectory, "/mnt/extsd");
    pConfig->mViDropFrmCnt = 0;
    pConfig->mEncodeRotate = 0;
    pConfig->mHorizonFlipFlag = FALSE;

    if(conf_path != NULL)
    {
        CONFPARSER_S stConfParser;
        ret = createConfParser(conf_path, &stConfParser);
        if(ret < 0)
        {
            aloge("load conf fail");
            return FAILURE;
        }

        pConfig->mVeFreq = GetConfParaInt(&stConfParser, CFG_VE_FREQ, 0);
        ptr = (char*)GetConfParaString(&stConfParser, CFG_StoreDir, NULL);
        if (ptr)
            strcpy(pConfig->mStoreDirectory, ptr);

        alogd("ve_freq: %dMHz, storDir=[%s]\n", pConfig->mVeFreq, pConfig->mStoreDirectory);

        for (int i = 0; i < TAKE_PICTURE_CHN; i++)
        {
            pConfig = &pContext->privCap[i][0].mConfigPara;
            pConfig->DevNum = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Dev_Num, i), 0);
            pConfig->IspDev = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_ISP_Dev, i), 0);
            pConfig->FrameRate = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Frame_Rate, i), 0);
            pConfig->SrcWidth = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Src_Width, i), 0);
            pConfig->SrcHeight = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Src_Height, i), 0);
            pConfig->stitch_mode = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Vi_Stitch_Mode, i), 0);
            pConfig->tdm_spdn_en = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Tdm_Spdn_En, i), 0);
            pConfig->mViDropFrmCnt = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_ViDropFrmCnt, i), 0);
            pConfig->mTakePictureMode = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_TakePictureMode, i), 0);
            pConfig->mTakePictureNum = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_TakePictureNum, i), 0);
            pConfig->mTakePictureInterval = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_TakePictureInterval, i), 0);
            pConfig->mJpegWidth = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_JpegWidth, i), 0);
            pConfig->mJpegHeight = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_JpegHeight, i), 0);
            pConfig->mOnline = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_ONLINE_MODE, i), 0);
            pConfig->mTdmTxValidNum = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Tdm_Spdn_Vaild, i), 0);
            pConfig->mTdmTxInvalidNum = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Tdm_Spdn_Invaild, i), 0);
            pConfig->mTdmTxValidOffset = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_Tdm_Spdn_Vaild_Offset, i), 0);

            if (pConfig->stitch_mode > DMA_STITCH_NONE)
            {
                /* when large_dma_merge_en > DMA_STITCH_NONE,
                    ViStitchIspChannelId must be set 0 (ISP0)
                    pCap->IspDev must be set 1 (ISP1)
                */
                if (pConfig->IspDev != 1) {
                    aloge("when mViStitchMode = %d, it must be set isp_dev_num to 1, please check!!!\n", pConfig->stitch_mode);
                    return -1;
                }
                /* ViStitchIspChannelId is ISP0, it will be run when stitch_mode > DMA_STITCH_NONE */
                pConfig->ViStitchIspChannelId = 0;
            }

            ptr = (char*)GetConfParaString(&stConfParser, parserKeyCfg(CFG_Src_Format, i), NULL);
            if (ptr != NULL)
            {
                if (!strcmp(ptr, "nv21"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
                }
                else if (!strcmp(ptr, "yv12"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
                }
                else if (!strcmp(ptr, "nv12"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
                }
                else if (!strcmp(ptr, "yu12"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
                }
                else if (!strcmp(ptr, "nv16"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_422;
                }
                else if (!strcmp(ptr, "nv61"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_422;
                }
                /* aw compression format */
                else if (!strcmp(ptr, "aw_afbc"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_AFBC;
                }
                else if (!strcmp(ptr, "aw_lbc_2_0x"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_0X;
                }
                else if (!strcmp(ptr, "aw_lbc_2_5x"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_5X;
                }
                else if (!strcmp(ptr, "aw_lbc_1_5x"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_5X;
                }
                else if (!strcmp(ptr, "aw_lbc_1_0x"))
                {
                    pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_0X;
                }
                else
                {
                    aloge("fatal error! wrong src pixfmt:%s", ptr);
                    alogw("use the default pixfmt %d", pConfig->SrcFormat);
                }
            }

            ptr = (char*)GetConfParaString(&stConfParser,  parserKeyCfg(CFG_Output_Format, i), NULL);
            if (ptr != NULL)
            {
                if (!strcmp(ptr, "same_as_input"))
                {
                    pConfig->OutputFormat = VENC_OUTPUT_SAME_AS_INPUT;
                }
                else if (!strcmp(ptr, "yuv420"))
                {
                    pConfig->OutputFormat = VENC_OUTPUT_YUV420;
                }
                else if (!strcmp(ptr, "yuv422"))
                {
                    pConfig->OutputFormat = VENC_OUTPUT_YUV422;
                }
                else if (!strcmp(ptr, "yuv444"))
                {
                    pConfig->OutputFormat = VENC_OUTPUT_YUV444;
                }
                else
                {
                    aloge("fatal error! wrong output pixfmt:%s", ptr);
                    alogw("use the default output pixfmt %d", pConfig->OutputFormat);
                }
            }

            ptr = (char *)GetConfParaString(&stConfParser,  parserKeyCfg(CFG_COLOR_SPACE, i), NULL);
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
                    pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
                }
            }

            pConfig->mEncodeRotate = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_ENCODE_ROTATE, i), 0);
            pConfig->mHorizonFlipFlag = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_MIRROR, i), 0);
            alogd("rorate:%d, mirror:%d", pConfig->mEncodeRotate, pConfig->mHorizonFlipFlag);

            pConfig->mCropEnable = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_CROP_ENABLE, i), 0);
            pConfig->mCropRectX = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_CROP_RECT_X, i), 0);
            pConfig->mCropRectY = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_CROP_RECT_Y, i), 0);
            pConfig->mCropRectWidth = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_CROP_RECT_WIDTH, i), 0);
            pConfig->mCropRectHeight = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_CROP_RECT_HEIGHT, i), 0);

            alogd("venc crop enable:%d, X:%d, Y:%d, Width:%d, Height:%d",
                pConfig->mCropEnable, pConfig->mCropRectX,
                pConfig->mCropRectY, pConfig->mCropRectWidth,
                pConfig->mCropRectHeight);

            pConfig->mThumbWidth = GetConfParaUInt(&stConfParser, parserKeyCfg(CFG_THUMB_WIDTH, i), 0);
            pConfig->mThumbHeight = GetConfParaUInt(&stConfParser, parserKeyCfg(CFG_THUMB_HEIGHT, i), 0);
            pConfig->mThumbQuality = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_THUMB_QUALITY, i), 0);
            pConfig->mThumbSaveFlag = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_THUMB_SAVE_FLAG, i), 0);
            alogd("venc thumb width:%d, thumb height: %d, thumb quality:%d, save flag:%d",
                pConfig->mThumbWidth, pConfig->mThumbHeight, pConfig->mThumbQuality, pConfig->mThumbSaveFlag);

            pConfig->mEncppEnable = GetConfParaInt(&stConfParser, parserKeyCfg(CFG_EncppEnable, i), 0);

            if ((pConfig->SrcFormat == MM_PIXEL_FORMAT_YUV_SEMIPLANAR_422 ||
                pConfig->SrcFormat == MM_PIXEL_FORMAT_YVU_SEMIPLANAR_422 ||
                pConfig->OutputFormat == VENC_OUTPUT_YUV422) && pConfig->mEncppEnable)
            {
                aloge("fatal error! no support yuv422 when encpp_enable=1 !");
            }

            alogd("ViDropFrameNum: %d, stitch_mode: %d, tdm_spdn_en :%d, mOnline: %d",
                pConfig->mViDropFrmCnt, pConfig->stitch_mode, pConfig->tdm_spdn_en, pConfig->mOnline);
            if (pConfig->tdm_spdn_en)
            {
                alogd("mTdmTxValidNum: %d, mTdmTxInvalidNum: %d, mTdmTxValidOffset :%d",
                pConfig->mTdmTxValidNum, pConfig->mTdmTxInvalidNum, pConfig->mTdmTxValidOffset);
            }
            alogd("srcPixFmt: %d, ColorSpace: %d", pConfig->SrcFormat, pConfig->mColorSpace);
            alogd("dev_num = %d, src_width: %d, src_height: %d, frame_rate: %d, JpegWidth: %d, JpegHeight: %d",
                pConfig->DevNum,pConfig->SrcWidth,pConfig->SrcHeight,
                pConfig->FrameRate, pConfig->mJpegWidth, pConfig->mJpegHeight);
            alogd("TakePictureMode: %d, TakePictureNum: %d, TakePictureInterval: %d",
                pConfig->mTakePictureMode, pConfig->mTakePictureNum, pConfig->mTakePictureInterval);
        }
        destroyConfParser(&stConfParser);
    }
    return SUCCESS;
}

static ERRORTYPE MPPCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event, void *pEventData)
{
    ERRORTYPE ret = SUCCESS;
    TakePicture_Cap_S *pThiz = (TakePicture_Cap_S*)cookie;
    if(MOD_ID_VENC == pChn->mModId)
    {
        VENC_CHN mVEncChn = pChn->mChnId;

        if(pChn->mChnId != pThiz->mChn)
        {
            aloge("fatal error! VO chnId[%d]!=[%d]", pChn->mChnId, pThiz->mChn);
        }
        switch(event)
        {
            case MPP_EVENT_RELEASE_VIDEO_BUFFER:
            {
                VIDEO_FRAME_INFO_S *pVideoFrameInfo = (VIDEO_FRAME_INFO_S*)pEventData;
                if(pThiz->mCurFrameId != pVideoFrameInfo->mId)
                {
                    aloge("fatal error! frameId is not match[%d]!=[%d]!", pThiz->mCurFrameId, pVideoFrameInfo->mId);
                }
                cdx_sem_up(&pThiz->mSemFrameBack);
                break;
            }
            case MPP_EVENT_VENC_BUFFER_FULL:
            {
                alogd("jpeg encoder chn[%d] vbvBuffer full", pChn->mChnId);
                break;
            }
            /*case MPP_EVENT_LINKAGE_ISP2VE_PARAM:
            {
                Isp2VeLinkageParam stIsp2Ve;
                memset(&stIsp2Ve, 0, sizeof(Isp2VeLinkageParam));
                stIsp2Ve.mIspAndVeLinkageEnable = 1;
                stIsp2Ve.mCameraAdaptiveMovingAndStaticEnable = 0;
                stIsp2Ve.mVEncChn = mVEncChn;
                stIsp2Ve.mVipp = pThiz->Dev;
                stIsp2Ve.pIsp2VeParam = (VencIsp2VeParam *)pEventData;
                stIsp2Ve.nEncppSharpAttenCoefPer = 100;
                int ret = setIsp2VeLinkageParam(&stIsp2Ve);
                if (ret)
                {
                    aloge("fatal error, VEncChn[%d] set Isp2VeLinkageParam failed! ret=%d", mVEncChn, ret);
                    return -1;
                }
                break;
            }
            case MPP_EVENT_LINKAGE_VE2ISP_PARAM:
            {
                Ve2IspLinkageParam stVe2Isp;
                memset(&stVe2Isp, 0, sizeof(Ve2IspLinkageParam));
                stVe2Isp.mIspAndVeLinkageEnable = 1;
                stVe2Isp.mVEncChn = mVEncChn;
                stVe2Isp.mVipp = pThiz->Dev;
                stVe2Isp.p2Ve2IspParam = (VencVe2IspParam *)pEventData;
                int ret = setVe2IspLinkageParam(&stVe2Isp);
                if (ret)
                {
                    aloge("fatal error, VEncChn[%d] set Ve2IspLinkageParam failed! ret=%d", mVEncChn, ret);
                    return -1;
                }
                break;
            }*/
            case MPP_EVENT_LINKAGE_ISP2VE_PARAM_EXTRA:
            {
                VENC_Isp2VeExtraParam *pExtraParam = (VENC_Isp2VeExtraParam *)pEventData;
                pExtraParam->eEnCameraMove = CAMERA_ADAPTIVE_STATIC;
                break;
            }
            default:
            {
                alogw("fatal error! unknown event[0x%x] from channel[0x%x][0x%x][0x%x]!", event, pChn->mModId, pChn->mDevId, pChn->mChnId);
                ret = ERR_VENC_ILLEGAL_PARAM;
                break;
            }
        }
    }
    else
    {
        aloge("fatal error! why modId[0x%x]?", pChn->mModId);
        ret = FAILURE;
    }
    return ret;
}

static void configViAttr(SampleTakePictureConfig *pConfig, VI_ATTR_S *pViAttr)
{
    if (pConfig->mOnline)
    {
        pViAttr->mOnlineEnable = 1;
        pViAttr->mOnlineShareBufNum = 1;
    }
    pViAttr->type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    pViAttr->memtype = V4L2_MEMORY_MMAP;
    pViAttr->format.pixelformat = map_PIXEL_FORMAT_E_to_V4L2_PIX_FMT(pConfig->SrcFormat);
    pViAttr->format.field = V4L2_FIELD_NONE;
    pViAttr->format.colorspace = V4L2_COLORSPACE_REC709;
    pViAttr->format.width = pConfig->SrcWidth;
    pViAttr->format.height = pConfig->SrcHeight;
    pViAttr->nbufs = 3;
    pViAttr->nplanes = 2;
    pViAttr->fps = pConfig->FrameRate;
    pViAttr->use_current_win = 0;
    pViAttr->capturemode = V4L2_MODE_VIDEO;
    pViAttr->drop_frame_num = 0;
    if (pConfig->stitch_mode < DMA_STITCH_NONE || pConfig->stitch_mode > DMA_STITCH_MODE_MAX) {
        aloge("stitch_mode =%d, but it should be set to [0, 3], it will set it by default:0\n", pConfig->stitch_mode);
        pConfig->stitch_mode = DMA_STITCH_NONE;
    }
    pViAttr->large_dma_merge_en = pConfig->stitch_mode;

    if (pConfig->tdm_spdn_en)
    {
        pViAttr->tdm_speed_down_en = 1;
        if (pConfig->mTdmTxValidNum == 0 && pConfig->mTdmTxInvalidNum == 0 &&
            pConfig->mTdmTxValidOffset == 0) {
                alogw("Please check, tdm_tx_valid_num: %d, tdm_tx_invalid_num: %d, tdm_tx_valid_num_offset: %d\n",
                    pConfig->mTdmTxValidNum, pConfig->mTdmTxInvalidNum, pConfig->mTdmTxValidOffset);
        }
        pViAttr->tdm_tx_valid_num = pConfig->mTdmTxValidNum;
        pViAttr->tdm_tx_invalid_num = pConfig->mTdmTxInvalidNum;
        pViAttr->tdm_tx_valid_num_offset = pConfig->mTdmTxValidOffset;
    }

    return;
}

static int prepare(TakePicture_Cap_S *pCap, SampleTakePictureConfig *pConfig)
{
    VI_ATTR_S stAttr;
    ERRORTYPE eRet = SUCCESS;

    /*Set VI Channel Attribute*/
    memset(&stAttr, 0, sizeof(VI_ATTR_S));
    configViAttr(pConfig, &stAttr);
    AW_MPI_VI_CreateVipp(pConfig->DevNum);
    if (eRet)
    {
        pConfig->DevNum = MM_INVALID_DEV;
        aloge("fatal error! vi dev[%d] create fail!", pConfig->DevNum);
        return -1;
    }
    AW_MPI_VI_SetVippAttr(pConfig->DevNum, &stAttr);
    if (eRet)
    {
        aloge("fatal error! vi dev[%d] set vipp attr fail!", pConfig->DevNum);
    }

#if ISP_RUN
    if (stAttr.large_dma_merge_en > DMA_STITCH_NONE)
    {
        if (stAttr.large_dma_merge_en == DMA_STITCH_2IN1_LINNER)
        {
            /* It must be set StitchMode and StatsSyncMode for DMA_STITCH_2IN1_LINNER */
            AW_MPI_ISP_SetStitchMode(pConfig->IspDev, STITCH_2IN1_LINNER);
            AW_MPI_ISP_AWB_SetStatsSyncMode(pConfig->IspDev, ISP0_ISP1_COMBINE);
        }
        AW_MPI_ISP_Run(pConfig->ViStitchIspChannelId);
    }
    AW_MPI_ISP_Run(pConfig->IspDev);
#endif
    AW_MPI_VI_EnableVipp(pConfig->DevNum);

    return 0;
}

static int configVencChnAttr(TakePicture_Cap_S *pCap)
{
    SampleTakePictureContext *pContext = (SampleTakePictureContext*)pCap->mpContext;

    //call mpi_venc to encode jpeg.
    int result = SUCCESS;
    ERRORTYPE ret;
    ERRORTYPE venc_ret = SUCCESS;
    unsigned int nVbvBufSize = 0;
    unsigned int vbvThreshSize = 0;
    unsigned int picWidth = pCap->mConfigPara.mJpegWidth;
    unsigned int picHeight = pCap->mConfigPara.mJpegHeight;

    // calc vbv buf size and vbv threshold size
    unsigned int minVbvBufSize = picWidth * picHeight * 3/2;
    memset(&pCap->mJpegParam, 0, sizeof(VENC_PARAM_JPEG_S));
    pCap->mJpegParam.Qfactor = 70;
    nVbvBufSize = picWidth * picHeight * 3/2 * pCap->mJpegParam.Qfactor / 100;
    vbvThreshSize = nVbvBufSize * 7 / 10;
    if(nVbvBufSize > 16*1024*1024)
    {
        alogd("Be careful! vbvSize[%d]MB is too large, decrease to threshSize[%d]MB + 1MB", nVbvBufSize/(1024*1024), vbvThreshSize/(1024*1024));
        nVbvBufSize = vbvThreshSize + 1*1024*1024;
    }
    nVbvBufSize = AWALIGN(nVbvBufSize, 1024);

    memset(&pCap->mChnAttr, 0, sizeof(VENC_CHN_ATTR_S));
    pCap->mChnAttr.VeAttr.Type = PT_JPEG;

    if (pCap->mConfigPara.stitch_mode >= DMA_STITCH_2IN1_LINNER) {
        pCap->mChnAttr.VeAttr.mImageStitchingEnable = 1;
        alogd("stitch_mode: %d mImageStitchingEnable: %d\n", pCap->mConfigPara.stitch_mode, pCap->mChnAttr.VeAttr.mImageStitchingEnable);
    }

    if (pCap->mConfigPara.mOnline) {
        pCap->mChnAttr.VeAttr.AttrJpeg.bOnlineEnableInsertPicture = FALSE;
        pCap->mChnAttr.VeAttr.mOnlineEnable = 1;
        pCap->mChnAttr.VeAttr.mOnlineShareBufNum = 1;
        pCap->mChnAttr.VeAttr.mMultiSensorOnlineEnable = 1;
        alogd("takepic Online, online %d bufnum %d, online_enable_insert_picture:%d",
            pCap->mChnAttr.VeAttr.mOnlineEnable, pCap->mChnAttr.VeAttr.mOnlineShareBufNum,
            pCap->mChnAttr.VeAttr.AttrJpeg.bOnlineEnableInsertPicture);
    }
    pCap->mChnAttr.VeAttr.mVippID = pCap->mConfigPara.DevNum;
    pCap->mChnAttr.VeAttr.AttrJpeg.MaxPicWidth = 0;
    pCap->mChnAttr.VeAttr.AttrJpeg.MaxPicHeight = 0;
    pCap->mChnAttr.VeAttr.AttrJpeg.BufSize = nVbvBufSize;
    pCap->mChnAttr.VeAttr.AttrJpeg.mThreshSize = vbvThreshSize;
    pCap->mChnAttr.VeAttr.AttrJpeg.bByFrame = TRUE;
    pCap->mChnAttr.VeAttr.AttrJpeg.PicWidth = picWidth;
    pCap->mChnAttr.VeAttr.AttrJpeg.PicHeight = picHeight;
    pCap->mChnAttr.VeAttr.AttrJpeg.bSupportDCF = FALSE;
    pCap->mChnAttr.VeAttr.MaxKeyInterval = 1;
    pCap->mChnAttr.VeAttr.SrcPicWidth = pCap->mConfigPara.SrcWidth;
    pCap->mChnAttr.VeAttr.SrcPicHeight = pCap->mConfigPara.SrcHeight;
    pCap->mChnAttr.VeAttr.Field = VIDEO_FIELD_FRAME;
    pCap->mChnAttr.VeAttr.PixelFormat = pCap->mConfigPara.SrcFormat;
    pCap->mChnAttr.VeAttr.OutputFormat = pCap->mConfigPara.OutputFormat;
    pCap->mChnAttr.VeAttr.mColorSpace = pCap->mConfigPara.mColorSpace;
    alogd("pixfmt:0x%x, output_format:0x%x, colorSpace:0x%x", pCap->mChnAttr.VeAttr.PixelFormat, pCap->mChnAttr.VeAttr.OutputFormat, pCap->mChnAttr.VeAttr.mColorSpace);
    pCap->mChnAttr.EncppAttr.eEncppSharpSetting = pCap->mConfigPara.mEncppEnable?VencEncppSharp_FollowISPConfig:VencEncppSharp_Disable;
    alogd("vencChn:%d, EncppEnable:%d", pCap->mChn, pCap->mChnAttr.EncppAttr.eEncppSharpSetting);
    switch(pCap->mConfigPara.mEncodeRotate)
    {
        case 90:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_90;
            break;
        case 180:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_180;
            break;
        case 270:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_270;
            break;
        default:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_NONE;
            break;
    }
    alogd("rotate:%d", pCap->mChnAttr.VeAttr.Rotate);
    bool bSuccessFlag = false;
    if (pCap->Dev == 1) {
        pCap->mChn = 0;
    } else {
        pCap->mChn = 1;
    }

    while(pCap->mChn < VENC_MAX_CHN_NUM)
    {
        ret = AW_MPI_VENC_CreateChn(pCap->mChn, &pCap->mChnAttr);
        if(SUCCESS == ret)
        {
            bSuccessFlag = true;
            alogd("create venc channel[%d] success!", pCap->mChn);
            break;
        }
        else if(ERR_VENC_EXIST == ret)
        {
            alogd("venc channel[%d] is exist, find next!", pCap->mChn);
            pCap->mChn++;
        }
        else
        {
            aloge("fatal error! create venc channel[%d] ret[0x%x], find next!", pCap->mChn, ret);
            pCap->mChn++;
        }
    }
    if(false == bSuccessFlag)
    {
        pCap->mChn = MM_INVALID_CHN;
        aloge("fatal error! create venc channel fail!");
        result = FAILURE;
        goto _err0;
    }

    if (pCap->mChn == 0) {
        alogd("VencChn[%d] set ve freq %d MHz", pCap->mChn, pCap->mConfigPara.mVeFreq);
        AW_MPI_VENC_SetVEFreq(pCap->mChn, pCap->mConfigPara.mVeFreq);
    }

    if (pCap->mConfigPara.mHorizonFlipFlag)
    {
        AW_MPI_VENC_SetHorizonFlip(pCap->mChn, pCap->mConfigPara.mHorizonFlipFlag);
        alogd("set HorizonFlip %d", pCap->mConfigPara.mHorizonFlipFlag);
    }

    if (pCap->mConfigPara.mCropEnable)
    {
        VENC_CROP_CFG_S stCropCfg;
        memset(&stCropCfg, 0, sizeof(VENC_CROP_CFG_S));
        stCropCfg.bEnable = pCap->mConfigPara.mCropEnable;
        stCropCfg.Rect.X = pCap->mConfigPara.mCropRectX;
        stCropCfg.Rect.Y = pCap->mConfigPara.mCropRectY;
        stCropCfg.Rect.Width = pCap->mConfigPara.mCropRectWidth;
        stCropCfg.Rect.Height = pCap->mConfigPara.mCropRectHeight;
        AW_MPI_VENC_SetCrop(pCap->mChn, &stCropCfg);
        alogd("set Crop %d, [%d][%d][%d][%d]", stCropCfg.bEnable, stCropCfg.Rect.X, stCropCfg.Rect.Y, stCropCfg.Rect.Width, stCropCfg.Rect.Height);
    }

    MPPCallbackInfo cbInfo;
    cbInfo.cookie = (void*)pCap;
    cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
    AW_MPI_VENC_RegisterCallback(pCap->mChn, &cbInfo);
    AW_MPI_VENC_SetJpegParam(pCap->mChn, &pCap->mJpegParam);

    if (pCap->mConfigPara.mOnline) {
        MPP_CHN_S ViChn = {MOD_ID_VIU, pCap->Dev, pCap->Chn};
        MPP_CHN_S VeChn = {MOD_ID_VENC, 0, pCap->mChn};
        ret = AW_MPI_SYS_Bind(&ViChn, &VeChn);
        if (ret != SUCCESS)
        {
            aloge("fatal error! bind vi[%d-%d] ve chn[%d] fail! ret[0x%x]", \
                pCap->Dev, pCap->Chn, pCap->mChn, ret);
            return -1;
        }
        alogd("takepic Online, bind vi[%d-%d] ve chn[%d]", pCap->Dev, pCap->Chn, pCap->mChn);
    }
    else {
        AW_MPI_VENC_ForbidDiscardingFrame(pCap->mChn, TRUE);
    }

    VENC_IspVeLinkAttr stIspVeLinkAttr;
    memset(&stIspVeLinkAttr, 0, sizeof(VENC_IspVeLinkAttr));
    stIspVeLinkAttr.bEnableIsp2Ve = TRUE;
    stIspVeLinkAttr.bEnableVe2Isp = FALSE;
    stIspVeLinkAttr.nVipp = pCap->Dev;
    AW_MPI_VENC_EnableIspVeLink(pCap->mChn, &stIspVeLinkAttr);
    alogd("VencChn[%d] ispVeLink:%d-%d-%d", pCap->mChn, stIspVeLinkAttr.bEnableIsp2Ve, stIspVeLinkAttr.bEnableVe2Isp,
        stIspVeLinkAttr.nVipp);

    return result;
_err0:
    return result;
}

static int startJpegPicture(TakePicture_Cap_S *pCap)
{
    SampleTakePictureContext *pContext = (SampleTakePictureContext*)pCap->mpContext;

    //call mpi_venc to encode jpeg.
    int result = SUCCESS;
    ERRORTYPE ret;
    ERRORTYPE venc_ret = SUCCESS;
    unsigned int nVbvBufSize = 0;
    unsigned int vbvThreshSize = 0;
    unsigned int picWidth = pCap->mConfigPara.mJpegWidth;
    unsigned int picHeight = pCap->mConfigPara.mJpegHeight;
    unsigned int mPictureNum = 0;

    if (TAKE_PICTURE_MODE_NULL == pCap->mConfigPara.mTakePictureMode)
    {
        alogd("No photos mode.");
        return 0;
    }
    else if (TAKE_PICTURE_MODE_FAST == pCap->mConfigPara.mTakePictureMode)
    {
        mPictureNum = 1;
        alogd("start jpeg take one picture at once.");
    }
    else if (TAKE_PICTURE_MODE_CONTINUOUS == pCap->mConfigPara.mTakePictureMode)
    {
        mPictureNum = pCap->mConfigPara.mTakePictureNum;
        alogd("start jpeg continue to take %d pictures.", pCap->mConfigPara.mTakePictureNum);
    }
    else
    {
        aloge("fatal error, invalid TakePictureMode %d", pCap->mConfigPara.mTakePictureMode);
        return -1;
    }

    // calc vbv buf size and vbv threshold size
    unsigned int minVbvBufSize = picWidth * picHeight * 3/2;
    memset(&pCap->mJpegParam, 0, sizeof(VENC_PARAM_JPEG_S));
    pCap->mJpegParam.Qfactor = 70;
    nVbvBufSize = picWidth * picHeight * 3/2 * pCap->mJpegParam.Qfactor / 100;
    vbvThreshSize = nVbvBufSize * 7 / 10;
    if(nVbvBufSize > 16*1024*1024)
    {
        alogd("Be careful! vbvSize[%d]MB is too large, decrease to threshSize[%d]MB + 1MB", nVbvBufSize/(1024*1024), vbvThreshSize/(1024*1024));
        nVbvBufSize = vbvThreshSize + 1*1024*1024;
    }
    nVbvBufSize = AWALIGN(nVbvBufSize, 1024);

    memset(&pCap->mChnAttr, 0, sizeof(VENC_CHN_ATTR_S));
    pCap->mChnAttr.VeAttr.Type = PT_JPEG;

    pCap->mChnAttr.VeAttr.mVippID = pCap->mConfigPara.DevNum;
    pCap->mChnAttr.VeAttr.AttrJpeg.MaxPicWidth = 0;
    pCap->mChnAttr.VeAttr.AttrJpeg.MaxPicHeight = 0;
    pCap->mChnAttr.VeAttr.AttrJpeg.BufSize = nVbvBufSize;
    pCap->mChnAttr.VeAttr.AttrJpeg.mThreshSize = vbvThreshSize;
    pCap->mChnAttr.VeAttr.AttrJpeg.bByFrame = TRUE;
    pCap->mChnAttr.VeAttr.AttrJpeg.PicWidth = picWidth;
    pCap->mChnAttr.VeAttr.AttrJpeg.PicHeight = picHeight;
    pCap->mChnAttr.VeAttr.AttrJpeg.bSupportDCF = FALSE;
    pCap->mChnAttr.VeAttr.MaxKeyInterval = 1;
    pCap->mChnAttr.VeAttr.SrcPicWidth = pCap->mConfigPara.SrcWidth;
    pCap->mChnAttr.VeAttr.SrcPicHeight = pCap->mConfigPara.SrcHeight;
    pCap->mChnAttr.VeAttr.Field = VIDEO_FIELD_FRAME;
    pCap->mChnAttr.VeAttr.PixelFormat = pCap->mConfigPara.SrcFormat;
    pCap->mChnAttr.VeAttr.OutputFormat = pCap->mConfigPara.OutputFormat;
    pCap->mChnAttr.VeAttr.mColorSpace = pCap->mConfigPara.mColorSpace;
    alogd("pixfmt:0x%x, output_format:0x%x, colorSpace:0x%x", pCap->mChnAttr.VeAttr.PixelFormat, pCap->mChnAttr.VeAttr.OutputFormat, pCap->mChnAttr.VeAttr.mColorSpace);
    pCap->mChnAttr.EncppAttr.eEncppSharpSetting = pCap->mConfigPara.mEncppEnable?VencEncppSharp_FollowISPConfig:VencEncppSharp_Disable;
    alogd("vencChn:%d, EncppEnable:%d", pCap->mChn, pCap->mChnAttr.EncppAttr.eEncppSharpSetting);
    switch(pCap->mConfigPara.mEncodeRotate)
    {
        case 90:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_90;
            break;
        case 180:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_180;
            break;
        case 270:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_270;
            break;
        default:
            pCap->mChnAttr.VeAttr.Rotate = ROTATE_NONE;
            break;
    }
    alogd("rotate:%d", pCap->mChnAttr.VeAttr.Rotate);
    bool bSuccessFlag = false;
    pCap->mChn = 0;
    while(pCap->mChn < VENC_MAX_CHN_NUM)
    {
        ret = AW_MPI_VENC_CreateChn(pCap->mChn, &pCap->mChnAttr);
        if(SUCCESS == ret)
        {
            bSuccessFlag = true;
            alogd("create venc channel[%d] success!", pCap->mChn);
            break;
        }
        else if(ERR_VENC_EXIST == ret)
        {
            alogd("venc channel[%d] is exist, find next!", pCap->mChn);
            pCap->mChn++;
        }
        else
        {
            aloge("fatal error! create venc channel[%d] ret[0x%x], find next!", pCap->mChn, ret);
            pCap->mChn++;
        }
    }
    if(false == bSuccessFlag)
    {
        pCap->mChn = MM_INVALID_CHN;
        aloge("fatal error! create venc channel fail!");
        result = FAILURE;
        goto _err0;
    }

    if (pCap->mConfigPara.mHorizonFlipFlag)
    {
        AW_MPI_VENC_SetHorizonFlip(pCap->mChn, pCap->mConfigPara.mHorizonFlipFlag);
        alogd("set HorizonFlip %d", pCap->mConfigPara.mHorizonFlipFlag);
    }

    if (pCap->mConfigPara.mCropEnable)
    {
        VENC_CROP_CFG_S stCropCfg;
        memset(&stCropCfg, 0, sizeof(VENC_CROP_CFG_S));
        stCropCfg.bEnable = pCap->mConfigPara.mCropEnable;
        stCropCfg.Rect.X = pCap->mConfigPara.mCropRectX;
        stCropCfg.Rect.Y = pCap->mConfigPara.mCropRectY;
        stCropCfg.Rect.Width = pCap->mConfigPara.mCropRectWidth;
        stCropCfg.Rect.Height = pCap->mConfigPara.mCropRectHeight;
        AW_MPI_VENC_SetCrop(pCap->mChn, &stCropCfg);
        alogd("set Crop %d, [%d][%d][%d][%d]", stCropCfg.bEnable, stCropCfg.Rect.X, stCropCfg.Rect.Y, stCropCfg.Rect.Width, stCropCfg.Rect.Height);
    }

    MPPCallbackInfo cbInfo;
    cbInfo.cookie = (void*)pCap;
    cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
    AW_MPI_VENC_RegisterCallback(pCap->mChn, &cbInfo);

    AW_MPI_VENC_SetJpegParam(pCap->mChn, &pCap->mJpegParam);

    AW_MPI_VENC_ForbidDiscardingFrame(pCap->mChn, TRUE);

    VENC_IspVeLinkAttr stIspVeLinkAttr;
    memset(&stIspVeLinkAttr, 0, sizeof(VENC_IspVeLinkAttr));
    stIspVeLinkAttr.bEnableIsp2Ve = TRUE;
    stIspVeLinkAttr.bEnableVe2Isp = FALSE;
    stIspVeLinkAttr.nVipp = pCap->Dev;
    AW_MPI_VENC_EnableIspVeLink(pCap->mChn, &stIspVeLinkAttr);
    alogd("VencChn[%d] ispVeLink:%d-%d-%d", pCap->mChn, stIspVeLinkAttr.bEnableIsp2Ve, stIspVeLinkAttr.bEnableVe2Isp,
        stIspVeLinkAttr.nVipp);

    venc_ret = AW_MPI_VENC_StartRecvPic(pCap->mChn);
    if(SUCCESS != venc_ret)
    {
        aloge("fatal error:%x jpegEnc AW_MPI_VENC_StartRecvPic",venc_ret);
        result = FAILURE;
    }

    memset(&pCap->mExifInfo, 0, sizeof(VENC_EXIFINFO_S));
    time_t t;
    struct tm *tm_t;
    time(&t);
    tm_t = localtime(&t);
    snprintf((char*)pCap->mExifInfo.DateTime, MM_DATA_TIME_LENGTH, "%4d:%02d:%02d %02d:%02d:%02d",
        tm_t->tm_year+1900, tm_t->tm_mon+1, tm_t->tm_mday,
        tm_t->tm_hour, tm_t->tm_min, tm_t->tm_sec);

    if ((pCap->mConfigPara.mThumbWidth > 0) && (pCap->mConfigPara.mThumbHeight > 0))
    {
        pCap->mExifInfo.ThumbWidth = pCap->mConfigPara.mThumbWidth;
        pCap->mExifInfo.ThumbHeight = pCap->mConfigPara.mThumbHeight;
    }
    else
    {
        pCap->mExifInfo.ThumbWidth = 320;
        pCap->mExifInfo.ThumbHeight = 240;
        alogw("Warning: mThumbWidth[%d] or mThumbHeight[%d] config value invalid, use the default value: width[%d], height[%d]",
            pCap->mConfigPara.mThumbWidth, pCap->mConfigPara.mThumbHeight,
            pCap->mExifInfo.ThumbWidth, pCap->mExifInfo.ThumbHeight);
    }

    if ((pCap->mConfigPara.mThumbQuality >= 20) && (pCap->mConfigPara.mThumbQuality <= 100))
    {
        pCap->mExifInfo.thumb_quality = pCap->mConfigPara.mThumbQuality;
    }
    else
    {
        pCap->mExifInfo.thumb_quality = 60; // use default value
        alogw("Warning: thumb quality config value[%d] out of range[20, 100], use the default value[%d]",
            pCap->mConfigPara.mThumbQuality, pCap->mExifInfo.thumb_quality);
    }
    pCap->mExifInfo.Orientation = 0;
    //pCap->mExifInfo.fr32FNumber = FRACTION32(10, 26);
    pCap->mExifInfo.FNumber.num = 26;
    pCap->mExifInfo.FNumber.den = 10;
    pCap->mExifInfo.MeteringMode = METERING_MODE_AVERAGE;
    //pCap->mExifInfo.fr32FocalLength = FRACTION32(100, 228);
    pCap->mExifInfo.FocalLength.num = 228;
    pCap->mExifInfo.FocalLength.den = 100;
    pCap->mExifInfo.WhiteBalance = 0;
    pCap->mExifInfo.FocalLengthIn35mmFilm = 18;
    pCap->mExifInfo.resolution_x.num = 12;
    pCap->mExifInfo.resolution_x.den = 1;
    pCap->mExifInfo.resolution_y.num = 12;
    pCap->mExifInfo.resolution_y.den = 1;
    strcpy((char*)pCap->mExifInfo.ImageName, "aw-photo");
    AW_MPI_VENC_SetJpegExifInfo(pCap->mChn, &pCap->mExifInfo);

    alogd("start jpeg take picture");

    return result;

_err0:
    return result;
}

static int saveJpegPicture(TakePicture_Cap_S *pCap, VIDEO_FRAME_INFO_S *pFrameInfo, int jpegTestCnt, int continuousPictureCnt)
{
    SampleTakePictureContext *pContext = (SampleTakePictureContext*)pCap->mpContext;

    //call mpi_venc to encode jpeg.
    int result = SUCCESS;
    ERRORTYPE ret;

    pCap->mCurFrameId = pFrameInfo->mId;

    AW_MPI_VENC_SendFrame(pCap->mChn, pFrameInfo, 0);
    //cdx_sem_down(&mSemFrameBack);
    ret = cdx_sem_down_timedwait(&pCap->mSemFrameBack, 10*1000);
    if(ret != 0)
    {
        aloge("fatal error! jpeg encode error[0x%x]", ret);
        result = FAILURE;
    }

    ret = AW_MPI_VENC_GetStream(pCap->mChn, &pCap->mOutStream, 1000);
    if(ret != SUCCESS)
    {
        aloge("fatal error! why get stream fail?");
        result = FAILURE;
    }
    else
    {
        AW_MPI_VENC_GetJpegThumbBuffer(pCap->mChn, &pCap->mJpegThumbBuf);
        if (1 == pCap->mConfigPara.mThumbSaveFlag)
        {
            char strThumbFilePath[MAX_FILE_PATH_SIZE];
            snprintf(strThumbFilePath, MAX_FILE_PATH_SIZE, "%s/pic[%d][%d]_ths.jpg", \
                    pCap->mConfigPara.mStoreDirectory, jpegTestCnt, continuousPictureCnt);
            FILE *thumb_fdpic = fopen(strThumbFilePath, "wb");
            if (NULL != thumb_fdpic)
            {
                if ((NULL != pCap->mJpegThumbBuf.ThumbAddrVir[0]) && (pCap->mJpegThumbBuf.ThumbLen[0] > 0))
                {
                    fwrite(pCap->mJpegThumbBuf.ThumbAddrVir[0], 1, pCap->mJpegThumbBuf.ThumbLen[0], thumb_fdpic);
                    alogd("thumbAddrVir[0]=[%p], length[0]=[%d]", pCap->mJpegThumbBuf.ThumbAddrVir[0], pCap->mJpegThumbBuf.ThumbLen[0]);
                }
                if ((NULL != pCap->mJpegThumbBuf.ThumbAddrVir[1]) && (pCap->mJpegThumbBuf.ThumbLen[1] > 0))
                {
                    fwrite(pCap->mJpegThumbBuf.ThumbAddrVir[1], 1, pCap->mJpegThumbBuf.ThumbLen[1], thumb_fdpic);
                    alogd("thumbAddrVir[1]=[%p], length[1]=[%d]", pCap->mJpegThumbBuf.ThumbAddrVir[1], pCap->mJpegThumbBuf.ThumbLen[1]);
                }
                alogd("store thumbnail jpeg in file[%s]", strThumbFilePath);
                fclose(thumb_fdpic);
            }
            else
            {
                aloge("fatal error! open file[%s] fail! errno(%d)", strThumbFilePath, errno);
            }
        }

        //make file name, e.g., /mnt/extsd/pic[0].jpg
        char strFilePath[MAX_FILE_PATH_SIZE];
        snprintf(strFilePath, MAX_FILE_PATH_SIZE, "%s/pic[%d][%d].jpg", pContext->privCap[0][0].mConfigPara.mStoreDirectory, jpegTestCnt, continuousPictureCnt);

        FILE *fpPic = fopen(strFilePath, "wb");
        if(fpPic != NULL)
        {
            if(pCap->mOutStream.mpPack[0].mpAddr0 != NULL && pCap->mOutStream.mpPack[0].mLen0 > 0)
            {
                fwrite(pCap->mOutStream.mpPack[0].mpAddr0, 1, pCap->mOutStream.mpPack[0].mLen0, fpPic);
                alogd("virAddr0=[%p], length=[%d]", pCap->mOutStream.mpPack[0].mpAddr0, pCap->mOutStream.mpPack[0].mLen0);
            }
            if(pCap->mOutStream.mpPack[0].mpAddr1 != NULL && pCap->mOutStream.mpPack[0].mLen1 > 0)
            {
                fwrite(pCap->mOutStream.mpPack[0].mpAddr1, 1, pCap->mOutStream.mpPack[0].mLen1, fpPic);
                alogd("virAddr1=[%p], length=[%d]", pCap->mOutStream.mpPack[0].mpAddr1, pCap->mOutStream.mpPack[0].mLen1);
            }
            if(pCap->mOutStream.mpPack[0].mpAddr2 != NULL && pCap->mOutStream.mpPack[0].mLen2 > 0)
            {
                fwrite(pCap->mOutStream.mpPack[0].mpAddr2, 1, pCap->mOutStream.mpPack[0].mLen2, fpPic);
                alogd("virAddr2=[%p], length=[%d]", pCap->mOutStream.mpPack[0].mpAddr2, pCap->mOutStream.mpPack[0].mLen2);
            }
            //fsync(fpPic);
            fclose(fpPic);
            alogd("store jpeg in file[%s]", strFilePath);
        }
        else
        {
            aloge("fatal error! open file[%s] fail! errno(%d)", strFilePath, errno);
        }
    }

    ret = AW_MPI_VENC_ReleaseStream(pCap->mChn, &pCap->mOutStream);
    if(ret != SUCCESS)
    {
        aloge("fatal error! why release stream fail(0x%x)?", ret);
        result = FAILURE;
    }

    return result;
}

static int stopJpegPicture(TakePicture_Cap_S *pCap)
{
    int result = SUCCESS;

    AW_MPI_VENC_StopRecvPic(pCap->mChn);
    //can't reset channel now, because in non-tunnel mode, mpi_venc will force release out frames, but we don't want
    //those out frames to be released before we return them.
    //AW_MPI_VENC_ResetChn(mChn);
    AW_MPI_VENC_DestroyChn(pCap->mChn);
    pCap->mChn = MM_INVALID_CHN;

    alogd("stop jpeg take picture");

    return result;
}

static void *offlineTakePictureThread(void *pArg)
{
    VI_DEV ViDev;
    VI_CHN ViCh;
    int ret = 0;
    int frm_cnt = 0;
    char isRunFlag = 1;

    // take pictures
    uint64_t mContinuousPictureStartTime = 0;   //unit:ms, start continuousPicture time.
    uint64_t mContinuousPictureLast = 0;    //unit:ms, next picture time.
    uint64_t mContinuousPictureInterval = 0;   //unit:ms
    int mJpegTestCnt = 0;
    int mContinuousPictureCnt = 0;

    TakePicture_Cap_S *pCap = (TakePicture_Cap_S *)pArg;
    SampleTakePictureContext *pContext = (SampleTakePictureContext*)pCap->mpContext;
    ViDev = pCap->Dev;
    ViCh = pCap->Chn;
    alogd("Cap threadid=0x%lx, ViDev = %d, ViCh = %d", pCap->thid, ViDev, ViCh);


    if (TAKE_PICTURE_MODE_CONTINUOUS == pCap->mConfigPara.mTakePictureMode)
    {
        ret = startJpegPicture(pCap);
        if (0 != ret)
        {
            aloge("fatal error, startJpegPicture failed!");
            return NULL;
        }
    }
    while (isRunFlag)
    {
        // vi get frame
        if ((ret = AW_MPI_VI_GetFrame(ViDev, ViCh, &pCap->pstFrameInfo, pCap->s32MilliSec)) != 0)
        {
            // printf("VI Get Frame failed!\n");
            continue ;
        }
        frm_cnt++;
        if (frm_cnt % 60 == 0)
        {
            time_t now;
            struct tm *timenow;
            time(&now);
            timenow = localtime(&now);
            alogd("Cap threadid=0x%lx, ViDev=%d,VirVi=%d,mpts=%lld; local time is %s", pCap->thid, ViDev, ViCh, pCap->pstFrameInfo.VFrame.mpts,asctime(timenow));
        }

        // take pictures
        if (TAKE_PICTURE_MODE_FAST == pCap->mConfigPara.mTakePictureMode)
        {
            bool bPermit = false;
            if (0 == mContinuousPictureStartTime)
            {
                mContinuousPictureStartTime = CDX_GetSysTimeUsMonotonic()/1000;
                mContinuousPictureLast = mContinuousPictureStartTime;
                mContinuousPictureInterval = pCap->mConfigPara.mTakePictureInterval;
                bPermit = true;
            }
            else
            {
                if(mContinuousPictureInterval <= 0)
                {
                    bPermit = true;
                }
                else
                {
                    uint64_t nCurTime = CDX_GetSysTimeUsMonotonic()/1000;
                    if(nCurTime >= mContinuousPictureLast + mContinuousPictureInterval)
                    {
                        alogd("capture picture, curTm[%lld]ms, [%lld][%lld]", nCurTime, mContinuousPictureLast, mContinuousPictureInterval);
                        bPermit = true;
                    }
                }
            }
            if(bPermit)
            {
                ret = startJpegPicture(pCap);
                if (ret != 0)
                {
                    aloge("fatal error, startJpegPicture failed!");
                }
                saveJpegPicture(pCap, &pCap->pstFrameInfo, mJpegTestCnt, 0);
                stopJpegPicture(pCap);
                mJpegTestCnt++;
                mContinuousPictureLast += mContinuousPictureInterval;
                if (mJpegTestCnt >= pCap->mConfigPara.mTakePictureNum)
                {
                    alogd("one shot mode test end, take %d pictures", pCap->mConfigPara.mTakePictureNum);
                    isRunFlag = 0;
                }
            }
        }
        else if (TAKE_PICTURE_MODE_CONTINUOUS == pCap->mConfigPara.mTakePictureMode)
        {
            bool bPermit = false;
            if (0 == mContinuousPictureStartTime)
            {
                mContinuousPictureStartTime = CDX_GetSysTimeUsMonotonic()/1000;
                mContinuousPictureLast = mContinuousPictureStartTime;
                mContinuousPictureInterval = pCap->mConfigPara.mTakePictureInterval;
                mContinuousPictureCnt = 0;
                bPermit = true;
                alogd("start continous picture, will take [%d]pics, interval[%llu]ms, curTm[%lld]ms",
                    pCap->mConfigPara.mTakePictureNum, mContinuousPictureInterval, mContinuousPictureLast);
            }
            else
            {
                if(mContinuousPictureInterval <= 0)
                {
                    bPermit = true;
                }
                else
                {
                    uint64_t nCurTime = CDX_GetSysTimeUsMonotonic()/1000;
                    if(nCurTime >= mContinuousPictureLast + mContinuousPictureInterval)
                    {
                        alogd("capture picture, curTm[%lld]ms, [%lld][%lld]", nCurTime, mContinuousPictureLast, mContinuousPictureInterval);
                        bPermit = true;
                    }
                }
            }
            if(bPermit)
            {
                saveJpegPicture(pCap, &pCap->pstFrameInfo, 0, mContinuousPictureCnt);
                mContinuousPictureCnt++;
                if (mContinuousPictureCnt >= pCap->mConfigPara.mTakePictureNum)
                {
                    alogd("continuous shooting mode test end, take %d pictures", pCap->mConfigPara.mTakePictureNum);
                    isRunFlag = 0;
                }
                else
                {
                    mContinuousPictureLast = mContinuousPictureStartTime + mContinuousPictureCnt * mContinuousPictureInterval;
                }
            }
        }
        else
        {
            aloge("fatal error! any other take picture mode[0x%x]?", pCap->mConfigPara.mTakePictureMode);
        }

        // vi release frame
        AW_MPI_VI_ReleaseFrame(ViDev, ViCh, &pCap->pstFrameInfo);
    }

    if (TAKE_PICTURE_MODE_CONTINUOUS == pCap->mConfigPara.mTakePictureMode)
    {
        stopJpegPicture(pCap);
    }

    return NULL;
}

static unsigned int getSysTickMs()
{
    unsigned int ms = 0;
    struct timeval tv;
    gettimeofday(&tv,NULL);
    ms = tv.tv_sec*1000 + tv.tv_usec / 1000;
    return ms;
}

static void *onlineTakePictureThread(void *pArg)
{
    TakePicture_Cap_S *pCap = (TakePicture_Cap_S *)pArg;
    SampleTakePictureContext *pContext = (SampleTakePictureContext*)pCap->mpContext;
    ERRORTYPE venc_ret = SUCCESS;
    ERRORTYPE ret = 0;
    char isRunFlag = 1;
    unsigned int cur_time = 0;
    static int count = 0;

    alogd("AW_MPI_VENC_StartRecvPic\n");
    venc_ret = AW_MPI_VENC_StartRecvPic(pCap->mChn);
    if(SUCCESS != venc_ret)
    {
        aloge("fatal error:%x jpegEnc AW_MPI_VENC_StartRecvPic",venc_ret);
        ret = FAILURE;
    }

    cur_time = getSysTickMs();

    while (isRunFlag)
    {
        if (getSysTickMs() >= cur_time + 5 * 1000)
        {
            cur_time = getSysTickMs();
            alogd("VeChn[%d] enable Online TakePicture", pCap->mChn);
            AW_MPI_VENC_EnableOnlineTakePicture(pCap->mChn, TRUE);

            VENC_STREAM_S venc_stream;
            VENC_PACK_S pack;
            memset(&venc_stream, 0, sizeof(venc_stream));
            memset(&pack, 0, sizeof(pack));
            venc_stream.mPackCount = 1;
            venc_stream.mpPack = &pack;

            ret = AW_MPI_VENC_GetStream(pCap->mChn, &venc_stream, 1000);
            if (ret != SUCCESS)
            {
                aloge("fatal error! VeChn%d why get stream fail?", pCap->mChn);
            }
            else
            {
                char strFilePath[MAX_FILE_PATH_SIZE];
                snprintf(strFilePath, MAX_FILE_PATH_SIZE, "%s/video%d_pic_%d.jpg", pCap->mConfigPara.mStoreDirectory, pCap->Dev, count);
                FILE *fpPic = fopen(strFilePath, "wb");
                if(fpPic != NULL)
                {
                    if(venc_stream.mpPack[0].mpAddr0 != NULL && venc_stream.mpPack[0].mLen0 > 0)
                        fwrite(venc_stream.mpPack[0].mpAddr0, 1, venc_stream.mpPack[0].mLen0, fpPic);
                    if(venc_stream.mpPack[0].mpAddr1 != NULL && venc_stream.mpPack[0].mLen1 > 0)
                        fwrite(venc_stream.mpPack[0].mpAddr1, 1, venc_stream.mpPack[0].mLen1, fpPic);
                    if(venc_stream.mpPack[0].mpAddr2 != NULL && venc_stream.mpPack[0].mLen2 > 0)
                        fwrite(venc_stream.mpPack[0].mpAddr2, 1, venc_stream.mpPack[0].mLen2, fpPic);
                    fclose(fpPic);
                    alogd("VeChn%d store jpeg in file[%s]", pCap->mChn, strFilePath);
                    count++;
                }
                else
                {
                    aloge("fatal error! VeChn%d open file[%s] fail! errno(%d)", pCap->mChn, strFilePath, errno);
                }

                if (count >= pCap->mConfigPara.mTakePictureNum)
                {
                    alogd("one shot mode test end, take %d pictures", pCap->mConfigPara.mTakePictureNum);
                    isRunFlag = 0;
                }
            }

            ret = AW_MPI_VENC_ReleaseStream(pCap->mChn, &venc_stream);
            if (ret != SUCCESS)
            {
                aloge("fatal error! VeChn%d why release stream fail(0x%x)?", pCap->mChn, ret);
            }
        }
        else
        {
            usleep(10*1000);
        }
    }

    stopJpegPicture(pCap);

    return NULL;
}

static int initVirVi_Cap_S(TakePicture_Cap_S *pThiz)
{
    cdx_sem_init(&pThiz->mSemFrameBack, 0);
    VENC_PACK_S *pEncPack = (VENC_PACK_S*)malloc(sizeof(VENC_PACK_S));
    memset(pEncPack, 0, sizeof(VENC_PACK_S));
    pThiz->mOutStream.mpPack = pEncPack;
    pThiz->mOutStream.mPackCount = 1;
    return 0;
}

static int destroyVirVi_Cap_S(TakePicture_Cap_S *pThiz)
{
    free(pThiz->mOutStream.mpPack);
    pThiz->mOutStream.mpPack = NULL;
    pThiz->mOutStream.mPackCount = 0;
    cdx_sem_deinit(&pThiz->mSemFrameBack);
    return 0;
}

int main(int argc, char *argv[])
{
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
    int ret = 0,result = 0;
    int vipp_dev = 0, virvi_chn = 0;
    alogd("Sample takePicture buile time = %s, %s.\r\n", __DATE__, __TIME__);
    SampleTakePictureContext *pContext = (SampleTakePictureContext*)malloc(sizeof(SampleTakePictureContext));
    if (NULL == pContext)
    {
        aloge("fatal error, malloc failed! size %d", sizeof(SampleTakePictureContext));
        result = -1;
        goto _exit;
    }
    memset(pContext, 0, sizeof(SampleTakePictureContext));

    char *pConfigFilePath;
    if (argc > 1)
    {
        if(ParseCmdLine(argc, argv, &pContext->mCmdLinePara) != 0)
        {
            aloge("fatal error! command line param is wrong, exit!");
            result = -1;
            goto _exit;
        }

        if(strlen(pContext->mCmdLinePara.mConfigFilePath) > 0)
        {
            pConfigFilePath = pContext->mCmdLinePara.mConfigFilePath;
        }
        else
        {
            pConfigFilePath = DEFAULT_SAMPLE_VIRVI_CONF_PATH;
        }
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
        goto _exit;
    }

    printf("======================================.\n");
    system("cat /proc/meminfo | grep Committed_AS");
    printf("======================================.\n");
    /* start mpp systerm */
    MPP_SYS_CONF_S mSysConf;
    memset(&mSysConf, 0, sizeof(MPP_SYS_CONF_S));
    mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&mSysConf);
    ret = AW_MPI_SYS_Init();
    if (ret < 0)
    {
        aloge("sys Init failed!");
        result = -1;
        goto _exit;
    }

    for (vipp_dev = 0; vipp_dev < TAKE_PICTURE_CHN; vipp_dev++)
    {
        initVirVi_Cap_S(&pContext->privCap[vipp_dev][virvi_chn]);
        alogd("mConfigPara.DevNum = %d\n", pContext->privCap[vipp_dev][virvi_chn].mConfigPara.DevNum);
        pContext->privCap[vipp_dev][virvi_chn].Dev = pContext->privCap[vipp_dev][virvi_chn].mConfigPara.DevNum;
        pContext->privCap[vipp_dev][virvi_chn].Chn = virvi_chn;
        pContext->privCap[vipp_dev][virvi_chn].s32MilliSec = 5000;  // 2000;
        pContext->privCap[vipp_dev][virvi_chn].mpContext = (void*)pContext;

        prepare(&pContext->privCap[vipp_dev][virvi_chn], &pContext->privCap[vipp_dev][virvi_chn].mConfigPara);
        ret = hal_virvi_start(pContext->privCap[vipp_dev][virvi_chn].mConfigPara.DevNum, virvi_chn, NULL); /* For H264 */
        if(ret != 0)
        {
            aloge("virvi start failed!");
            result = -1;
            goto _exit;
        }
        pContext->privCap[vipp_dev][virvi_chn].thid = 0;
        if (pContext->privCap[vipp_dev][virvi_chn].mConfigPara.mOnline)
        {
            configVencChnAttr(&pContext->privCap[vipp_dev][virvi_chn]);
            ret = pthread_create(&pContext->privCap[vipp_dev][virvi_chn].thid, NULL, onlineTakePictureThread, (void *)&pContext->privCap[vipp_dev][virvi_chn]);
        } else {
            ret = pthread_create(&pContext->privCap[vipp_dev][virvi_chn].thid, NULL, offlineTakePictureThread, (void *)&pContext->privCap[vipp_dev][virvi_chn]);
        }
        if (ret < 0)
        {
            alogd("pthread_create failed, Dev[%d], Chn[%d].\n", pContext->privCap[vipp_dev][virvi_chn].Dev, pContext->privCap[vipp_dev][virvi_chn].Chn);
            continue;
        }
        else
        {
            alogd("vipp[%d]virChn[%d]: get csi frame thread id=[0x%lx]", vipp_dev, virvi_chn, pContext->privCap[vipp_dev][virvi_chn].thid);
        }
    }

    for (vipp_dev = 0; vipp_dev < TAKE_PICTURE_CHN; vipp_dev++)
    {
        pthread_join(pContext->privCap[vipp_dev][virvi_chn].thid, NULL);
    }

    for (vipp_dev = 0; vipp_dev < TAKE_PICTURE_CHN; vipp_dev++)
    {
        ret = hal_virvi_end(pContext->privCap[vipp_dev][virvi_chn].mConfigPara.DevNum, virvi_chn);
        if(ret != 0)
        {
            aloge("virvi end failed!");
            result = -1;
            goto _exit;
        }
        destroyVirVi_Cap_S(&pContext->privCap[vipp_dev][virvi_chn]);

        AW_MPI_VI_DisableVipp(pContext->privCap[vipp_dev][virvi_chn].mConfigPara.DevNum);
#if ISP_RUN
        if (pContext->privCap[vipp_dev][virvi_chn].mConfigPara.IspDev >= 0)
        {
            AW_MPI_ISP_Stop(pContext->privCap[vipp_dev][virvi_chn].mConfigPara.IspDev);
            if (pContext->privCap[vipp_dev][virvi_chn].mConfigPara.stitch_mode > DMA_STITCH_NONE)
            {
                AW_MPI_ISP_Stop(pContext->privCap[vipp_dev][virvi_chn].mConfigPara.ViStitchIspChannelId);
            }
        }
#endif
        AW_MPI_VI_DestroyVipp(pContext->privCap[vipp_dev][virvi_chn].mConfigPara.DevNum);
    }

    /* exit mpp systerm */
    ret = AW_MPI_SYS_Exit();
    if (ret < 0)
    {
        aloge("sys exit failed!");
        result = -1;
    }

    if (pContext)
    {
        free(pContext);
    }

_exit:
    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    log_quit();
    return result;
}
