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
#ifndef __SAMPLE_VIRVI2VENC_H__
#define __SAMPLE_VIRVI2VENC_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <pthread.h>

#include "mm_comm_sys.h"
#include "mpi_sys.h"

#include "mm_comm_vi.h"
#include "mpi_vi.h"
#include <mpi_isp.h>

#include "vencoder.h"
#include "mpi_venc.h"
#include "mm_comm_video.h"

#include "mm_comm_mux.h"
#include "mpi_mux.h"

#include "tmessage.h"
#include "tsemaphore.h"

#include <memoryAdapter.h>
#include "sc_interface.h"

#include <confparser.h>


#define MAX_FILE_PATH_LEN  (128)

typedef enum H264_PROFILE_E
{
   H264_PROFILE_BASE = 0,
   H264_PROFILE_MAIN,
   H264_PROFILE_HIGH,
}H264_PROFILE_E;

typedef enum H265_PROFILE_E
{
   H265_PROFILE_MAIN = 0,
   H265_PROFILE_MAIN10,
   H265_PROFILE_STI11,
}H265_PROFILE_E;

typedef struct venc_in_frame_s
{
    VIDEO_FRAME_INFO_S  mFrame;
    struct list_head mList;
}VENC_IN_FRAME_S, *PTR_VENC_IN_FRAME_S;

typedef struct CmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_LEN];
}CMDLINEPARAM_S;

typedef struct Virvi2Venc_Config
{
    char dstVideoFile[MAX_FILE_PATH_LEN];

    int srcWidth;
    int srcHeight;
    int srcPixFmt;
    int mSrcFrameRate;
    enum v4l2_colorspace mColorSpace;
    int dstWidth;
    int dstHeight;
    int mViDropFrameNum;   // for offline
    int mVencDropFrameNum; // for online
    int mViBufferNum;
    int mSaturationChange;

    int mVippDev;
    int mVeChn;

    int mVideoEncoderFmt;
    int mVideoFrameRate;
    int mVideoBitRate;
    int mTestDuration;

    int mVeFreq; // MHz

    int mVbrOptEnable;
    int mVbrOptRcPriority;
    int mVbrOptRcQualityLevel;

    int mProductMode;
    //int mSensorType;
    int mKeyFrameInterval;
    int mRcMode;

    int mInitQp;
    int mMinIQp;
    int mMaxIQp;
    int mMinPQp;
    int mMaxPQp;
    int mEnMbQpLimit;

    int mMovingTh;
    int mQuality;
    int mPBitsCoef;
    int mIBitsCoef;

    int mGopMode;
    int mGopSize;
    int mAdvancedRef_Base;
    int mAdvancedRef_Enhance;
    int mAdvancedRef_RefBaseEn;
    int mEnableFastEnc;
    BOOL mbEnableSmart;
    int mSVCLayer;  //0, 2, 3, 4
    int mEncodeRotate;  //clockwise.
    int mEncUseProfile;

    BOOL mColor2Grey;
    s2DfilterParam m2DnrPara;
    Venc3dFilterParam m3DnrPara;
    int mRoiNum;
    int mRoiQp;
    BOOL mRoiBgFrameRateEnable;
    int mRoiBgFrameRateAttenuation;
    int mIntraRefreshBlockNum;
    int mOrlNum;
    BOOL mHorizonFlipFlag; // mirror

    int mVbvBufferSize;  //unit:Byte
    int mVbvThreshSize;  //unit:Byte

    BOOL mMBSuminfoEnable;

    /* crop params */
    BOOL mCropEnable;
    int mCropRectX;
    int mCropRectY;
    int mCropRectWidth;
    int mCropRectHeight;

    int mVuiTimingInfoPresentFlag;
    unsigned char NalRefIdcNoneZeroValue;

    int mOnlineEnable;
    int mOnlineShareBufNum;

    int wdr_en;

    int mEncppEnable;

    int mIspAndVeLinkageEnable;
    BOOL mCameraAdaptiveMovingAndStaticEnable;
    int mVencLensMovingMaxQp;

    int mSuperFrmMode;
    int mSuperMaxRencodeTimes;
    float mSuperMaxP2IFrameBitsRatio;
    int mSuperIFrmBitsThr;
    int mSuperPFrmBitsThr;

    VencTargetBitsClipParam mBitsClipParam;

    int EnIFrmMbRcMoveStatusEnable;
    int EnIFrmMbRcMoveStatus;

    int mBitsRatioEnable;
    VencIPTargetBitsRatio mBitsRatio;

    int mReqIDREnable;
    int mDynamicSetVeRefFrameLbcModeEnable;

    int mChromaQPOffsetEnable;
    int mChromaQPOffset;

    int mH264ConstraintFlagEnable;
    VencH264ConstraintFlag mH264ConstraintFlag;

    VencVe2IspD2DLimit mVe2IspD2DLimit;

    int mVeRefFrameLbcMode;
    int mVeRecRefBufReduceEnable;

    int enable_mjpeg_insert_dual_stream;
    int dual_stream_vipp_dev;
    int dual_stream_width;
    int dual_stream_height;
    int dual_stream_src_framerate;
    int dual_stream_dst_framerate;
    int dual_stream_bitrate;
    int dual_stream_type;
    int dual_stream_product_mode;
}VIRVI2VENC_CONFIG_S;

struct dual_stream_context {
    VI_DEV vi_dev;
    VI_CHN vi_chn;
    VENC_CHN ve_chn;
    int dual_stream_task_running;
    pthread_t dual_stream_task_trd;
};

typedef struct SAMPLE_VIRVI2VENC_S
{
    VIRVI2VENC_CONFIG_S mConfigPara;
    CMDLINEPARAM_S mCmdLinePara;

    FILE* mOutputFileFp;

    cdx_sem_t mSemExit;

    MPP_SYS_CONF_S mSysConf;

    VI_ATTR_S mViAttr;
    ISP_DEV mIspDev;
    VI_DEV mViDev;
    VI_CHN mViChn;

    VENC_CHN_ATTR_S mVencChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    VENC_CHN mVeChn;

    struct dual_stream_context dual_stream;

    pthread_t mThreadId;
    int mExitFlag;
}SAMPLE_VIRVI2VENC_S;

#endif //#define __SAMPLE_VIRVI2VENC_H__
