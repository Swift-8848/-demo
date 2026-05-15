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
#ifndef _SAMPLE_VIRVI_H_
#define _SAMPLE_VIRVI_H_

#include <plat_type.h>
#include <tsemaphore.h>
#include "sample_common_isp.h"

#define MAX_FILE_PATH_SIZE  (256)
#define MAX_CAPTURE_NUM     (4)

typedef struct SampleVirViCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
} SampleVirViCmdLineParam;

typedef struct SampleVirViConfig
{
    int AutoTestCount;
    int GetFrameCount;
    int DevNum;
    int mIspDevNum;
    int PicWidth;
    int PicHeight;
    int FrameRate;
    PIXEL_FORMAT_E PicFormat;
    int mEnableWDRMode;
    enum v4l2_colorspace mColorSpace;
    int mViDropFrmCnt;
    unsigned int mViStitchMode;
    unsigned int mViDmaOverlayEn;
    unsigned int mViDmaOverlayWidth;
    unsigned int mViDmaOverlayHeight;
    unsigned char mViTdmSpeedDownEn;
    unsigned char mViTdmTxValidNum;
    unsigned char mViTdmTxInvalidNum;
    unsigned char mViTdmTxValidNumOffset;
    unsigned char mViStitchIspChannelId;
    unsigned char mIspTestEnable;
    unsigned int  mIspTestIntervalMs;
    unsigned char mDetectMipiDeskEnable;
    unsigned int  mDetectIntervalMs;
    unsigned char mMipiChannel;
    unsigned int mViDmaMergeScalerEn;
    unsigned int mViDmaMergeScalerSensorAWidth;
    unsigned int mViDmaMergeScalerSensorAHeight;
    unsigned int mViDmaMergeScalerSensorBWidth;
    unsigned int mViDmaMergeScalerSensorBHeight;
    unsigned char mViSyncCtrlEnable;
    unsigned int mBkFdMergeEnable;
    unsigned int mBkFdMergeTriglevel;
    unsigned int mBkFdMergeChSel;

} SampleVirViConfig;

typedef struct SampleVirviCap
{
    BOOL mbCapValid;
    BOOL mbExitFlag;
    BOOL mbTrdRunning;
    pthread_t thid;
    VI_DEV Dev;
    ISP_DEV mIspDev;
    VI_CHN Chn;
    int s32MilliSec;
    VIDEO_FRAME_INFO_S pstFrameInfo;
    int mRawStoreNum;   //current save raw picture num
    void *mpContext;    //SampleVirViContext*
    IspApiTestCtrlConfig mIspTestCfg;
    DetMipiDeskCtrlConfig mDetMipiDeskCtrlCfg;

    SampleVirViConfig mConfig;
} SampleVirviCap;

typedef struct SampleVirviSaveBufNode
{
    int mId;
    int mFrmCnt;
    int mDataLen;
    void *mpDataVirAddr;
    int mFrmLen;
    SIZE_S mFrmSize;
    PIXEL_FORMAT_E mFrmFmt;
    void *mpCap;    //SampleVirViContext*

    struct list_head mList;
}SampleVirviSaveBufNode;

typedef struct SampleVirviSaveBufMgrConfig
{
    VI_DEV mSavePicDev;
    int mYuvFrameCount;
    char mYuvFile[MAX_FILE_PATH_SIZE];

    int mRawStoreCount; //the picture number of storing. 0 means don't store pictures.
    int mRawStoreInterval; //n: store one picture of n pictures.
    char mStoreDirectory[MAX_FILE_PATH_SIZE];   //e.g.: /mnt/extsd

    int mSavePicBufferNum;
    int mSavePicBufferLen;
}SampleVirviSaveBufMgrConfig;

typedef struct SampleVirviSaveBufMgr
{
    BOOL mbTrdRunningFlag;
    struct list_head mIdleList;     //SampleVirviSaveBufNode
    struct list_head mReadyList;    //SampleVirviSaveBufNode
    pthread_mutex_t mIdleListLock;
    pthread_mutex_t mReadyListLock;

    SampleVirviSaveBufMgrConfig mConfig;
}SampleVirviSaveBufMgr;

typedef struct SampleVirViContext
{
    SampleVirViCmdLineParam mCmdLinePara;
    SampleVirviCap mCaps[MAX_CAPTURE_NUM];

    int mTestDuration;
    cdx_sem_t mSemExit;
    BOOL mbSaveCsiTrdExitFlag;
    SampleVirviSaveBufMgrConfig mSaveBufMgrConfig;
    SampleVirviSaveBufMgr *mpSaveBufMgr;
} SampleVirViContext;

#endif  /* _SAMPLE_VIRVI_H_ */
