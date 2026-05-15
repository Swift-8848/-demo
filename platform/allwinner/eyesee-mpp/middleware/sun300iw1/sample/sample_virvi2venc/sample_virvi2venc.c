/******************************************************************************
  Copyright (C), 2001-2016, Allwinner Tech. Co., Ltd.
 ******************************************************************************
  File Name     :
  Version       : Initial Draft
  Author        : Allwinner BU3-PD2 Team
  Created       : 2016/11/4
  Last Modified :
  Description   :
  Function List :
  History       :
******************************************************************************/

//#define LOG_NDEBUG 0
#define LOG_TAG "SampleVirvi2Venc"

#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/prctl.h>
#include <pthread.h>
#include "plat_log.h"
#include <mm_common.h>
#include <mpi_videoformat_conversion.h>
#include <mpi_region.h>
#include <mpi_vi_private.h>
#include "sample_virvi2venc.h"
#include "sample_virvi2venc_config.h"
#include "../common/sample_common_venc.h"

#define ISP_RUN (1)
#define TEST_QUICK_OUTPUT_I_FRAME (0)

static SAMPLE_VIRVI2VENC_S *gpVirvi2VencData = NULL;


static unsigned int getSysTickMs()
{
    unsigned int ms = 0;
    struct timeval tv;
    gettimeofday(&tv,NULL);
    ms = tv.tv_sec*1000 + tv.tv_usec/1000;
    return ms;
}

static void handle_exit(int signo)
{
    alogd("user want to exit!");
    if(NULL != gpVirvi2VencData)
    {
        cdx_sem_up(&gpVirvi2VencData->mSemExit);
    }
}

static ERRORTYPE InitVirvi2VencData(SAMPLE_VIRVI2VENC_S *pContext)
{
    if (pContext == NULL)
    {
        aloge("malloc struct fail");
        return FAILURE;
    }
    memset(pContext, 0, sizeof(SAMPLE_VIRVI2VENC_S));
    pContext->mVeChn = MM_INVALID_CHN;
    pContext->mViChn = MM_INVALID_CHN;
    pContext->mViDev = MM_INVALID_DEV;

    return SUCCESS;
}

static ERRORTYPE parseCmdLine(SAMPLE_VIRVI2VENC_S *pContext, int argc, char** argv)
{
    ERRORTYPE ret = FAILURE;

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
              if (strlen(*argv) >= MAX_FILE_PATH_LEN)
              {
                 aloge("fatal error! file path[%s] too long:!", *argv);
              }

              strncpy(pContext->mCmdLinePara.mConfigFilePath, *argv, MAX_FILE_PATH_LEN-1);
              pContext->mCmdLinePara.mConfigFilePath[MAX_FILE_PATH_LEN-1] = '\0';
          }
       }
       else if(!strcmp(*argv, "-h"))
       {
            printf("CmdLine param:\n"
                "\t-path /home/sample_vi2venc2muxer.conf\n");
            break;
       }
       else if (*argv)
       {
          argv++;
       }
    }

    return ret;
}

