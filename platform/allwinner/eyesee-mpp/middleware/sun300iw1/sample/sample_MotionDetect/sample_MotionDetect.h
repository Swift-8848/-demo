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
#ifndef _SAMPLE_MOTIONDETECT_H_
#define _SAMPLE_MOTIONDETECT_H_

#include <plat_type.h>

#define MAX_FILE_PATH_SIZE  (256)

typedef struct SampleMotionDetectCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleMotionDetectCmdLineParam;

typedef struct SampleMotionDetectZoneInfo
{
    int left_up_x;
    int left_up_y;
    int left_bottom_x;
    int left_bottom_y;
    int right_bottom_x;
    int right_bottom_y;
    int right_up_x;
    int right_up_y;
}SampleMotionDetectZoneInfo;

typedef struct SampleMotionDetectConfig
{
    int mEncoderCount;
    int mDevNum;
    PIXEL_FORMAT_E mSrcPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    int mSrcWidth;
    int mSrcHeight;
    int mSrcFrameRate;
    PAYLOAD_TYPE_E mEncoderType;
    int mDstWidth;
    int mDstHeight;
    int mDstFrameRate;
    int mDstBitRate;
    int mOnlineEnable;
    int mOnlineShareBufNum;
    char mOutputFilePath[MAX_FILE_PATH_SIZE];
    int mIspAndVeLinkageEnable;

    int motionAlarm_on;
    int motionAlarm_sensitivity;

    int motionAlarm_support_zone;
    int motionAlarm_left_up_x;
    int motionAlarm_left_up_y;
    int motionAlarm_left_bottom_x;
    int motionAlarm_left_bottom_y;
    int motionAlarm_right_bottom_x;
    int motionAlarm_right_bottom_y;
    int motionAlarm_right_up_x;
    int motionAlarm_right_up_y;

    int motionAlarm_update_interval;
    int motionAlarm_useDefaultCfgEnable;
    int motionAlarm_HorizontalRegionNum;
    int motionAlarm_VerticalRegionNum;

    int motionAlarm_Threshold_High;
    int motionAlarm_Threshold_MediumHigh;
    int motionAlarm_Threshold_Default;
    int motionAlarm_Threshold_MediumLow;
    int motionAlarm_Threshold_Low;
}SampleMotionDetectConfig;

typedef struct SampleMotionDetectContext
{
    SampleMotionDetectCmdLineParam mCmdLinePara;
    SampleMotionDetectConfig mConfigPara;

    ISP_DEV mIspDev;
    VI_DEV mViDev;
    VI_CHN mViChn;
    VENC_CHN mVeChn;

    VI_ATTR_S mViAttr;
    VENC_CHN_ATTR_S mVEncChnAttr;
    VENC_RC_PARAM_S mVEncRcParam;
    VENC_FRAME_RATE_S mVencFrameRateConfig;

    FILE* mOutputFileFp;

    int mbExitFlag;
    BOOL bMotionSearchEnable;
    VencMotionSearchResult mMotionResult;
}SampleMotionDetectContext;

#endif  /* _SAMPLE_MOTIONDETECT_H_ */