static ERRORTYPE loadConfigPara(SAMPLE_VIRVI2VENC_S *pContext, const char *conf_path)
{
    int ret = 0;
    char *ptr = NULL;    

    if (conf_path != NULL)
    {
        CONFPARSER_S mConf;
        memset(&mConf, 0, sizeof(CONFPARSER_S));
        ret = createConfParser(conf_path, &mConf);
        if (ret < 0)
        {
            aloge("load conf fail");
            return FAILURE;
        }

        pContext->mConfigPara.mVippDev = GetConfParaInt(&mConf, CFG_VIPP_DEV_ID, 0);
        pContext->mConfigPara.mVeChn = GetConfParaInt(&mConf, CFG_VENC_CH_ID, 0);
        alogd("vippDev: %d, veChn: %d", pContext->mConfigPara.mVippDev, pContext->mConfigPara.mVeChn);

        pContext->mConfigPara.srcWidth = GetConfParaInt(&mConf, CFG_SRC_WIDTH, 0);
        pContext->mConfigPara.srcHeight = GetConfParaInt(&mConf, CFG_SRC_HEIGHT, 0);
        alogd("srcWidth: %d, srcHeight: %d", pContext->mConfigPara.srcWidth, pContext->mConfigPara.srcHeight);

        pContext->mConfigPara.mSrcFrameRate = GetConfParaInt(&mConf, CFG_SRC_FRAMERATE, 0);

        pContext->mConfigPara.dstWidth = GetConfParaInt(&mConf, CFG_DST_VIDEO_WIDTH, 0);
        pContext->mConfigPara.dstHeight = GetConfParaInt(&mConf, CFG_DST_VIDEO_HEIGHT, 0);
        alogd("dstWidth: %d, dstHeight: %d", pContext->mConfigPara.dstWidth, pContext->mConfigPara.dstHeight);

        ptr = (char *)GetConfParaString(&mConf, CFG_SRC_PIXFMT, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "nv21"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
            }
            else if (!strcmp(ptr, "yv12"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YVU_PLANAR_420;
            }
            else if (!strcmp(ptr, "nv12"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
            }
            else if (!strcmp(ptr, "yu12"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_PLANAR_420;
            }
            else if (!strcmp(ptr, "nv61"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_422;
            }
            else if (!strcmp(ptr, "nv16"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_422;
            }
            /* aw compression format */
            else if (!strcmp(ptr, "aw_lbc_2_0x"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_AW_LBC_2_0X;
            }
            else if (!strcmp(ptr, "aw_lbc_2_5x"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_AW_LBC_2_5X;
            }
            else if (!strcmp(ptr, "aw_lbc_1_5x"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_AW_LBC_1_5X;
            }
            else if (!strcmp(ptr, "aw_lbc_1_0x"))
            {
                pContext->mConfigPara.srcPixFmt = MM_PIXEL_FORMAT_YUV_AW_LBC_1_0X;
            }
            else
            {
                aloge("fatal error! wrong src pixfmt:%s", ptr);
                alogw("use the default pixfmt %d", pContext->mConfigPara.srcPixFmt);
            }
        }

        ptr = (char *)GetConfParaString(&mConf, CFG_COLOR_SPACE, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "jpeg"))
            {
                pContext->mConfigPara.mColorSpace = V4L2_COLORSPACE_JPEG;
            }
            else if (!strcmp(ptr, "rec709"))
            {
                pContext->mConfigPara.mColorSpace = V4L2_COLORSPACE_REC709;
            }
            else if (!strcmp(ptr, "rec709_part_range"))
            {
                pContext->mConfigPara.mColorSpace = V4L2_COLORSPACE_REC709_PART_RANGE;
            }
            else
            {
                aloge("fatal error! wrong color space:%s", ptr);
                pContext->mConfigPara.mColorSpace = V4L2_COLORSPACE_JPEG;
            }
        }

        alogd("srcPixFmt=%d, ColorSpace=%d", pContext->mConfigPara.srcPixFmt, pContext->mConfigPara.mColorSpace);

        pContext->mConfigPara.mSaturationChange = GetConfParaInt(&mConf, CFG_SATURATION_CHANGE, 0);
        alogd("SaturationChange=%d", pContext->mConfigPara.mSaturationChange);
        
        ptr = (char *)GetConfParaString(&mConf, CFG_DST_VIDEO_FILE_STR, NULL);
        if (ptr != NULL)
        {
            strcpy(pContext->mConfigPara.dstVideoFile, ptr);
        }

        pContext->mConfigPara.mVbrOptEnable = GetConfParaInt(&mConf, CFG_VBR_OPT_ENABLE, 0);
        pContext->mConfigPara.mVbrOptRcPriority = GetConfParaInt(&mConf, CFG_VbrOptRcPriority, -1);
        pContext->mConfigPara.mVbrOptRcQualityLevel = GetConfParaInt(&mConf, CFG_VbrOptRcQualityLevel, -1);

        pContext->mConfigPara.mVideoFrameRate = GetConfParaInt(&mConf, CFG_DST_VIDEO_FRAMERATE, 0);
        pContext->mConfigPara.mViBufferNum = GetConfParaInt(&mConf, CFG_DST_VI_BUFFER_NUM, 0);
        pContext->mConfigPara.mVideoBitRate = GetConfParaInt(&mConf, CFG_DST_VIDEO_BITRATE, 0);

        pContext->mConfigPara.mProductMode = GetConfParaInt(&mConf, CFG_PRODUCT_MODE, 0);
        //pContext->mConfigPara.mSensorType = GetConfParaInt(&mConf, CFG_SENSOR_TYPE, 0);
        pContext->mConfigPara.mKeyFrameInterval = GetConfParaInt(&mConf, CFG_KEY_FRAME_INTERVAL, 0);
        pContext->mConfigPara.mRcMode = GetConfParaInt(&mConf, CFG_RC_MODE, 0);
        pContext->mConfigPara.mInitQp = GetConfParaInt(&mConf, CFG_INIT_QP, 0);
        pContext->mConfigPara.mMinIQp = GetConfParaInt(&mConf, CFG_MIN_I_QP, 0);
        pContext->mConfigPara.mMaxIQp = GetConfParaInt(&mConf, CFG_MAX_I_QP, 0);
        pContext->mConfigPara.mMinPQp = GetConfParaInt(&mConf, CFG_MIN_P_QP, 0);
        pContext->mConfigPara.mMaxPQp = GetConfParaInt(&mConf, CFG_MAX_P_QP, 0);
        pContext->mConfigPara.mEnMbQpLimit = GetConfParaInt(&mConf, CFG_MB_QP_LIMIT, 0);
        pContext->mConfigPara.mMovingTh = GetConfParaInt(&mConf, CFG_MOVING_TH, 0);
        pContext->mConfigPara.mQuality = GetConfParaInt(&mConf, CFG_QUALITY, 0);
        pContext->mConfigPara.mPBitsCoef = GetConfParaInt(&mConf, CFG_P_BITS_COEF, 0);
        pContext->mConfigPara.mIBitsCoef = GetConfParaInt(&mConf, CFG_I_BITS_COEF, 0);
        pContext->mConfigPara.mGopMode = GetConfParaInt(&mConf, CFG_GOP_MODE, 0);
        pContext->mConfigPara.mGopSize = GetConfParaInt(&mConf, CFG_GOP_SIZE, 0);
        pContext->mConfigPara.mAdvancedRef_Base = GetConfParaInt(&mConf, CFG_AdvancedRef_Base, 0);
        pContext->mConfigPara.mAdvancedRef_Enhance = GetConfParaInt(&mConf, CFG_AdvancedRef_Enhance, 0);
        pContext->mConfigPara.mAdvancedRef_RefBaseEn = GetConfParaInt(&mConf, CFG_AdvancedRef_RefBaseEn, 0);
        pContext->mConfigPara.mEnableFastEnc = GetConfParaInt(&mConf, CFG_FAST_ENC, 0);
        pContext->mConfigPara.mbEnableSmart = GetConfParaBoolean(&mConf, CFG_ENABLE_SMART, 0);
        pContext->mConfigPara.mSVCLayer = GetConfParaInt(&mConf, CFG_SVC_LAYER, 0);
        pContext->mConfigPara.mEncodeRotate = GetConfParaInt(&mConf, CFG_ENCODE_ROTATE, 0);

        pContext->mConfigPara.m2DnrPara.enable_2d_filter = GetConfParaInt(&mConf, CFG_2DNR_EN, 0);
        pContext->mConfigPara.m2DnrPara.filter_strength_y = GetConfParaInt(&mConf, CFG_2DNR_STRENGTH_Y, 0);
        pContext->mConfigPara.m2DnrPara.filter_strength_uv = GetConfParaInt(&mConf, CFG_2DNR_STRENGTH_C, 0);
        pContext->mConfigPara.m2DnrPara.filter_th_y = GetConfParaInt(&mConf, CFG_2DNR_THRESHOLD_Y, 0);
        pContext->mConfigPara.m2DnrPara.filter_th_uv = GetConfParaInt(&mConf, CFG_2DNR_THRESHOLD_C, 0);

        pContext->mConfigPara.m3DnrPara.e3dEn = GetConfParaInt(&mConf, CFG_3DNR_EN, 0);

        ptr = (char *)GetConfParaString(&mConf, CFG_DST_VIDEO_ENCODER, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "H.264"))
            {
                pContext->mConfigPara.mVideoEncoderFmt = PT_H264;
                alogd("H.264");
            }
            else if (!strcmp(ptr, "H.265"))
            {
                pContext->mConfigPara.mVideoEncoderFmt = PT_H265;
                alogd("H.265");
            }
            else if (!strcmp(ptr, "MJPEG"))
            {
                pContext->mConfigPara.mVideoEncoderFmt = PT_MJPEG;
                alogd("MJPEG");
            }
            else
            {
                aloge("error conf encoder type");
            }
        }

        pContext->mConfigPara.mTestDuration = GetConfParaInt(&mConf, CFG_TEST_DURATION, 0);

        pContext->mConfigPara.mEncUseProfile = GetConfParaInt(&mConf, CFG_DST_ENCODE_PROFILE, 0);

        alogd("vipp:%d, SrcFrameRate:%d, VideoFrameRate:%d, bitrate:%d, test_time=%d, profile=%d", pContext->mConfigPara.mVippDev,\
            pContext->mConfigPara.mSrcFrameRate, pContext->mConfigPara.mVideoFrameRate, pContext->mConfigPara.mVideoBitRate,\
            pContext->mConfigPara.mTestDuration,\
            pContext->mConfigPara.mEncUseProfile);

        pContext->mConfigPara.mHorizonFlipFlag = GetConfParaInt(&mConf, CFG_MIRROR, 0);

        ptr = (char *)GetConfParaString(&mConf, CFG_COLOR2GREY, NULL);
        if (ptr != NULL)
        {
            if(!strcmp(ptr, "yes"))
            {
                pContext->mConfigPara.mColor2Grey = TRUE;
            }
            else
            {
                pContext->mConfigPara.mColor2Grey = FALSE;
            }
        }

        pContext->mConfigPara.mRoiNum = GetConfParaInt(&mConf, CFG_ROI_NUM, 0);
        pContext->mConfigPara.mRoiQp = GetConfParaInt(&mConf, CFG_ROI_QP, 0);
        pContext->mConfigPara.mRoiBgFrameRateEnable = GetConfParaBoolean(&mConf, CFG_ROI_BgFrameRateEnable, 0);
        pContext->mConfigPara.mRoiBgFrameRateAttenuation = GetConfParaInt(&mConf, CFG_ROI_BgFrameRateAttenuation, 0);
        pContext->mConfigPara.mIntraRefreshBlockNum = GetConfParaInt(&mConf, CFG_IntraRefresh_BlockNum, 0);
        pContext->mConfigPara.mOrlNum = GetConfParaInt(&mConf, CFG_ORL_NUM, 0);
        pContext->mConfigPara.mVbvBufferSize = GetConfParaInt(&mConf, CFG_vbvBufferSize, 0);
        pContext->mConfigPara.mVbvThreshSize = GetConfParaInt(&mConf, CFG_vbvThreshSize, 0);

        alogd("mirror:%d, Color2Grey:%d, RoiNum:%d, RoiQp:%d, RoiBgFrameRate Enable:%d Attenuation:%d, IntraRefreshBlockNum:%d, OrlNum:%d"
            "VbvBufferSize:%d, VbvThreshSize:%d",
            pContext->mConfigPara.mHorizonFlipFlag, pContext->mConfigPara.mColor2Grey,
            pContext->mConfigPara.mRoiNum, pContext->mConfigPara.mRoiQp,
            pContext->mConfigPara.mRoiBgFrameRateEnable, pContext->mConfigPara.mRoiBgFrameRateAttenuation,
            pContext->mConfigPara.mIntraRefreshBlockNum,
            pContext->mConfigPara.mOrlNum, pContext->mConfigPara.mVbvBufferSize,
            pContext->mConfigPara.mVbvThreshSize);

        pContext->mConfigPara.mMBSuminfoEnable = GetConfParaBoolean(&mConf, CFG_MBSuminfoEnable, 0);
        pContext->mConfigPara.mCropEnable = GetConfParaInt(&mConf, CFG_CROP_ENABLE, 0);
        pContext->mConfigPara.mCropRectX = GetConfParaInt(&mConf, CFG_CROP_RECT_X, 0);
        pContext->mConfigPara.mCropRectY = GetConfParaInt(&mConf, CFG_CROP_RECT_Y, 0);
        pContext->mConfigPara.mCropRectWidth = GetConfParaInt(&mConf, CFG_CROP_RECT_WIDTH, 0);
        pContext->mConfigPara.mCropRectHeight = GetConfParaInt(&mConf, CFG_CROP_RECT_HEIGHT, 0);

        alogd("venc crop enable:%d, X:%d, Y:%d, Width:%d, Height:%d",
            pContext->mConfigPara.mCropEnable, pContext->mConfigPara.mCropRectX,
            pContext->mConfigPara.mCropRectY, pContext->mConfigPara.mCropRectWidth,
            pContext->mConfigPara.mCropRectHeight);

        pContext->mConfigPara.mVuiTimingInfoPresentFlag = GetConfParaInt(&mConf, CFG_vui_timing_info_present_flag, 0);
        alogd("VuiTimingInfoPresentFlag:%d", pContext->mConfigPara.mVuiTimingInfoPresentFlag);
        pContext->mConfigPara.NalRefIdcNoneZeroValue = GetConfParaInt(&mConf, CFG_NalRefIdcNoneZeroValue, 0);
        alogd("nal_ref_idc NoneZeroValue:%d", pContext->mConfigPara.NalRefIdcNoneZeroValue);

        //pContext->mConfigPara.mVeFreq = GetConfParaInt(&mConf, CFG_Ve_Freq, 0);
        //alogd("mVeFreq:%d MHz", pContext->mConfigPara.mVeFreq);

        pContext->mConfigPara.mOnlineEnable = GetConfParaInt(&mConf, CFG_online_en, 0);
        pContext->mConfigPara.mOnlineShareBufNum = GetConfParaInt(&mConf, CFG_online_share_buf_num, 0);
        alogd("OnlineEnable: %d, OnlineShareBufNum: %d", pContext->mConfigPara.mOnlineEnable,
            pContext->mConfigPara.mOnlineShareBufNum);

        if (0 == pContext->mConfigPara.mOnlineEnable)
        {
            // venc drop frame only support offline.
            pContext->mConfigPara.mViDropFrameNum = GetConfParaInt(&mConf, CFG_DROP_FRAME_NUM, 0);
            alogd("ViDropFrameNum: %d", pContext->mConfigPara.mViDropFrameNum);
        }
        else
        {
            // venc drop frame support online and offline.
            pContext->mConfigPara.mVencDropFrameNum = GetConfParaInt(&mConf, CFG_DROP_FRAME_NUM, 0);
            alogd("VencDropFrameNum: %d", pContext->mConfigPara.mVencDropFrameNum);
        }

        pContext->mConfigPara.wdr_en = GetConfParaInt(&mConf, CFG_WDR_EN, 0);
        alogd("wdr_en: %d", pContext->mConfigPara.wdr_en);

        pContext->mConfigPara.mEncppEnable = GetConfParaInt(&mConf, CFG_EncppEnable, 0);
        alogd("EncppEnable: %d", pContext->mConfigPara.mEncppEnable);

        pContext->mConfigPara.mIspAndVeLinkageEnable = GetConfParaInt(&mConf, CFG_IspAndVeLinkageEnable, 0);
        pContext->mConfigPara.mCameraAdaptiveMovingAndStaticEnable = GetConfParaInt(&mConf, CFG_CameraAdaptiveMovingAndStaticEnable, 0);
        pContext->mConfigPara.mVencLensMovingMaxQp = GetConfParaInt(&mConf, CFG_VencLensMovingMaxQp, 0);
        alogd("IspAndVeLinkageEn:%d, AdaptEn:%d, LensMoveMaxQp:%d", pContext->mConfigPara.mIspAndVeLinkageEnable,
            pContext->mConfigPara.mCameraAdaptiveMovingAndStaticEnable, pContext->mConfigPara.mVencLensMovingMaxQp);

        pContext->mConfigPara.mSuperFrmMode = GetConfParaInt(&mConf, CFG_SuperFrmMode, 0);
        pContext->mConfigPara.mSuperMaxRencodeTimes = GetConfParaInt(&mConf, CFG_SuperMaxRencodeTimes, 0);
        pContext->mConfigPara.mSuperMaxP2IFrameBitsRatio = (float)GetConfParaDouble(&mConf, CFG_SuperMaxP2IFrameBitsRatio, 0);
        pContext->mConfigPara.mSuperIFrmBitsThr = GetConfParaInt(&mConf, CFG_SuperIFrmBitsThr, 0);
        pContext->mConfigPara.mSuperPFrmBitsThr = GetConfParaInt(&mConf, CFG_SuperPFrmBitsThr, 0);
        alogd("SuperFrm Mode: %d, MaxRencodeTimes: %d, MaxP2IFrameBitsRatio: %.2f, IBitsThr: %d, PBitsThr: %d", pContext->mConfigPara.mSuperFrmMode,
            pContext->mConfigPara.mSuperMaxRencodeTimes, pContext->mConfigPara.mSuperMaxP2IFrameBitsRatio,
            pContext->mConfigPara.mSuperIFrmBitsThr, pContext->mConfigPara.mSuperPFrmBitsThr);

        pContext->mConfigPara.mBitsClipParam.dis_default_para = GetConfParaBoolean(&mConf, CFG_BitsClipDisDefault, 0);
        pContext->mConfigPara.mBitsClipParam.mode = GetConfParaInt(&mConf, CFG_BitsClipMode, 0);
        pContext->mConfigPara.mBitsClipParam.en_gop_clip = GetConfParaInt(&mConf, CFG_BitsClipEnableGopClip, 0);
        pContext->mConfigPara.mBitsClipParam.gop_bit_ratio_th[0] = (float)GetConfParaDouble(&mConf, CFG_BitsClipGopBitRatioTh0, 0);
        pContext->mConfigPara.mBitsClipParam.gop_bit_ratio_th[1] = (float)GetConfParaDouble(&mConf, CFG_BitsClipGopBitRatioTh1, 1);
        pContext->mConfigPara.mBitsClipParam.gop_bit_ratio_th[2] = (float)GetConfParaDouble(&mConf, CFG_BitsClipGopBitRatioTh2, 2);
        pContext->mConfigPara.mBitsClipParam.coef_th[0][0] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef00, -0.5);
        pContext->mConfigPara.mBitsClipParam.coef_th[0][1] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef01, 0.2);
        pContext->mConfigPara.mBitsClipParam.coef_th[1][0] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef10, -0.3);
        pContext->mConfigPara.mBitsClipParam.coef_th[1][1] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef11, 0.3);
        pContext->mConfigPara.mBitsClipParam.coef_th[2][0] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef20, -0.3);
        pContext->mConfigPara.mBitsClipParam.coef_th[2][1] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef21, 0.3);
        pContext->mConfigPara.mBitsClipParam.coef_th[3][0] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef30, -0.5);
        pContext->mConfigPara.mBitsClipParam.coef_th[3][1] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef31, 0.5);
        pContext->mConfigPara.mBitsClipParam.coef_th[4][0] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef40, 0.4);
        pContext->mConfigPara.mBitsClipParam.coef_th[4][1] = (float)GetConfParaDouble(&mConf, CFG_BitsClipCoef41, 0.7);

        alogd("BitsClipParam: %d %d %d {%.2f,%.2f,%.2f}, {%.2f,%.2f}, {%.2f,%.2f}, {%.2f,%.2f}, {%.2f,%.2f}, {%.2f,%.2f}",
            pContext->mConfigPara.mBitsClipParam.dis_default_para,
            pContext->mConfigPara.mBitsClipParam.mode,
            pContext->mConfigPara.mBitsClipParam.en_gop_clip,
            pContext->mConfigPara.mBitsClipParam.gop_bit_ratio_th[0],
            pContext->mConfigPara.mBitsClipParam.gop_bit_ratio_th[1],
            pContext->mConfigPara.mBitsClipParam.gop_bit_ratio_th[2],
            pContext->mConfigPara.mBitsClipParam.coef_th[0][0],
            pContext->mConfigPara.mBitsClipParam.coef_th[0][1],
            pContext->mConfigPara.mBitsClipParam.coef_th[1][0],
            pContext->mConfigPara.mBitsClipParam.coef_th[1][1],
            pContext->mConfigPara.mBitsClipParam.coef_th[2][0],
            pContext->mConfigPara.mBitsClipParam.coef_th[2][1],
            pContext->mConfigPara.mBitsClipParam.coef_th[3][0],
            pContext->mConfigPara.mBitsClipParam.coef_th[3][1],
            pContext->mConfigPara.mBitsClipParam.coef_th[4][0],
            pContext->mConfigPara.mBitsClipParam.coef_th[4][1]);

        pContext->mConfigPara.EnIFrmMbRcMoveStatusEnable = GetConfParaInt(&mConf, CFG_EnIFrmMbRcMoveStatusEnable, 0);
        pContext->mConfigPara.EnIFrmMbRcMoveStatus = GetConfParaInt(&mConf, CFG_EnIFrmMbRcMoveStatus, 3);
        alogd("EnIFrmMbRcMoveStatus: en %d, %d", pContext->mConfigPara.EnIFrmMbRcMoveStatusEnable, pContext->mConfigPara.EnIFrmMbRcMoveStatus);

        pContext->mConfigPara.mBitsRatioEnable = GetConfParaInt(&mConf, CFG_IPTargetBitsRatioEnable, 0);
        pContext->mConfigPara.mBitsRatio.nSceneCoef[0] = (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioSceneCoef0, 20);
        pContext->mConfigPara.mBitsRatio.nSceneCoef[1] = (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioSceneCoef1, 17);
        pContext->mConfigPara.mBitsRatio.nSceneCoef[2] = (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioSceneCoef2, 15);
        pContext->mConfigPara.mBitsRatio.nMoveCoef[0] =  (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioMoveCoef0, 1);
        pContext->mConfigPara.mBitsRatio.nMoveCoef[1] =  (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioMoveCoef1, 0.75);
        pContext->mConfigPara.mBitsRatio.nMoveCoef[2] =  (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioMoveCoef2, 0.5);
        pContext->mConfigPara.mBitsRatio.nMoveCoef[3] =  (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioMoveCoef3, 0.25);
        pContext->mConfigPara.mBitsRatio.nMoveCoef[4] =  (float)GetConfParaDouble(&mConf, CFG_IPTargetBitsRatioMoveCoef4, 0.25);

        alogd("BitsRatio: en %d, SceneCoef[%.2f,%.2f,%.2f] MoveCoef[%.2f,%.2f,%.2f,%.2f,%.2f]",
            pContext->mConfigPara.mBitsRatioEnable,
            pContext->mConfigPara.mBitsRatio.nSceneCoef[0],
            pContext->mConfigPara.mBitsRatio.nSceneCoef[1],
            pContext->mConfigPara.mBitsRatio.nSceneCoef[2],
            pContext->mConfigPara.mBitsRatio.nMoveCoef[0],
            pContext->mConfigPara.mBitsRatio.nMoveCoef[1],
            pContext->mConfigPara.mBitsRatio.nMoveCoef[2],
            pContext->mConfigPara.mBitsRatio.nMoveCoef[3],
            pContext->mConfigPara.mBitsRatio.nMoveCoef[4]);

        pContext->mConfigPara.mReqIDREnable = GetConfParaInt(&mConf, CFG_Req_IDR_Enable, 0);
        alogd("ReqIDREnable: %d", pContext->mConfigPara.mReqIDREnable);

        pContext->mConfigPara.mDynamicSetVeRefFrameLbcModeEnable = GetConfParaInt(&mConf, CFG_DynamicSetVeRefFrameLbcModeEnable, 0);
        alogd("DynamicSetVeRefFrameLbcModeEnable: %d", pContext->mConfigPara.mDynamicSetVeRefFrameLbcModeEnable);

        pContext->mConfigPara.mChromaQPOffsetEnable = GetConfParaInt(&mConf, CFG_ChromaQPOffsetEnable, 0);
        pContext->mConfigPara.mChromaQPOffset = GetConfParaInt(&mConf, CFG_ChromaQPOffset, 0);

        pContext->mConfigPara.mH264ConstraintFlagEnable = GetConfParaInt(&mConf, CFG_H264ConstraintFlagEnable, 0);
        pContext->mConfigPara.mH264ConstraintFlag.constraint_0 = GetConfParaInt(&mConf, CFG_H264ConstraintFlagBit0, 0);
        pContext->mConfigPara.mH264ConstraintFlag.constraint_1 = GetConfParaInt(&mConf, CFG_H264ConstraintFlagBit1, 0);
        pContext->mConfigPara.mH264ConstraintFlag.constraint_2 = GetConfParaInt(&mConf, CFG_H264ConstraintFlagBit2, 0);
        pContext->mConfigPara.mH264ConstraintFlag.constraint_3 = GetConfParaInt(&mConf, CFG_H264ConstraintFlagBit3, 0);
        pContext->mConfigPara.mH264ConstraintFlag.constraint_4 = GetConfParaInt(&mConf, CFG_H264ConstraintFlagBit4, 0);
        pContext->mConfigPara.mH264ConstraintFlag.constraint_5 = GetConfParaInt(&mConf, CFG_H264ConstraintFlagBit5, 0);

        pContext->mConfigPara.mVe2IspD2DLimit.en_d2d_limit = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitEnable, 0);
        pContext->mConfigPara.mVe2IspD2DLimit.d2d_level[0] = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitD2DLevel0, 0);
        pContext->mConfigPara.mVe2IspD2DLimit.d2d_level[1] = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitD2DLevel1, 0);
        pContext->mConfigPara.mVe2IspD2DLimit.d2d_level[2] = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitD2DLevel2, 0);
        pContext->mConfigPara.mVe2IspD2DLimit.d2d_level[3] = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitD2DLevel3, 0);
        pContext->mConfigPara.mVe2IspD2DLimit.d2d_level[4] = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitD2DLevel4, 0);
        pContext->mConfigPara.mVe2IspD2DLimit.d2d_level[5] = GetConfParaInt(&mConf, CFG_Ve2IspD2DLimitD2DLevel5, 0);

        ptr = (char *)GetConfParaString(&mConf, CFG_VeRefFrameLbcMode, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "aw_lbc_2_5x"))
            {
                pContext->mConfigPara.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_2_5X;
            }
            else if (!strcmp(ptr, "aw_lbc_2_0x"))
            {
                pContext->mConfigPara.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_2_0X;
            }
            else if (!strcmp(ptr, "aw_lbc_1_5x"))
            {
                pContext->mConfigPara.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_1_5X;
            }
            else if (!strcmp(ptr, "aw_lbc_no_lossy"))
            {
                pContext->mConfigPara.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_NO_LOSSY;
            }
            else
            {
                pContext->mConfigPara.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_DEFAULT; /* default: 1.5x. */
                aloge("fatal error! wrong src pixfmt:%s", ptr);
                alogw("use the default pixfmt %d", pContext->mConfigPara.mVeRefFrameLbcMode);
            }
        }
        pContext->mConfigPara.mVeRecRefBufReduceEnable = GetConfParaInt(&mConf, CFG_VeRecRefBufReduceEnable, 0);

        pContext->mConfigPara.enable_mjpeg_insert_dual_stream = GetConfParaInt(&mConf, CFG_EnableMjpegInsertDualStream, 0);
        pContext->mConfigPara.dual_stream_vipp_dev = GetConfParaInt(&mConf, CFG_DualStreamVippDev, 4);
        pContext->mConfigPara.dual_stream_width = GetConfParaInt(&mConf, CFG_DualStreamWidth, 1280);
        pContext->mConfigPara.dual_stream_height = GetConfParaInt(&mConf, CFG_DualStreamHeight, 720);
        pContext->mConfigPara.dual_stream_src_framerate = GetConfParaInt(&mConf, CFG_DualStreamSrcFrameRate, 20);
        pContext->mConfigPara.dual_stream_dst_framerate = GetConfParaInt(&mConf, CFG_DualStreamDstFrameRate, 10);
        pContext->mConfigPara.dual_stream_bitrate = GetConfParaInt(&mConf, CFG_DualStreamBitRate, 524288);
        pContext->mConfigPara.dual_stream_product_mode = GetConfParaInt(&mConf, CFG_DualStreamProductMode, 524288);
        ptr = (char *)GetConfParaString(&mConf, CFG_DualStreamType, NULL);
        if (!strcmp(ptr, "H.264"))
            pContext->mConfigPara.dual_stream_type = PT_H264;
        else if (!strcmp(ptr, "H.265"))
            pContext->mConfigPara.dual_stream_type = PT_H265;
        else {
            alogw("unsupport dual stream type %s, use default H.264", ptr);
            pContext->mConfigPara.dual_stream_type = PT_H264;
        }

        destroyConfParser(&mConf);
    }

    return SUCCESS;
}

static ERRORTYPE MPPCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event, void *pEventData)
{
    SAMPLE_VIRVI2VENC_S *pContext = (SAMPLE_VIRVI2VENC_S *)cookie;
    ERRORTYPE ret = 0;

    if (MOD_ID_VENC == pChn->mModId)
    {
        VENC_CHN mVEncChn = pChn->mChnId;
        switch(event)
        {
            /*case MPP_EVENT_LINKAGE_ISP2VE_PARAM:
            {
                Isp2VeLinkageParam stIsp2Ve;
                memset(&stIsp2Ve, 0, sizeof(Isp2VeLinkageParam));
                stIsp2Ve.mIspAndVeLinkageEnable = pContext->mConfigPara.mIspAndVeLinkageEnable;
                stIsp2Ve.mCameraAdaptiveMovingAndStaticEnable = pContext->mConfigPara.mCameraAdaptiveMovingAndStaticEnable;
                stIsp2Ve.mVEncChn = mVEncChn;
                stIsp2Ve.mVipp = pContext->mConfigPara.mVippDev;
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
                stVe2Isp.mIspAndVeLinkageEnable = pContext->mConfigPara.mIspAndVeLinkageEnable;
                stVe2Isp.mVEncChn = mVEncChn;
                stVe2Isp.mVipp = pContext->mConfigPara.mVippDev;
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
                if (pContext->mConfigPara.mCameraAdaptiveMovingAndStaticEnable)
                {
                    pExtraParam->eEnCameraMove = CAMERA_ADAPTIVE_MOVING_AND_STATIC;
                }
                else
                {
                    pExtraParam->eEnCameraMove = CAMERA_ADAPTIVE_STATIC;
                }
                break;
            }
            default:
            {
                break;
            }
        }
    }

    return SUCCESS;
}

static inline unsigned int map_H264_UserSet2Profile(int val)
{
    unsigned int profile = (unsigned int)H264_PROFILE_HIGH;
    switch (val)
    {
    case 0:
        profile = (unsigned int)H264_PROFILE_BASE;
        break;

    case 1:
        profile = (unsigned int)H264_PROFILE_MAIN;
        break;

    case 2:
        profile = (unsigned int)H264_PROFILE_HIGH;
        break;

    default:
        break;
    }

    return profile;
}

static inline unsigned int map_H265_UserSet2Profile(int val)
{
    unsigned int profile = H265_PROFILE_MAIN;
    switch (val)
    {
    case 0:
        profile = (unsigned int)H265_PROFILE_MAIN;
        break;

    case 1:
        profile = (unsigned int)H265_PROFILE_MAIN10;
        break;

    case 2:
        profile = (unsigned int)H265_PROFILE_STI11;
        break;

    default:
        break;
    }
    return profile;
}

static ERRORTYPE configVencChnAttr(SAMPLE_VIRVI2VENC_S *pContext)
{
    memset(&pContext->mVencChnAttr, 0, sizeof(VENC_CHN_ATTR_S));
    if (pContext->mConfigPara.mOnlineEnable)
    {
        pContext->mVencChnAttr.VeAttr.mOnlineEnable = 1;
        pContext->mVencChnAttr.VeAttr.mOnlineShareBufNum = pContext->mConfigPara.mOnlineShareBufNum;
    }
    pContext->mVencChnAttr.VeAttr.mVippID = pContext->mConfigPara.mVippDev;
    pContext->mVencChnAttr.VeAttr.Type = pContext->mConfigPara.mVideoEncoderFmt;
    pContext->mVencChnAttr.VeAttr.MaxKeyInterval = pContext->mConfigPara.mKeyFrameInterval;
    pContext->mVencChnAttr.VeAttr.SrcPicWidth  = pContext->mConfigPara.srcWidth;
    pContext->mVencChnAttr.VeAttr.SrcPicHeight = pContext->mConfigPara.srcHeight;
    pContext->mVencChnAttr.VeAttr.Field = VIDEO_FIELD_FRAME;
    pContext->mVencChnAttr.VeAttr.PixelFormat = pContext->mConfigPara.srcPixFmt;
    pContext->mVencChnAttr.VeAttr.mColorSpace = pContext->mConfigPara.mColorSpace;
    alogd("pixfmt:0x%x, colorSpace:0x%x", pContext->mVencChnAttr.VeAttr.PixelFormat, pContext->mVencChnAttr.VeAttr.mColorSpace);
    pContext->mVencChnAttr.VeAttr.mDropFrameNum = pContext->mConfigPara.mVencDropFrameNum;
    alogd("DropFrameNum:%d", pContext->mVencChnAttr.VeAttr.mDropFrameNum);
    pContext->mVencChnAttr.VeAttr.mVeRefFrameLbcMode = pContext->mConfigPara.mVeRefFrameLbcMode;
    alogd("VeRefFrameLbcMode:%d", pContext->mVencChnAttr.VeAttr.mVeRefFrameLbcMode);
    pContext->mVencChnAttr.VeAttr.mVeRecRefBufReduceEnable = pContext->mConfigPara.mVeRecRefBufReduceEnable;
    alogd("VeRecRefBufReduceEnable:%d", pContext->mVencChnAttr.VeAttr.mVeRecRefBufReduceEnable);
    pContext->mVencChnAttr.VeAttr.mVbrOptEnable = pContext->mConfigPara.mVbrOptEnable;
    alogd("VbrOptEnable:%d", pContext->mVencChnAttr.VeAttr.mVbrOptEnable);
    pContext->mVencChnAttr.EncppAttr.eEncppSharpSetting = pContext->mConfigPara.mEncppEnable?VencEncppSharp_FollowISPConfig:VencEncppSharp_Disable;
    switch(pContext->mConfigPara.mEncodeRotate)
    {
        case 90:
            pContext->mVencChnAttr.VeAttr.Rotate = ROTATE_90;
            break;
        case 180:
            pContext->mVencChnAttr.VeAttr.Rotate = ROTATE_180;
            break;
        case 270:
            pContext->mVencChnAttr.VeAttr.Rotate = ROTATE_270;
            break;
        default:
            pContext->mVencChnAttr.VeAttr.Rotate = ROTATE_NONE;
            break;
    }

    pContext->mVencChnAttr.RcAttr.mProductMode = pContext->mConfigPara.mProductMode;
    //pContext->mVencRcParam.sensor_type = pContext->mConfigPara.mSensorType;

    if (PT_H264 == pContext->mVencChnAttr.VeAttr.Type)
    {
        pContext->mVencChnAttr.VeAttr.AttrH264e.BufSize = pContext->mConfigPara.mVbvBufferSize;
        pContext->mVencChnAttr.VeAttr.AttrH264e.mThreshSize = pContext->mConfigPara.mVbvThreshSize;
        pContext->mVencChnAttr.VeAttr.AttrH264e.bByFrame = TRUE;
        pContext->mVencChnAttr.VeAttr.AttrH264e.Profile = map_H264_UserSet2Profile(pContext->mConfigPara.mEncUseProfile);
        pContext->mVencChnAttr.VeAttr.AttrH264e.mLevel = VENC_H264LevelDefault; /* set the default value 0 and encoder will adjust automatically. */
        pContext->mVencChnAttr.VeAttr.AttrH264e.PicWidth  = pContext->mConfigPara.dstWidth;
        pContext->mVencChnAttr.VeAttr.AttrH264e.PicHeight = pContext->mConfigPara.dstHeight;
        pContext->mVencChnAttr.VeAttr.AttrH264e.mbPIntraEnable = TRUE;
        pContext->mVencRcParam.EnIFrmMbRcMoveStatusEnable = pContext->mConfigPara.EnIFrmMbRcMoveStatusEnable;
        pContext->mVencRcParam.EnIFrmMbRcMoveStatus = pContext->mConfigPara.EnIFrmMbRcMoveStatus;
        pContext->mVencRcParam.mBitsRatioEnable = pContext->mConfigPara.mBitsRatioEnable;
        memcpy(&pContext->mVencRcParam.mBitsRatio, &pContext->mConfigPara.mBitsRatio, sizeof(VencIPTargetBitsRatio));
        switch (pContext->mConfigPara.mRcMode)
        {
        case 1:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H264VBR;
            pContext->mVencChnAttr.RcAttr.mAttrH264Vbr.mMaxBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrH264Vbr.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrH264Vbr.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            pContext->mVencRcParam.ParamH264Vbr.mMinQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencRcParam.ParamH264Vbr.mMaxQp = pContext->mConfigPara.mMaxIQp;
            pContext->mVencRcParam.ParamH264Vbr.mMaxPqp = pContext->mConfigPara.mMaxPQp;
            pContext->mVencRcParam.ParamH264Vbr.mMinPqp = pContext->mConfigPara.mMinPQp;
            pContext->mVencRcParam.ParamH264Vbr.mQpInit = pContext->mConfigPara.mInitQp;
            pContext->mVencRcParam.ParamH264Vbr.mbEnMbQpLimit = pContext->mConfigPara.mEnMbQpLimit;
            pContext->mVencRcParam.ParamH264Vbr.mMovingTh = pContext->mConfigPara.mMovingTh;
            pContext->mVencRcParam.ParamH264Vbr.mQuality = pContext->mConfigPara.mQuality;
            pContext->mVencRcParam.ParamH264Vbr.mIFrmBitsCoef = pContext->mConfigPara.mIBitsCoef;
            pContext->mVencRcParam.ParamH264Vbr.mPFrmBitsCoef = pContext->mConfigPara.mPBitsCoef;
            break;
        case 2:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H264FIXQP;
            pContext->mVencChnAttr.RcAttr.mAttrH264FixQp.mIQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencChnAttr.RcAttr.mAttrH264FixQp.mPQp = pContext->mConfigPara.mMinPQp;
            pContext->mVencChnAttr.RcAttr.mAttrH264FixQp.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrH264FixQp.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            break;
        case 3:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H264ABR;
            pContext->mVencChnAttr.RcAttr.mAttrH264Abr.mMaxBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrH264Abr.mRatioChangeQp = 85;
            pContext->mVencChnAttr.RcAttr.mAttrH264Abr.mQuality = 8;
            pContext->mVencChnAttr.RcAttr.mAttrH264Abr.mMinIQp = 20;
            pContext->mVencChnAttr.RcAttr.mAttrH264Abr.mMinQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencChnAttr.RcAttr.mAttrH264Abr.mMaxQp = pContext->mConfigPara.mMaxIQp;
            break;
        case 0:
        default:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H264CBR;
            pContext->mVencChnAttr.RcAttr.mAttrH264Cbr.mBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrH264Cbr.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrH264Cbr.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            pContext->mVencRcParam.ParamH264Cbr.mMaxQp = pContext->mConfigPara.mMaxIQp;
            pContext->mVencRcParam.ParamH264Cbr.mMinQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencRcParam.ParamH264Cbr.mMaxPqp = pContext->mConfigPara.mMaxPQp;
            pContext->mVencRcParam.ParamH264Cbr.mMinPqp = pContext->mConfigPara.mMinPQp;
            pContext->mVencRcParam.ParamH264Cbr.mQpInit = pContext->mConfigPara.mInitQp;
            pContext->mVencRcParam.ParamH264Cbr.mbEnMbQpLimit = pContext->mConfigPara.mEnMbQpLimit;
            break;
        }
        if (pContext->mConfigPara.mEnableFastEnc)
        {
            pContext->mVencChnAttr.VeAttr.AttrH264e.FastEncFlag = TRUE;
        }
    }
    else if (PT_H265 == pContext->mVencChnAttr.VeAttr.Type)
    {
        pContext->mVencChnAttr.VeAttr.AttrH265e.mBufSize = pContext->mConfigPara.mVbvBufferSize;
        pContext->mVencChnAttr.VeAttr.AttrH265e.mThreshSize = pContext->mConfigPara.mVbvThreshSize;
        pContext->mVencChnAttr.VeAttr.AttrH265e.mbByFrame = TRUE;
        pContext->mVencChnAttr.VeAttr.AttrH265e.mProfile = map_H265_UserSet2Profile(pContext->mConfigPara.mEncUseProfile);
        pContext->mVencChnAttr.VeAttr.AttrH265e.mLevel = VENC_H265LevelDefault; /* set the default value 0 and encoder will adjust automatically. */
        pContext->mVencChnAttr.VeAttr.AttrH265e.mPicWidth = pContext->mConfigPara.dstWidth;
        pContext->mVencChnAttr.VeAttr.AttrH265e.mPicHeight = pContext->mConfigPara.dstHeight;
        pContext->mVencChnAttr.VeAttr.AttrH265e.mbPIntraEnable = TRUE;
        pContext->mVencRcParam.EnIFrmMbRcMoveStatusEnable = pContext->mConfigPara.EnIFrmMbRcMoveStatusEnable;
        pContext->mVencRcParam.EnIFrmMbRcMoveStatus = pContext->mConfigPara.EnIFrmMbRcMoveStatus;
        pContext->mVencRcParam.mBitsRatioEnable = pContext->mConfigPara.mBitsRatioEnable;
        memcpy(&pContext->mVencRcParam.mBitsRatio, &pContext->mConfigPara.mBitsRatio, sizeof(VencIPTargetBitsRatio));
        switch (pContext->mConfigPara.mRcMode)
        {
        case 1:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H265VBR;
            pContext->mVencChnAttr.RcAttr.mAttrH265Vbr.mMaxBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrH265Vbr.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrH265Vbr.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            pContext->mVencRcParam.ParamH265Vbr.mMinQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencRcParam.ParamH265Vbr.mMaxQp = pContext->mConfigPara.mMaxIQp;
            pContext->mVencRcParam.ParamH265Vbr.mMaxPqp = pContext->mConfigPara.mMaxPQp;
            pContext->mVencRcParam.ParamH265Vbr.mMinPqp = pContext->mConfigPara.mMinPQp;
            pContext->mVencRcParam.ParamH265Vbr.mQpInit = pContext->mConfigPara.mInitQp;
            pContext->mVencRcParam.ParamH265Vbr.mbEnMbQpLimit = pContext->mConfigPara.mEnMbQpLimit;
            pContext->mVencRcParam.ParamH265Vbr.mMovingTh = pContext->mConfigPara.mMovingTh;
            pContext->mVencRcParam.ParamH265Vbr.mQuality = pContext->mConfigPara.mQuality;
            pContext->mVencRcParam.ParamH265Vbr.mIFrmBitsCoef = pContext->mConfigPara.mIBitsCoef;
            pContext->mVencRcParam.ParamH265Vbr.mPFrmBitsCoef = pContext->mConfigPara.mPBitsCoef;
            break;
        case 2:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H265FIXQP;
            pContext->mVencChnAttr.RcAttr.mAttrH265FixQp.mIQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencChnAttr.RcAttr.mAttrH265FixQp.mPQp = pContext->mConfigPara.mMinPQp;
            pContext->mVencChnAttr.RcAttr.mAttrH265FixQp.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrH265FixQp.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            break;
        case 3:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H265ABR;
            pContext->mVencChnAttr.RcAttr.mAttrH265Abr.mMaxBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrH265Abr.mRatioChangeQp = 85;
            pContext->mVencChnAttr.RcAttr.mAttrH265Abr.mQuality = pContext->mConfigPara.mQuality;
            pContext->mVencChnAttr.RcAttr.mAttrH265Abr.mMinIQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencChnAttr.RcAttr.mAttrH265Abr.mMinQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencChnAttr.RcAttr.mAttrH265Abr.mMaxQp = pContext->mConfigPara.mMaxIQp;
            break;
        case 0:
        default:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H265CBR;
            pContext->mVencChnAttr.RcAttr.mAttrH265Cbr.mBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrH265Cbr.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrH265Cbr.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            pContext->mVencRcParam.ParamH265Cbr.mMaxQp = pContext->mConfigPara.mMaxIQp;
            pContext->mVencRcParam.ParamH265Cbr.mMinQp = pContext->mConfigPara.mMinIQp;
            pContext->mVencRcParam.ParamH265Cbr.mMaxPqp = pContext->mConfigPara.mMaxPQp;
            pContext->mVencRcParam.ParamH265Cbr.mMinPqp = pContext->mConfigPara.mMinPQp;
            pContext->mVencRcParam.ParamH265Cbr.mQpInit = pContext->mConfigPara.mInitQp;
            pContext->mVencRcParam.ParamH265Cbr.mbEnMbQpLimit = pContext->mConfigPara.mEnMbQpLimit;
            break;
        }
        if (pContext->mConfigPara.mEnableFastEnc)
        {
            pContext->mVencChnAttr.VeAttr.AttrH265e.mFastEncFlag = TRUE;
        }
    }
    else if (PT_MJPEG == pContext->mVencChnAttr.VeAttr.Type)
    {
        pContext->mVencChnAttr.VeAttr.AttrMjpeg.mBufSize = pContext->mConfigPara.mVbvBufferSize;
        pContext->mVencChnAttr.VeAttr.AttrMjpeg.mThreshSize = pContext->mConfigPara.mVbvThreshSize;
        pContext->mVencChnAttr.VeAttr.AttrMjpeg.mbByFrame = TRUE;
        pContext->mVencChnAttr.VeAttr.AttrMjpeg.mPicWidth = pContext->mConfigPara.dstWidth;
        pContext->mVencChnAttr.VeAttr.AttrMjpeg.mPicHeight = pContext->mConfigPara.dstHeight;
        switch (pContext->mConfigPara.mRcMode)
        {
        case 0:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_MJPEGCBR;
            pContext->mVencChnAttr.RcAttr.mAttrMjpegeCbr.mBitRate = pContext->mConfigPara.mVideoBitRate;
            pContext->mVencChnAttr.RcAttr.mAttrMjpegeCbr.mSrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
            pContext->mVencChnAttr.RcAttr.mAttrMjpegeCbr.mDstFrmRate = pContext->mConfigPara.mVideoFrameRate;
            break;
        case 1:
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_MJPEGFIXQP;
            pContext->mVencChnAttr.RcAttr.mAttrMjpegeFixQp.mQfactor = 40;
            break;
        case 2:
        case 3:
        default:
            aloge("not support! use default cbr mode");
            pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_MJPEGCBR;
            pContext->mVencChnAttr.RcAttr.mAttrMjpegeCbr.mBitRate = pContext->mConfigPara.mVideoBitRate;
            break;
        }
    }

    alogd("venc set Rcmode=%d", pContext->mVencChnAttr.RcAttr.mRcMode);

    if(0 == pContext->mConfigPara.mGopMode)
    {
        pContext->mVencChnAttr.GopAttr.enGopMode = VENC_GOPMODE_NORMALP;
    }
    else if(1 == pContext->mConfigPara.mGopMode)
    {
        pContext->mVencChnAttr.GopAttr.enGopMode = VENC_GOPMODE_DUALP;
    }
    else if(2 == pContext->mConfigPara.mGopMode)
    {
        pContext->mVencChnAttr.GopAttr.enGopMode = VENC_GOPMODE_SMARTP;
        pContext->mVencChnAttr.GopAttr.stSmartP.mVirtualIFrameInterval = 15;
    }
    pContext->mVencChnAttr.GopAttr.mGopSize = pContext->mConfigPara.mGopSize;

    memcpy(&pContext->mVencRcParam.mBitsClipParam, &pContext->mConfigPara.mBitsClipParam, sizeof(VencTargetBitsClipParam));

    return SUCCESS;
}

static void *dual_stream_task(void *arg)
{
    ERRORTYPE eRet;
    unsigned char *buf = NULL;
    unsigned int buf_len = 0;
    SAMPLE_VIRVI2VENC_S *pContext = (SAMPLE_VIRVI2VENC_S *)arg;
    struct dual_stream_context *dual_stream = &pContext->dual_stream;

    dual_stream->dual_stream_task_running = 1;

    VencHeaderData SpsPpsInfo;
    memset(&SpsPpsInfo, 0, sizeof(SpsPpsInfo));
    if (pContext->mConfigPara.dual_stream_type == PT_H264)
        AW_MPI_VENC_GetH264SpsPpsInfo(dual_stream->ve_chn, &SpsPpsInfo);
    else if(pContext->mConfigPara.dual_stream_type == PT_H265)
        AW_MPI_VENC_GetH265SpsPpsInfo(dual_stream->ve_chn, &SpsPpsInfo);

    VENC_STREAM_S VencFrame;
    VENC_PACK_S venc_pack;
    VencFrame.mPackCount = 1;
    VencFrame.mpPack = &venc_pack;
    while (1) {
        if (pContext->mExitFlag)
            break;

        eRet = AW_MPI_VENC_GetStream(dual_stream->ve_chn, &VencFrame, 20);
        if (eRet != SUCCESS)
            continue;
        unsigned int data_len = 0;
        unsigned int len = SpsPpsInfo.nLength+VencFrame.mpPack[0].mLen0+VencFrame.mpPack[0].mLen1+VencFrame.mpPack[0].mLen2;
        if (len > buf_len) {
            if (buf)
                free(buf);
            buf = malloc(len);
            if (!buf)
                aloge("alloc buf len %d fail!", len);
            buf_len = len;
        }
        if (pContext->mConfigPara.dual_stream_type == PT_H264) {
            if (VencFrame.mpPack[0].mDataType.enH264EType == H264E_NALU_ISLICE) {
                memcpy(buf, SpsPpsInfo.pBuffer, SpsPpsInfo.nLength);
                data_len += SpsPpsInfo.nLength;
            }
        } else if (pContext->mConfigPara.dual_stream_type == PT_H265) {
            if (VencFrame.mpPack[0].mDataType.enH265EType == H265E_NALU_ISLICE) {
                memcpy(buf, SpsPpsInfo.pBuffer, SpsPpsInfo.nLength);
                data_len += SpsPpsInfo.nLength;
            }
        }
        if (VencFrame.mpPack[0].mLen0 && VencFrame.mpPack[0].mpAddr0) {
            memcpy(buf+data_len, VencFrame.mpPack[0].mpAddr0, VencFrame.mpPack[0].mLen0);
            data_len += VencFrame.mpPack[0].mLen0;
        }
        if (VencFrame.mpPack[0].mLen1 && VencFrame.mpPack[0].mpAddr1) {
            memcpy(buf+data_len, VencFrame.mpPack[0].mpAddr1, VencFrame.mpPack[0].mLen1);
            data_len += VencFrame.mpPack[0].mLen1;
        }
        if (VencFrame.mpPack[0].mLen2 && VencFrame.mpPack[0].mpAddr2) {
            memcpy(buf+data_len, VencFrame.mpPack[0].mpAddr2, VencFrame.mpPack[0].mLen2);
            data_len += VencFrame.mpPack[0].mLen2;
        }

        /* main venc channel */
        VENC_BUF_STATUS buf_state;
        memset(&buf_state, 0, sizeof(buf_state));
        AW_MPI_VENC_GetInsertDataBufStatus(pContext->mVeChn, &buf_state);
        if (buf_state == BUF_IDLE) {
            VencInsertData insert_data;
            memset(&insert_data, 0, sizeof(insert_data));
            insert_data.pBuffer = buf;
            insert_data.nDataLen = data_len;
            insert_data.nFrameRate = pContext->mConfigPara.dual_stream_dst_framerate;
            AW_MPI_VENC_SetInsertData(pContext->mVeChn, &insert_data);
        }

        AW_MPI_VENC_ReleaseStream(dual_stream->ve_chn, &VencFrame);
    }

    if (buf)
        free(buf);

    return (void *)SUCCESS;
}

static ERRORTYPE createDualStream(SAMPLE_VIRVI2VENC_S *pContext)
{
    ERRORTYPE eRet = SUCCESS;
    VI_ATTR_S stVippAttr;
    eRet = AW_MPI_VI_CreateVipp(pContext->mConfigPara.dual_stream_vipp_dev);
    if (SUCCESS != eRet)
    {
        aloge("fatal error! create vipp[%d] fail!", pContext->mConfigPara.dual_stream_vipp_dev);
        pContext->mConfigPara.dual_stream_vipp_dev = MM_INVALID_DEV;
        return eRet;
    }
    pContext->dual_stream.vi_dev = pContext->mConfigPara.dual_stream_vipp_dev;
    memset(&stVippAttr, 0, sizeof(stVippAttr));
    AW_MPI_VI_GetVippAttr(pContext->mConfigPara.dual_stream_vipp_dev, &stVippAttr);
    stVippAttr.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    stVippAttr.memtype = V4L2_MEMORY_MMAP;
    stVippAttr.format.pixelformat = map_PIXEL_FORMAT_E_to_V4L2_PIX_FMT(MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420);
    stVippAttr.format.field = V4L2_FIELD_NONE;
    stVippAttr.format.colorspace = V4L2_COLORSPACE_REC709;
    stVippAttr.format.width = pContext->mConfigPara.dual_stream_width;
    stVippAttr.format.height = pContext->mConfigPara.dual_stream_height;
    stVippAttr.fps = pContext->mConfigPara.dual_stream_src_framerate;
    stVippAttr.use_current_win = 0;
    stVippAttr.wdr_mode = 0;
    stVippAttr.nbufs = 3;
    stVippAttr.nplanes = 2;
    stVippAttr.drop_frame_num = 0;
    AW_MPI_VI_SetVippAttr(pContext->mConfigPara.dual_stream_vipp_dev, &stVippAttr);
    pContext->dual_stream.vi_chn = 0;
    eRet = AW_MPI_VI_CreateVirChn(pContext->mConfigPara.dual_stream_vipp_dev, pContext->dual_stream.vi_chn, NULL);
    if (SUCCESS != eRet)
    {
        aloge("fatal error! create vir chn[%d] fail!", pContext->dual_stream.vi_chn);
        pContext->dual_stream.vi_chn = MM_INVALID_CHN;
        return eRet;
    }
    eRet = AW_MPI_VI_EnableVipp(pContext->mConfigPara.dual_stream_vipp_dev);
    if (SUCCESS != eRet)
    {
        aloge("fatal error! enable vipp[%d] fail!", pContext->mConfigPara.dual_stream_vipp_dev);
        return eRet;
    }

    VENC_CHN_ATTR_S stVEncChnAttr;
    VENC_RC_PARAM_S stVEncRcParam;
    memset(&stVEncChnAttr, 0, sizeof(VENC_CHN_ATTR_S));
    memset(&stVEncRcParam, 0, sizeof(VENC_RC_PARAM_S));
    stVEncChnAttr.VeAttr.Type         = pContext->mConfigPara.dual_stream_type;
    stVEncChnAttr.VeAttr.mVippID      = pContext->mConfigPara.dual_stream_vipp_dev;
    stVEncChnAttr.VeAttr.SrcPicWidth  = pContext->mConfigPara.dual_stream_width;
    stVEncChnAttr.VeAttr.SrcPicHeight = pContext->mConfigPara.dual_stream_height;
    stVEncChnAttr.VeAttr.Field        = VIDEO_FIELD_FRAME;
    stVEncChnAttr.VeAttr.PixelFormat  = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    stVEncChnAttr.VeAttr.mColorSpace = V4L2_COLORSPACE_REC709;
    stVEncChnAttr.VeAttr.Rotate       = ROTATE_NONE;
    stVEncChnAttr.VeAttr.mVeRecRefBufReduceEnable = 0;
    stVEncChnAttr.RcAttr.mProductMode = pContext->mConfigPara.dual_stream_product_mode;
    unsigned int vbvThreshSize = pContext->mConfigPara.dual_stream_bitrate/8/pContext->mConfigPara.dual_stream_dst_framerate*15;
    unsigned int vbvBufSize = pContext->mConfigPara.dual_stream_dst_framerate/8*4 + vbvThreshSize;
    stVEncRcParam.EnIFrmMbRcMoveStatusEnable = 1;
    stVEncRcParam.EnIFrmMbRcMoveStatus = 0;

    if (PT_H264 == stVEncChnAttr.VeAttr.Type)
    {
        stVEncChnAttr.VeAttr.AttrH264e.Profile = 1;
        stVEncChnAttr.VeAttr.AttrH264e.bByFrame = TRUE;
        stVEncChnAttr.VeAttr.AttrH264e.PicWidth = pContext->mConfigPara.dual_stream_width;
        stVEncChnAttr.VeAttr.AttrH264e.PicHeight = pContext->mConfigPara.dual_stream_height;
        stVEncChnAttr.VeAttr.AttrH264e.mLevel = 0;
        stVEncChnAttr.VeAttr.AttrH264e.mbPIntraEnable = TRUE;
        stVEncChnAttr.VeAttr.AttrH264e.mThreshSize = vbvThreshSize;
        stVEncChnAttr.VeAttr.AttrH264e.BufSize = vbvBufSize;
        stVEncChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H264VBR;
        stVEncChnAttr.RcAttr.mAttrH264Vbr.mMaxBitRate = pContext->mConfigPara.dual_stream_bitrate;
        stVEncChnAttr.RcAttr.mAttrH264Vbr.mSrcFrmRate = pContext->mConfigPara.dual_stream_src_framerate;
        stVEncChnAttr.RcAttr.mAttrH264Vbr.mDstFrmRate = pContext->mConfigPara.dual_stream_dst_framerate;
        stVEncRcParam.ParamH264Vbr.mMaxQp = 45;
        stVEncRcParam.ParamH264Vbr.mMinQp = 25;
        stVEncRcParam.ParamH264Vbr.mMaxPqp = 45;
        stVEncRcParam.ParamH264Vbr.mMinPqp = 25;
        stVEncRcParam.ParamH264Vbr.mQpInit = 37;
        stVEncRcParam.ParamH264Vbr.mbEnMbQpLimit = 0;
        stVEncRcParam.ParamH264Vbr.mQuality = 10;
        stVEncRcParam.ParamH264Vbr.mMovingTh = 20;
        stVEncRcParam.ParamH264Vbr.mIFrmBitsCoef = 10;
        stVEncRcParam.ParamH264Vbr.mPFrmBitsCoef = 10;
    }
    else if (PT_H265 == stVEncChnAttr.VeAttr.Type)
    {
        stVEncChnAttr.VeAttr.AttrH265e.mProfile = 0;
        stVEncChnAttr.VeAttr.AttrH265e.mbByFrame = TRUE;
        stVEncChnAttr.VeAttr.AttrH265e.mPicWidth = pContext->mConfigPara.dual_stream_width;
        stVEncChnAttr.VeAttr.AttrH265e.mPicHeight = pContext->mConfigPara.dual_stream_height;
        stVEncChnAttr.VeAttr.AttrH265e.mLevel = 0;
        stVEncChnAttr.VeAttr.AttrH265e.mbPIntraEnable = TRUE;
        stVEncChnAttr.VeAttr.AttrH265e.mThreshSize = vbvThreshSize;
        stVEncChnAttr.VeAttr.AttrH265e.mBufSize = vbvBufSize;
        stVEncChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H265VBR;
        stVEncChnAttr.RcAttr.mAttrH265Vbr.mMaxBitRate = pContext->mConfigPara.dual_stream_bitrate;
        stVEncChnAttr.RcAttr.mAttrH265Vbr.mSrcFrmRate = pContext->mConfigPara.dual_stream_src_framerate;
        stVEncChnAttr.RcAttr.mAttrH265Vbr.mDstFrmRate = pContext->mConfigPara.dual_stream_dst_framerate;
        stVEncRcParam.ParamH265Vbr.mMaxQp = 45;
        stVEncRcParam.ParamH265Vbr.mMinQp = 25;
        stVEncRcParam.ParamH265Vbr.mMaxPqp = 45;
        stVEncRcParam.ParamH265Vbr.mMinPqp = 25;
        stVEncRcParam.ParamH265Vbr.mQpInit = 37;
        stVEncRcParam.ParamH265Vbr.mbEnMbQpLimit = 0;
        stVEncRcParam.ParamH265Vbr.mQuality = 10;
        stVEncRcParam.ParamH265Vbr.mMovingTh = 20;
        stVEncRcParam.ParamH265Vbr.mIFrmBitsCoef = 10;
        stVEncRcParam.ParamH265Vbr.mPFrmBitsCoef = 10;
    }
    pContext->dual_stream.ve_chn = 0;
    int success_flag = 0;
    while (1)
    {
        if (pContext->dual_stream.ve_chn >= VENC_MAX_CHN_NUM)
        {
            aloge("fatal error! create ve chn fail!");
            break;
        }
        eRet = AW_MPI_VENC_CreateChn(pContext->dual_stream.ve_chn, &stVEncChnAttr);
        if (eRet == SUCCESS)
        {
            success_flag = TRUE;
            alogd("create venc channel[%d] success!", pContext->dual_stream.ve_chn);
            break;
        }
        pContext->dual_stream.ve_chn++;
    }
    if (!success_flag)
    {
        eRet = FAILURE;
        aloge("set venc channle frame rate failed!! venc_chn[%d]\n", success_flag);
        pContext->dual_stream.ve_chn = MM_INVALID_CHN;
        return eRet;
    }
    AW_MPI_VENC_SetRcParam(pContext->dual_stream.ve_chn, &stVEncRcParam);
    if (PT_H264 == stVEncChnAttr.VeAttr.Type)
    {
        VENC_PARAM_H264_VUI_S h264_vui;
        memset(&h264_vui, 0, sizeof(VENC_PARAM_H264_VUI_S));
        AW_MPI_VENC_GetH264Vui(pContext->dual_stream.ve_chn, &h264_vui);
        h264_vui.VuiTimeInfo.timing_info_present_flag = 1;
        h264_vui.VuiTimeInfo.fixed_frame_rate_flag = 1;
        h264_vui.VuiTimeInfo.num_units_in_tick = 1000;
        h264_vui.VuiTimeInfo.time_scale = h264_vui.VuiTimeInfo.num_units_in_tick * pContext->mConfigPara.dual_stream_dst_framerate * 2;
        AW_MPI_VENC_SetH264Vui(pContext->dual_stream.ve_chn, &h264_vui);
    }
    else if (PT_H265 == stVEncChnAttr.VeAttr.Type)
    {
        VENC_PARAM_H265_VUI_S h265_vui;
        memset(&h265_vui, 0, sizeof(VENC_PARAM_H265_VUI_S));
        AW_MPI_VENC_GetH265Vui(pContext->dual_stream.ve_chn, &h265_vui);
        h265_vui.VuiTimeInfo.timing_info_present_flag = 1;
        h265_vui.VuiTimeInfo.num_units_in_tick = 1000;
        /* Notices: the protocol syntax states that h265 does not need to be multiplied by 2. */
        h265_vui.VuiTimeInfo.time_scale = h265_vui.VuiTimeInfo.num_units_in_tick * pContext->mConfigPara.dual_stream_dst_framerate;
        h265_vui.VuiTimeInfo.num_ticks_poc_diff_one_minus1 = h265_vui.VuiTimeInfo.num_units_in_tick;
        AW_MPI_VENC_SetH265Vui(pContext->dual_stream.ve_chn, &h265_vui);
    }
    MPPCallbackInfo cbInfo;
    cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
    cbInfo.cookie = (void *)pContext;
    AW_MPI_VENC_RegisterCallback(pContext->dual_stream.ve_chn, &cbInfo);
    alogd("create ve chn[%d], encoder type[%d]", pContext->dual_stream.ve_chn, stVEncChnAttr.VeAttr.Type);
    if (pContext->mConfigPara.mVbrOptEnable)
    {
        setRcVbrOptParam(pContext->dual_stream.ve_chn, pContext->mConfigPara.mVbrOptRcPriority, pContext->mConfigPara.mVbrOptRcQualityLevel);
    }

    MPP_CHN_S vi_chn = {MOD_ID_VIU, pContext->dual_stream.vi_dev, pContext->dual_stream.vi_chn};
    MPP_CHN_S ve_chn = {MOD_ID_VENC, 0, pContext->dual_stream.ve_chn};
    AW_MPI_SYS_Bind(&vi_chn, &ve_chn);

    pthread_create(&pContext->dual_stream.dual_stream_task_trd, NULL, dual_stream_task, (void *)pContext);

    return SUCCESS;
}

static void startDualStream(SAMPLE_VIRVI2VENC_S *pContext)
{
    AW_MPI_VENC_StartRecvPic(pContext->dual_stream.ve_chn);
    AW_MPI_VI_EnableVirChn(pContext->mConfigPara.dual_stream_vipp_dev, pContext->dual_stream.vi_chn);
}

static void destroyDualStream(SAMPLE_VIRVI2VENC_S *pContext)
{
    if (pContext->dual_stream.dual_stream_task_running)
        pthread_join(pContext->dual_stream.dual_stream_task_trd, NULL);

    if (pContext->dual_stream.vi_chn != MM_INVALID_CHN)
        AW_MPI_VI_DisableVirChn(pContext->dual_stream.vi_dev, pContext->dual_stream.vi_chn);
    if (pContext->dual_stream.ve_chn != MM_INVALID_CHN) {
        AW_MPI_VENC_StopRecvPic(pContext->dual_stream.ve_chn);
        AW_MPI_VENC_ResetChn(pContext->dual_stream.ve_chn);
        AW_MPI_VENC_DestroyChn(pContext->dual_stream.ve_chn);
    }
    if (pContext->dual_stream.vi_chn != MM_INVALID_CHN)
        AW_MPI_VI_DestroyVirChn(pContext->dual_stream.vi_dev, pContext->dual_stream.vi_chn);
    if (pContext->dual_stream.vi_dev != MM_INVALID_DEV) {
        AW_MPI_VI_DisableVipp(pContext->dual_stream.vi_dev);
        AW_MPI_VI_DestroyVipp(pContext->dual_stream.vi_dev);
    }
}

static ERRORTYPE createVencChn(SAMPLE_VIRVI2VENC_S *pContext)
{
    ERRORTYPE ret;
    BOOL nSuccessFlag = FALSE;

    configVencChnAttr(pContext);
    if (pContext->mConfigPara.mOnlineEnable)
    {
        pContext->mVeChn = 0;
        alogd("online: only vipp0 & Vechn0 support online.");
    }
    else
    {
        pContext->mVeChn = pContext->mConfigPara.mVeChn;
    }

    while (pContext->mVeChn < VENC_MAX_CHN_NUM)
    {
        ret = AW_MPI_VENC_CreateChn(pContext->mVeChn, &pContext->mVencChnAttr);
        if (SUCCESS == ret)
        {
            nSuccessFlag = TRUE;
            alogd("create venc channel[%d] success!", pContext->mVeChn);
            break;
        }
        else if (ERR_VENC_EXIST == ret)
        {
            alogd("venc channel[%d] is exist, find next!", pContext->mVeChn);
            pContext->mVeChn++;
        }
        else
        {
            alogd("create venc channel[%d] ret[0x%x], find next!", pContext->mVeChn, ret);
            pContext->mVeChn++;
        }
    }

    if (nSuccessFlag == FALSE)
    {
        pContext->mVeChn = MM_INVALID_CHN;
        aloge("fatal error! create venc channel fail!");
        return FAILURE;
    }
    else
    {
        //if (0 < pContext->mConfigPara.mVeFreq)
        //{
        //    AW_MPI_VENC_SetVEFreq(pContext->mVeChn, pContext->mConfigPara.mVeFreq);
        //    alogd("set VE freq %d MHz", pContext->mConfigPara.mVeFreq);
        //}

        AW_MPI_VENC_SetRcParam(pContext->mVeChn, &pContext->mVencRcParam);

        /* set framerate in AW_MPI_VENC_CreateChn */
        /*VENC_FRAME_RATE_S stFrameRate;
        stFrameRate.SrcFrmRate = pContext->mConfigPara.mSrcFrameRate;
        stFrameRate.DstFrmRate = pContext->mConfigPara.mVideoFrameRate;
        alogd("set venc framerate: src %dfps, dst %dfps", stFrameRate.SrcFrmRate, stFrameRate.DstFrmRate);
        AW_MPI_VENC_SetFrameRate(pContext->mVeChn, &stFrameRate);*/

        if (pContext->mConfigPara.mAdvancedRef_Base)
        {
            VENC_PARAM_REF_S stRefParam;
            memset(&stRefParam, 0, sizeof(VENC_PARAM_REF_S));
            stRefParam.Base = pContext->mConfigPara.mAdvancedRef_Base;
            stRefParam.Enhance = pContext->mConfigPara.mAdvancedRef_Enhance;
            stRefParam.bEnablePred = pContext->mConfigPara.mAdvancedRef_RefBaseEn;
            alogd("set RefParam %d %d %d", stRefParam.Base, stRefParam.Enhance, stRefParam.bEnablePred);
            ret = AW_MPI_VENC_SetRefParam(pContext->mVeChn, &stRefParam);
            if (ret)
            {
                aloge("fatal error! VencChn[%d] set RefParam fail! ret=%d", pContext->mVeChn, ret);
                return FAILURE;
            }
        }

        //if (pContext->mConfigPara.m2DnrPara.enable_2d_filter)
        {
            AW_MPI_VENC_Set2DFilter(pContext->mVeChn, &pContext->mConfigPara.m2DnrPara);
            alogd("set 2DFilter param");
        }

        //if (pContext->mConfigPara.m3DnrPara.enable_3d_filter)
        {
            AW_MPI_VENC_Set3DFilter(pContext->mVeChn, &pContext->mConfigPara.m3DnrPara);
            alogd("set 3DFilter param");
        }

        if (pContext->mConfigPara.mColor2Grey)
        {
            VENC_COLOR2GREY_S bColor2Grey;
            memset(&bColor2Grey, 0, sizeof(VENC_COLOR2GREY_S));
            bColor2Grey.bColor2Grey = pContext->mConfigPara.mColor2Grey;
            AW_MPI_VENC_SetColor2Grey(pContext->mVeChn, &bColor2Grey);
            alogd("set Color2Grey %d", pContext->mConfigPara.mColor2Grey);
        }

        if (pContext->mConfigPara.mHorizonFlipFlag)
        {
            AW_MPI_VENC_SetHorizonFlip(pContext->mVeChn, pContext->mConfigPara.mHorizonFlipFlag);
            alogd("set HorizonFlip %d", pContext->mConfigPara.mHorizonFlipFlag);
        }

        if (pContext->mConfigPara.mCropEnable)
        {
            VENC_CROP_CFG_S stCropCfg;
            memset(&stCropCfg, 0, sizeof(VENC_CROP_CFG_S));
            stCropCfg.bEnable = pContext->mConfigPara.mCropEnable;
            stCropCfg.Rect.X = pContext->mConfigPara.mCropRectX;
            stCropCfg.Rect.Y = pContext->mConfigPara.mCropRectY;
            stCropCfg.Rect.Width = pContext->mConfigPara.mCropRectWidth;
            stCropCfg.Rect.Height = pContext->mConfigPara.mCropRectHeight;
            AW_MPI_VENC_SetCrop(pContext->mVeChn, &stCropCfg);
            alogd("set Crop %d, [%d][%d][%d][%d]", stCropCfg.bEnable, stCropCfg.Rect.X, stCropCfg.Rect.Y, stCropCfg.Rect.Width, stCropCfg.Rect.Height);
        }

        //test PIntraRefresh
        if(pContext->mConfigPara.mIntraRefreshBlockNum > 0)
        {
            VencCyclicIntraRefresh stIntraRefresh;
            memset(&stIntraRefresh, 0, sizeof(VencCyclicIntraRefresh));
            stIntraRefresh.bEnable = 1;
            stIntraRefresh.nBlockNumber = pContext->mConfigPara.mIntraRefreshBlockNum;
            ret = AW_MPI_VENC_SetIntraRefresh(pContext->mVeChn, &stIntraRefresh);
            if(ret != SUCCESS)
            {
                aloge("fatal error! set roiBgFrameRate fail[0x%x]!", ret);
            }
            else
            {
                alogd("set intra refresh:%d", stIntraRefresh.nBlockNumber);
            }
        }

        if(pContext->mConfigPara.mbEnableSmart)
        {
            VencSmartFun smartParam;
            memset(&smartParam, 0, sizeof(VencSmartFun));
            smartParam.smart_fun_en = 1;
            smartParam.img_bin_en = 1;
            smartParam.img_bin_th = 0;
            smartParam.shift_bits = 2;
            AW_MPI_VENC_SetSmartP(pContext->mVeChn, &smartParam);
        }

        if(pContext->mConfigPara.mSVCLayer > 0)
        {
            VencH264SVCSkip stSVCSkip;
            memset(&stSVCSkip, 0, sizeof(VencH264SVCSkip));
            stSVCSkip.nTemporalSVC = pContext->mConfigPara.mSVCLayer;
            AW_MPI_VENC_SetH264SVCSkip(pContext->mVeChn, &stSVCSkip);
        }

        /** must be call it before AW_MPI_VENC_GetH264SpsPpsInfo(unbind) and AW_MPI_VENC_StartRecvPic. */
        if(PT_H264 == pContext->mVencChnAttr.VeAttr.Type)
        {
            VENC_PARAM_H264_VUI_S H264Vui;
            memset(&H264Vui, 0, sizeof(VENC_PARAM_H264_VUI_S));
            if(pContext->mConfigPara.mVuiTimingInfoPresentFlag)
            {
                H264Vui.VuiTimeInfo.timing_info_present_flag = 1;
                H264Vui.VuiTimeInfo.fixed_frame_rate_flag = 1;
                H264Vui.VuiTimeInfo.num_units_in_tick = 1000;
                H264Vui.VuiTimeInfo.time_scale = H264Vui.VuiTimeInfo.num_units_in_tick * pContext->mConfigPara.mVideoFrameRate * 2;
            }
            H264Vui.VuiBitstreamRestric.bitstream_restriction_flag = 1;
            AW_MPI_VENC_SetH264Vui(pContext->mVeChn, &H264Vui);
            AW_MPI_VENC_SetH264NalRefIdcNoneZeroValue(pContext->mVeChn, pContext->mConfigPara.NalRefIdcNoneZeroValue);
        }
        else if(PT_H265 == pContext->mVencChnAttr.VeAttr.Type)
        {
            VENC_PARAM_H265_VUI_S H265Vui;
            memset(&H265Vui, 0, sizeof(VENC_PARAM_H265_VUI_S));
            if(pContext->mConfigPara.mVuiTimingInfoPresentFlag)
            {
                H265Vui.VuiTimeInfo.timing_info_present_flag = 1;
                H265Vui.VuiTimeInfo.num_units_in_tick = 1000;
                /* Notices: the protocol syntax states that h265 does not need to be multiplied by 2. */
                H265Vui.VuiTimeInfo.time_scale = H265Vui.VuiTimeInfo.num_units_in_tick * pContext->mConfigPara.mVideoFrameRate;
                H265Vui.VuiTimeInfo.num_ticks_poc_diff_one_minus1 = H265Vui.VuiTimeInfo.num_units_in_tick;
            }
            H265Vui.VuiBitstreamRestric.bitstream_restriction_flag = 1;
            AW_MPI_VENC_SetH265Vui(pContext->mVeChn, &H265Vui);
        }
        if (0 <= pContext->mConfigPara.mSuperFrmMode)
        {
            VENC_SUPERFRAME_CFG_S mSuperFrmParam;
            memset(&mSuperFrmParam, 0, sizeof(VENC_SUPERFRAME_CFG_S));
            mSuperFrmParam.enSuperFrmMode = pContext->mConfigPara.mSuperFrmMode;
            mSuperFrmParam.MaxRencodeTimes = pContext->mConfigPara.mSuperMaxRencodeTimes;
            mSuperFrmParam.MaxP2IFrameBitsRatio = pContext->mConfigPara.mSuperMaxP2IFrameBitsRatio;
            if (0 == pContext->mConfigPara.mSuperIFrmBitsThr || 0 == pContext->mConfigPara.mSuperPFrmBitsThr)
            {
                float cmp_bits = 1.5*1024*1024 / 20;
                float dst_bits = (float)pContext->mConfigPara.mVideoBitRate / pContext->mConfigPara.mVideoFrameRate;
                float bits_ratio = dst_bits / cmp_bits;
                mSuperFrmParam.SuperIFrmBitsThr = (unsigned int)((8.0*200*1024) * bits_ratio);
                mSuperFrmParam.SuperPFrmBitsThr = mSuperFrmParam.SuperIFrmBitsThr / 3;
            }
            else
            {
                mSuperFrmParam.SuperIFrmBitsThr = pContext->mConfigPara.mSuperIFrmBitsThr;
                mSuperFrmParam.SuperPFrmBitsThr = pContext->mConfigPara.mSuperPFrmBitsThr;
            }
            alogd("SuperFrm Mode:%d, MaxRencodeTimes:%d, MaxP2IFrameBitsRatio:%.2f, IBitsThr:%d, PBitsThr:%d",
                mSuperFrmParam.enSuperFrmMode, mSuperFrmParam.MaxRencodeTimes, mSuperFrmParam.MaxP2IFrameBitsRatio,
                mSuperFrmParam.SuperIFrmBitsThr, mSuperFrmParam.SuperPFrmBitsThr);
            AW_MPI_VENC_SetSuperFrameCfg(pContext->mVeChn, &mSuperFrmParam);
        }

        if (PT_H264 == pContext->mVencChnAttr.VeAttr.Type || PT_H265 == pContext->mVencChnAttr.VeAttr.Type)
        {
            if (pContext->mConfigPara.mChromaQPOffsetEnable)
            {
                AW_MPI_VENC_SetChromaQPOffset(pContext->mVeChn, pContext->mConfigPara.mChromaQPOffset);
            }
        }

        if (PT_H264 == pContext->mVencChnAttr.VeAttr.Type)
        {
            if (pContext->mConfigPara.mH264ConstraintFlagEnable)
            {
                AW_MPI_VENC_SetH264ConstraintFlag(pContext->mVeChn, &pContext->mConfigPara.mH264ConstraintFlag);
            }
        }

        if (PT_H264 == pContext->mVencChnAttr.VeAttr.Type || PT_H265 == pContext->mVencChnAttr.VeAttr.Type)
        {
            AW_MPI_VENC_SetVe2IspD2DLimit(pContext->mVeChn, &pContext->mConfigPara.mVe2IspD2DLimit);
        }

        if (PT_H264 == pContext->mVencChnAttr.VeAttr.Type || PT_H265 == pContext->mVencChnAttr.VeAttr.Type)
        {
            int dstWidthAlign = AWALIGN(pContext->mConfigPara.dstWidth, 16);
            int dstHeightAlign = AWALIGN(pContext->mConfigPara.dstHeight, 16);
            if (dstWidthAlign != pContext->mConfigPara.dstWidth || dstHeightAlign != pContext->mConfigPara.dstHeight)
            {
                VencForceConfWin stConfWin;
                memset(&stConfWin, 0, sizeof(VencForceConfWin));
                stConfWin.en_force_conf = 1;
                stConfWin.left_offset = 0;
                stConfWin.right_offset = dstWidthAlign - pContext->mConfigPara.dstWidth;
                stConfWin.top_offset = 0;
                stConfWin.bottom_offset = dstHeightAlign - pContext->mConfigPara.dstHeight;
                alogd("set ForceConfWin en %d, left %d right %d top %d bottom %d", stConfWin.en_force_conf, stConfWin.left_offset,
                    stConfWin.right_offset, stConfWin.top_offset, stConfWin.bottom_offset);
                AW_MPI_VENC_SetForceConfWin(pContext->mVeChn, &stConfWin);
            }
        }

        if (PT_H264 == pContext->mVencChnAttr.VeAttr.Type || PT_H265 == pContext->mVencChnAttr.VeAttr.Type)
        {
            if (pContext->mConfigPara.mVbrOptEnable)
            {
                setRcVbrOptParam(pContext->mVeChn, pContext->mConfigPara.mVbrOptRcPriority, pContext->mConfigPara.mVbrOptRcQualityLevel);
            }
        }

        MPPCallbackInfo cbInfo;
        cbInfo.cookie = (void*)pContext;
        cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
        AW_MPI_VENC_RegisterCallback(pContext->mVeChn, &cbInfo);

        VENC_IspVeLinkAttr stIspVeLinkAttr;
        memset(&stIspVeLinkAttr, 0, sizeof(VENC_IspVeLinkAttr));
        if (pContext->mConfigPara.mIspAndVeLinkageEnable)
        {
            stIspVeLinkAttr.bEnableIsp2Ve = TRUE;
            stIspVeLinkAttr.bEnableVe2Isp = FALSE;
        }
        stIspVeLinkAttr.nVipp = pContext->mViDev;
        AW_MPI_VENC_EnableIspVeLink(pContext->mVeChn, &stIspVeLinkAttr);
        alogd("VencChn[%d] ispVeLink:%d-%d-%d", pContext->mVeChn, stIspVeLinkAttr.bEnableIsp2Ve, stIspVeLinkAttr.bEnableVe2Isp,
            stIspVeLinkAttr.nVipp);

        if (pContext->mConfigPara.mCameraAdaptiveMovingAndStaticEnable)
        {
            setVencLensMovingMaxQp(pContext->mVeChn, pContext->mConfigPara.mVencLensMovingMaxQp);
        }

        return SUCCESS;
    }
}

static ERRORTYPE createViChn(SAMPLE_VIRVI2VENC_S *pContext)
{
    ERRORTYPE ret;

    //create vi channel
    if (pContext->mConfigPara.mOnlineEnable)
    {
        pContext->mViDev = 0;
        alogd("online: only vipp0 & Vechn0 support online.");
    }
    else
    {
        pContext->mViDev = pContext->mConfigPara.mVippDev;
    }
    pContext->mIspDev = 0;
    pContext->mViChn = 0;

    ret = AW_MPI_VI_CreateVipp(pContext->mViDev);
    if (ret != SUCCESS)
    {
        aloge("fatal error! AW_MPI_VI CreateVipp failed");
    }

    memset(&pContext->mViAttr, 0, sizeof(VI_ATTR_S));
    if (pContext->mConfigPara.mOnlineEnable)
    {
        pContext->mViAttr.mOnlineEnable = 1;
        pContext->mViAttr.mOnlineShareBufNum = pContext->mConfigPara.mOnlineShareBufNum;
    }
    pContext->mViAttr.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    pContext->mViAttr.memtype = V4L2_MEMORY_MMAP;
    pContext->mViAttr.format.pixelformat = map_PIXEL_FORMAT_E_to_V4L2_PIX_FMT(pContext->mConfigPara.srcPixFmt);
    pContext->mViAttr.format.field = V4L2_FIELD_NONE;
    pContext->mViAttr.format.colorspace = pContext->mConfigPara.mColorSpace;
    pContext->mViAttr.format.width = pContext->mConfigPara.srcWidth;
    pContext->mViAttr.format.height = pContext->mConfigPara.srcHeight;
    pContext->mViAttr.nbufs =  pContext->mConfigPara.mViBufferNum;
    alogd("vipp use %d v4l2 buffers, colorspace: 0x%x", pContext->mViAttr.nbufs, pContext->mViAttr.format.colorspace);
    pContext->mViAttr.nplanes = 2;
    pContext->mViAttr.wdr_mode = pContext->mConfigPara.wdr_en;
    alogd("wdr_mode %d", pContext->mViAttr.wdr_mode);
    pContext->mViAttr.fps = pContext->mConfigPara.mSrcFrameRate;
    pContext->mViAttr.drop_frame_num = pContext->mConfigPara.mViDropFrameNum;
    ret = AW_MPI_VI_SetVippAttr(pContext->mViDev, &pContext->mViAttr);
    if (ret != SUCCESS)
    {
        aloge("fatal error! AW_MPI_VI SetVippAttr failed");
    }
#if ISP_RUN
    AW_MPI_ISP_Run(pContext->mIspDev);
#endif

    // Saturation change
    if (pContext->mConfigPara.mSaturationChange)
    {
        int nSaturationValue = 0;
        AW_MPI_ISP_GetSaturation(pContext->mIspDev, &nSaturationValue);
        alogd("current SaturationValue: %d", nSaturationValue);
        nSaturationValue = nSaturationValue + pContext->mConfigPara.mSaturationChange;
        AW_MPI_ISP_SetSaturation(pContext->mIspDev, nSaturationValue);
        AW_MPI_ISP_GetSaturation(pContext->mIspDev, &nSaturationValue);
        alogd("after change, SaturationValue: %d", nSaturationValue);
    }

    ViVirChnAttrS stVirChnAttr;
    memset(&stVirChnAttr, 0, sizeof(ViVirChnAttrS));
    stVirChnAttr.mbRecvInIdleState = TRUE;
    ret = AW_MPI_VI_CreateVirChn(pContext->mViDev, pContext->mViChn, &stVirChnAttr);
    if (ret != SUCCESS)
    {
        aloge("fatal error! createVirChn[%d] fail!", pContext->mViChn);
    }
    ret = AW_MPI_VI_EnableVipp(pContext->mViDev);
    if (ret != SUCCESS)
    {
        aloge("fatal error! enableVipp fail!");
    }
    return ret;
}

static ERRORTYPE prepare(SAMPLE_VIRVI2VENC_S *pContext)
{
    ERRORTYPE result = FAILURE;

    if (createViChn(pContext) != SUCCESS)
    {
        aloge("create vi chn fail");
        return result;
    }

    if (createVencChn(pContext) != SUCCESS)
    {
        aloge("create venc chn fail");
        return result;
    }

    if (strlen(pContext->mConfigPara.dstVideoFile) > 0)
    {
        pContext->mOutputFileFp = fopen(pContext->mConfigPara.dstVideoFile, "wb+");
        if (NULL == pContext->mOutputFileFp)
        {
            aloge("fatal error! can't open file[%s]", pContext->mConfigPara.dstVideoFile);
            return result;
        }
        else
        {
            alogd("open %s success", pContext->mConfigPara.dstVideoFile);
        }
    }
    else
    {
        pContext->mOutputFileFp = NULL;
        alogw("user not set dstVideoFile, so do not save stream!!!");
    }

    if ((pContext->mViDev >= 0 && pContext->mViChn >= 0) && pContext->mVeChn >= 0)
    {
        MPP_CHN_S ViChn = {MOD_ID_VIU, pContext->mViDev, pContext->mViChn};
        MPP_CHN_S VeChn = {MOD_ID_VENC, 0, pContext->mVeChn};

        AW_MPI_SYS_Bind(&ViChn, &VeChn);
    }

    if (pContext->mConfigPara.enable_mjpeg_insert_dual_stream)
        result = createDualStream(pContext);

    return 0;
}

static ERRORTYPE start(SAMPLE_VIRVI2VENC_S *pContext)
{
    ERRORTYPE ret = SUCCESS;

    alogd("start");

    ret = AW_MPI_VI_EnableVirChn(pContext->mViDev, pContext->mViChn);
    if (ret != SUCCESS)
    {
        alogd("VI enable error!");
        return FAILURE;
    }

    if (pContext->mVeChn >= 0)
    {
        AW_MPI_VENC_StartRecvPic(pContext->mVeChn);
    }

    if (pContext->mConfigPara.mMBSuminfoEnable)
    {
        VencMBSumInfo stMbSumInfo;
        memset(&stMbSumInfo, 0, sizeof(VencMBSumInfo));
        ret = AW_MPI_VENC_GetMBSuminfo(pContext->mVeChn, &stMbSumInfo);
        if (ret != SUCCESS)
        {
            alogd("AW_MPI_VENC_GetMBSuminfo failed!");
            return FAILURE;
        }
    }

    if (pContext->mConfigPara.enable_mjpeg_insert_dual_stream)
        startDualStream(pContext);

    return ret;
}

static ERRORTYPE stop(SAMPLE_VIRVI2VENC_S *pContext)
{
    ERRORTYPE ret = SUCCESS;

    alogd("stop");

    if (pContext->mConfigPara.enable_mjpeg_insert_dual_stream)
        destroyDualStream(pContext);

    if (pContext->mViChn >= 0)
    {
        AW_MPI_VI_DisableVirChn(pContext->mViDev, pContext->mViChn);
    }

    if (pContext->mVeChn >= 0)
    {
        alogd("stop venc");
        AW_MPI_VENC_StopRecvPic(pContext->mVeChn);
    }

    if (pContext->mVeChn >= 0)
    {
        alogd("destory venc");
        //AW_MPI_VENC_ResetChn(pContext->mVeChn);
        AW_MPI_VENC_DestroyChn(pContext->mVeChn);
        pContext->mVeChn = MM_INVALID_CHN;
    }
    if (pContext->mViChn >= 0)
    {
        AW_MPI_VI_DestroyVirChn(pContext->mViDev, pContext->mViChn);
        AW_MPI_VI_DisableVipp(pContext->mViDev);
    #if ISP_RUN
        AW_MPI_ISP_Stop(pContext->mIspDev);
    #endif
        AW_MPI_VI_DestroyVipp(pContext->mViDev);
    }

    if (pContext->mOutputFileFp)
    {
        fclose(pContext->mOutputFileFp);
        pContext->mOutputFileFp = NULL;
    }

    return SUCCESS;
}

static void *GetEncoderFrameThread(void *pThreadData)
{
    SAMPLE_VIRVI2VENC_S *pContext = (SAMPLE_VIRVI2VENC_S*)pThreadData;
    int ret = 0;
    int count = 0;
    VENC_CHN nVencChn = pContext->mVeChn;
    char mThreadName[32];
    unsigned int last_tick = 0;

    sprintf(mThreadName, "getStream%d", nVencChn);
    prctl(PR_SET_NAME, (unsigned long)mThreadName, 0, 0, 0);

    //set spspps
    VencHeaderData SpsPpsInfo;
    if (pContext->mConfigPara.mVideoEncoderFmt == PT_H264)
    {
        ret = AW_MPI_VENC_GetH264SpsPpsInfo(pContext->mVeChn, &SpsPpsInfo);
        if (SUCCESS == ret)
        {
            if(SpsPpsInfo.nLength && pContext->mOutputFileFp)
            {
                fwrite(SpsPpsInfo.pBuffer, 1, SpsPpsInfo.nLength, pContext->mOutputFileFp);
            }
        }
        else
        {
            alogd("AW_MPI_VENC_GetH264SpsPpsInfo failed!\n");
            ret = -1;
        }
    }
    else if(pContext->mConfigPara.mVideoEncoderFmt == PT_H265)
    {
        ret = AW_MPI_VENC_GetH265SpsPpsInfo(pContext->mVeChn, &SpsPpsInfo);
        if (SUCCESS == ret)
        {
            if (SpsPpsInfo.nLength && pContext->mOutputFileFp)
            {
                fwrite(SpsPpsInfo.pBuffer, 1, SpsPpsInfo.nLength, pContext->mOutputFileFp);
            }
        }
        else
        {
            alogd("AW_MPI_VENC_GetH265SpsPpsInfo failed!\n");
            ret = -1;
        }
    }

    VENC_STREAM_S VencFrame;
    VENC_PACK_S venc_pack;
    VencFrame.mPackCount = 1;
    VencFrame.mpPack = &venc_pack;

    alogd("start run");

    while (0 == pContext->mExitFlag)
    {
        if((ret = AW_MPI_VENC_GetStream(nVencChn, &VencFrame, 4000)) < 0) //6000(25fps) 4000(30fps)
        {
            alogd("VeChn[%d] get stream failed! ret=0x%x", nVencChn, ret);
            continue;
        }
        else
        {
            // check I/P frame
            if (pContext->mConfigPara.mReqIDREnable)
            {
                if (pContext->mConfigPara.mVideoEncoderFmt == PT_H264)
                {
                    if (H264E_NALU_ISLICE == VencFrame.mpPack->mDataType.enH264EType)
                    {
                        alogd("H264 get I frame\n");
                    }
                    else
                    {
                        //alogd("H264 get P frame\n");
                    }
                }
                else if(pContext->mConfigPara.mVideoEncoderFmt == PT_H265)
                {
                    if (H265E_NALU_ISLICE == VencFrame.mpPack->mDataType.enH265EType)
                    {
                        alogd("H265 get I frame\n");
                    }
                    else
                    {
                        //alogd("H265 get P frame\n");
                    }
                }
            }

            alogv("Venc stream cnt %d, addr %p %p %p, Len %d %d %d", count,
                VencFrame.mpPack->mpAddr0, VencFrame.mpPack->mpAddr1, VencFrame.mpPack->mpAddr2,
                VencFrame.mpPack->mLen0, VencFrame.mpPack->mLen1, VencFrame.mpPack->mLen2);

            if(VencFrame.mpPack != NULL && VencFrame.mpPack->mLen0 && pContext->mOutputFileFp)
            {
                fwrite(VencFrame.mpPack->mpAddr0, 1, VencFrame.mpPack->mLen0, pContext->mOutputFileFp);
            }
            if(VencFrame.mpPack != NULL && VencFrame.mpPack->mLen1 && pContext->mOutputFileFp)
            {
                fwrite(VencFrame.mpPack->mpAddr1, 1, VencFrame.mpPack->mLen1, pContext->mOutputFileFp);
            }

            ret = AW_MPI_VENC_ReleaseStream(nVencChn, &VencFrame);
            if(ret < 0)
            {
                alogd("falied error,release failed!!!\n");
            }

            if (pContext->mOutputFileFp == NULL)
            {
                unsigned int cur_tick = getSysTickMs();
                if (last_tick == 0)
                    alogd("VeChn[%d] stream cnt %d, cur tick %d ms for first stream", nVencChn, count, cur_tick);
                else
                    alogd("VeChn[%d] stream cnt %d, cur tick %d ms, interval %d ms", nVencChn, count, cur_tick, cur_tick - last_tick);
                last_tick = cur_tick;
            }
        }

        // request IDR
        if (pContext->mConfigPara.mReqIDREnable)
        {
            if ((0 == count%100) && (count > 0))
            {
            #if (0==TEST_QUICK_OUTPUT_I_FRAME)
                ret = AW_MPI_VENC_RequestIDR(nVencChn, TRUE);
                if (ret)
                    aloge("fatal error! VeChn[%d] req IDR failed, ret=%d", nVencChn, ret);
                else
                    alogw("VeChn[%d] req IDR", nVencChn);
            #else
                //pause, clear vbv, force I frame, start.
                usleep(500*1000);
                ret = AW_MPI_VENC_Pause(nVencChn);
                if (ret != SUCCESS)
                {
                    aloge("fatal error! VeChn[%d] pause failed:0x%x", nVencChn, ret);
                }
                ret = AW_MPI_VENC_ResetOutStream(nVencChn);
                if (ret != SUCCESS)
                {
                    aloge("fatal error! VeChn[%d] reset out stream failed:0x%x", nVencChn, ret);
                }
                ret = AW_MPI_VENC_RequestIDR(nVencChn, TRUE);
                if (ret != SUCCESS)
                {
                    aloge("fatal error! VeChn[%d] req IDR failed:0x%x", nVencChn, ret);
                }
                else
                {
                    alogw("VeChn[%d] req IDR", nVencChn);
                }
                ret = AW_MPI_VENC_StartRecvPic(nVencChn);
                if (ret != SUCCESS)
                {
                    aloge("fatal error! VeChn[%d] start failed:0x%x", nVencChn, ret);
                }
            #endif
            }
        }

        // dynamic setting of VeRefFrameLbcMode
        if (pContext->mConfigPara.mDynamicSetVeRefFrameLbcModeEnable)
        {
            if (0 == count%100)
            {
                VENC_CHN_ATTR_S stVencAttr;
                memset(&stVencAttr, 0, sizeof(VENC_CHN_ATTR_S));
                AW_MPI_VENC_GetChnAttr(nVencChn, &stVencAttr);
                if (VENC_REF_FRAME_LBC_MODE_NO_LOSSY == stVencAttr.VeAttr.mVeRefFrameLbcMode)
                {
                    alogd("******** vencChn[%d] change VeRefFrameLbcMode no lossy -> 1.5x ********", nVencChn);
                    stVencAttr.VeAttr.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_1_5X;
                    AW_MPI_VENC_SetChnAttr(nVencChn, &stVencAttr);
                }
                if (VENC_REF_FRAME_LBC_MODE_2_5X == stVencAttr.VeAttr.mVeRefFrameLbcMode)
                {
                    alogd("******** vencChn[%d] change VeRefFrameLbcMode 2.5x -> no lossy ********", nVencChn);
                    stVencAttr.VeAttr.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_NO_LOSSY;
                    AW_MPI_VENC_SetChnAttr(nVencChn, &stVencAttr);
                }
                if (VENC_REF_FRAME_LBC_MODE_2_0X == stVencAttr.VeAttr.mVeRefFrameLbcMode)
                {
                    alogd("******** vencChn[%d] change VeRefFrameLbcMode 2.0x -> 2.5x ********", nVencChn);
                    stVencAttr.VeAttr.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_2_5X;
                    AW_MPI_VENC_SetChnAttr(nVencChn, &stVencAttr);
                }
                if (VENC_REF_FRAME_LBC_MODE_DEFAULT == stVencAttr.VeAttr.mVeRefFrameLbcMode ||
                    VENC_REF_FRAME_LBC_MODE_1_5X == stVencAttr.VeAttr.mVeRefFrameLbcMode)
                {
                    alogd("******** vencChn[%d] change VeRefFrameLbcMode 1.5x -> 2.0x ********", nVencChn);
                    stVencAttr.VeAttr.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_2_0X;
                    AW_MPI_VENC_SetChnAttr(nVencChn, &stVencAttr);
                }
            }
        }

        count++;
    }

    alogd("exit");

    return NULL;
}

int main(int argc, char** argv)
{
    int result = -1;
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

    printf("sample_virvi2venc running!\n");
    SAMPLE_VIRVI2VENC_S *pContext = (SAMPLE_VIRVI2VENC_S* )malloc(sizeof(SAMPLE_VIRVI2VENC_S));

    if (pContext == NULL)
    {
        aloge("malloc struct fail");
        result = FAILURE;
        goto _err0;
    }
    if (InitVirvi2VencData(pContext) != SUCCESS)
    {
        return -1;
    }
    gpVirvi2VencData = pContext;
    cdx_sem_init(&pContext->mSemExit, 0);

    /* register process function for SIGINT, to exit program. */
    if (signal(SIGINT, handle_exit) == SIG_ERR)
    {
        aloge("can't catch SIGSEGV");
    }

    if (parseCmdLine(pContext, argc, argv) != SUCCESS)
    {
        aloge("parse cmdline fail");
        result = FAILURE;
        goto err_out_0;
    }
    char *pConfPath = NULL;
    if(argc > 1)
    {
        pConfPath = pContext->mCmdLinePara.mConfigFilePath;
    }
        
    if (loadConfigPara(pContext, pConfPath) != SUCCESS)
    {
        aloge("load config file fail");
        result = FAILURE;
        goto err_out_0;
    }
    alogd("ViDropFrameNum=%d", pContext->mConfigPara.mViDropFrameNum);

    if (pContext->mConfigPara.enable_mjpeg_insert_dual_stream) {
        if (pContext->mConfigPara.mVideoEncoderFmt != PT_MJPEG) {
            alogw("insert dual stream function only MJPEG suspport!");
            result = FAILURE;
            goto err_out_0;
        }
    }

    pContext->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->mSysConf);
    AW_MPI_SYS_Init();

    if (prepare(pContext) != SUCCESS)
    {
        aloge("prepare fail!");
        goto err_out_3;
    }

    result = pthread_create(&pContext->mThreadId, NULL, GetEncoderFrameThread, pContext);
    if (result != 0)
    {
        aloge("fatal error! create Msg Queue Thread fail[%d]", result);
        goto err_out_3;
    }
    else
    {
        alogd("create Msg Queue Thread success! threadId[0x%x]", &pContext->mThreadId);
    }

    start(pContext);

    //test roi.
    int i = 0;
    ERRORTYPE ret;
    VENC_ROI_CFG_S stMppRoiBlockInfo;
    memset(&stMppRoiBlockInfo, 0, sizeof(VENC_ROI_CFG_S));
    for(i=0; i<pContext->mConfigPara.mRoiNum; i++)
    {
        stMppRoiBlockInfo.Index = i;
        stMppRoiBlockInfo.bEnable = TRUE;
        stMppRoiBlockInfo.bAbsQp = TRUE;
        stMppRoiBlockInfo.Qp = pContext->mConfigPara.mRoiQp;
        stMppRoiBlockInfo.Rect.X = 128*i;
        stMppRoiBlockInfo.Rect.Y = 128*i;
        stMppRoiBlockInfo.Rect.Width = 128;
        stMppRoiBlockInfo.Rect.Height = 128;
        ret = AW_MPI_VENC_SetRoiCfg(pContext->mVeChn, &stMppRoiBlockInfo);
        if(ret != SUCCESS)
        {
            aloge("fatal error! set roi[%d] fail[0x%x]!", i, ret);
        }
        else
        {
            alogd("set roiIndex:%d, Qp:%d-%d, Rect[%d,%d,%dx%d]", i, stMppRoiBlockInfo.bAbsQp, stMppRoiBlockInfo.Qp, 
                stMppRoiBlockInfo.Rect.X, stMppRoiBlockInfo.Rect.Y, stMppRoiBlockInfo.Rect.Width, stMppRoiBlockInfo.Rect.Height);
        }
    }
    
    if(pContext->mConfigPara.mRoiNum>0 && pContext->mConfigPara.mRoiBgFrameRateEnable)
    {
        VENC_ROIBG_FRAME_RATE_S stRoiBgFrmRate;
        ret = AW_MPI_VENC_GetRoiBgFrameRate(pContext->mVeChn, &stRoiBgFrmRate);
        if(ret != SUCCESS)
        {
            aloge("fatal error! get roiBgFrameRate fail[0x%x]!", ret);
        }
        alogd("get roi bg frame rate:%d-%d", stRoiBgFrmRate.mSrcFrmRate, stRoiBgFrmRate.mDstFrmRate);
        if (pContext->mConfigPara.mRoiBgFrameRateAttenuation)
        {
            stRoiBgFrmRate.mDstFrmRate = stRoiBgFrmRate.mSrcFrmRate/pContext->mConfigPara.mRoiBgFrameRateAttenuation;
        }
        else
        {
            stRoiBgFrmRate.mDstFrmRate = stRoiBgFrmRate.mSrcFrmRate;
        }
        if(stRoiBgFrmRate.mDstFrmRate <= 0)
        {
            stRoiBgFrmRate.mDstFrmRate = 1;
        }
        ret = AW_MPI_VENC_SetRoiBgFrameRate(pContext->mVeChn, &stRoiBgFrmRate);
        if(ret != SUCCESS)
        {
            aloge("fatal error! set roiBgFrameRate fail[0x%x]!", ret);
        }
        alogd("set roi bg frame rate param:%d-%d", stRoiBgFrmRate.mSrcFrmRate, stRoiBgFrmRate.mDstFrmRate);
    }

    //test orl
    RGN_ATTR_S stRgnAttr;
    RGN_CHN_ATTR_S stRgnChnAttr;
    memset(&stRgnAttr, 0, sizeof(RGN_ATTR_S));
    memset(&stRgnChnAttr, 0, sizeof(RGN_CHN_ATTR_S));
    MPP_CHN_S viChn = {MOD_ID_VIU, pContext->mViDev, pContext->mViChn};
    for(i=0; i<pContext->mConfigPara.mOrlNum; i++)
    {
        stRgnAttr.enType = ORL_RGN;
        ret = AW_MPI_RGN_Create(i, &stRgnAttr);
        if(ret != SUCCESS)
        {
            aloge("fatal error! why create ORL region fail?[0x%x]", ret);
            break;
        }
        stRgnChnAttr.bShow = TRUE;
        stRgnChnAttr.enType = ORL_RGN;
        stRgnChnAttr.unChnAttr.stOrlChn.enAreaType = AREA_RECT;
        stRgnChnAttr.unChnAttr.stOrlChn.stRect.X = i*120;
        stRgnChnAttr.unChnAttr.stOrlChn.stRect.Y = i*60;
        stRgnChnAttr.unChnAttr.stOrlChn.stRect.Width = 100;
        stRgnChnAttr.unChnAttr.stOrlChn.stRect.Height = 50;
        stRgnChnAttr.unChnAttr.stOrlChn.mColor = 0xFF0000 >> ((i % 3)*8);
        stRgnChnAttr.unChnAttr.stOrlChn.mThick = 6;
        stRgnChnAttr.unChnAttr.stOrlChn.mLayer = i;
        ret = AW_MPI_RGN_AttachToChn(i, &viChn, &stRgnChnAttr);
        if(ret != SUCCESS)
        {
            aloge("fatal error! why attach to vi channel[%d,%d] fail?", pContext->mViDev, pContext->mViChn);
        }
        
    }

    if(pContext->mConfigPara.mOrlNum > 0)
    {
        alogd("sleep 10s ...");
        sleep(10);
    }
    for(i=0; i<pContext->mConfigPara.mOrlNum; i++)
    {
        ret = AW_MPI_RGN_Destroy(i);
        if(ret != SUCCESS)
        {
            aloge("fatal error! why destory region:%d fail?", i);
        }
    }

    alogd("start test, wait for %d s", pContext->mConfigPara.mTestDuration);

    if (pContext->mConfigPara.mTestDuration > 0)
    {
        cdx_sem_down_timedwait(&pContext->mSemExit, pContext->mConfigPara.mTestDuration*1000);
    }
    else
    {
        cdx_sem_down(&pContext->mSemExit);
    }

    alogd("stop test");

    pContext->mExitFlag = 1;
    pthread_join(pContext->mThreadId, NULL);
err_out_3:
    stop(pContext);
    result = 0;
err_out_1:
    AW_MPI_SYS_Exit();

err_out_0:
    cdx_sem_deinit(&pContext->mSemExit);
    free(pContext);
    gpVirvi2VencData = pContext = NULL;
_err0:
    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    log_quit();
    return result;
}
