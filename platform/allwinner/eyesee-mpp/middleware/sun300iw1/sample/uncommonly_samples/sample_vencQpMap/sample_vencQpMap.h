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
#ifndef __SAMPLE_VENC_QPMAP_H__
#define __SAMPLE_VENC_QPMAP_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <pthread.h>
#include "vencoder.h"
#include "mm_comm_sys.h"
#include "mm_comm_video.h"
#include "mpi_sys.h"
#include "mpi_venc.h"
#include <mpi_region.h>
#include "tsemaphore.h"
#include "mm_common.h"
#include "sample_vencQpMap_config.h"
#include <confparser.h>


#define IN_FRAME_BUF_NUM  (6)
#define MAX_FILE_PATH_SIZE  (256)

typedef struct SampleVencQPMAPCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleVencQPMAPCmdLineParam;

typedef struct SampleVencQPMAPConfig
{
    char inputFile[MAX_FILE_PATH_SIZE];
    char outputFile[MAX_FILE_PATH_SIZE];

    int srcWidth;
    int srcHeight;
    int srcPixFmt;
    enum v4l2_colorspace mColorSpace;

    int dstWidth;
    int dstHeight;

    PAYLOAD_TYPE_E mVideoEncoderFmt;
    int mEncUseProfile;
    int mField;
    int mVideoMaxKeyItl;
    int mVideoBitRate;
    int mVideoFrameRate;

    int mProductMode;
    int mRcMode;

    /* qp params */
    VencQPRange mQpRange;

    /* FixQp params */
    int mIQp;
    int mPQp;

    /* VBR params */
    int mMaxBitRate;
    int mMovingTh;
    int mQuality;
    int mIFrmBitsCoef;
    int mPFrmBitsCoef;

    /* venc cover */
    int cover_enable;
    int cover_x;
    int cover_y;
    int cover_w;
    int cover_h;

    /* venc overlay */
    int overlay_enable;
    PIXEL_FORMAT_E mBitmapFormat;
    int overlay_x;
    int overlay_y;
    int overlay_w;
    int overlay_h;

    /* qp map */
    int bModeMapEn;
    int bLambdaMapEn;
    int bQpMapEn;
    int bSplitMapEn;
    VencMbModeLambdaQpMap mMapLow;
    VencMbSplitMap mMapHigh;

    int mVencRoiEnable;

    int mTestDuration;
}SampleVencQPMAPConfig;

/* frame mgr */
typedef struct IN_FRAME_NODE_S
{
    VIDEO_FRAME_INFO_S  mFrame;
    struct list_head mList;
}IN_FRAME_NODE_S;

typedef struct INPUT_BUF_Q
{
    int mFrameNum;

    struct list_head mIdleList;
    struct list_head mReadyList;
    struct list_head mUseList;
    pthread_mutex_t mIdleListLock;
    pthread_mutex_t mReadyListLock;
    pthread_mutex_t mUseListLock;
}INPUT_BUF_Q;

/* QpMap get params */
// mad_qp_sse
typedef struct sH264GetMbInfo
{
    unsigned char type;
    unsigned char mad;
    unsigned char qp;
    unsigned int  sse;
    unsigned int  mv_x;
    unsigned int  mv_y;
}sH264GetMbInfo;

/* sample Context */
typedef struct sGetMbInfo
{
    sH264GetMbInfo *mb;
}sGetMbInfo;

typedef struct SampleVencQPMAPContext
{
    SampleVencQPMAPConfig mConfigPara;
    SampleVencQPMAPCmdLineParam mCmdLinePara;

    cdx_sem_t mSemExit;

    FILE *pFpInput;
    FILE *pFpOutput;

    MPP_SYS_CONF_S mSysConf;
    VENC_CHN_ATTR_S mVencChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    VENC_CHN mVeChn;

    pthread_t mReadFrmThdId;
    pthread_t mSaveEncThdId;
    BOOL mOverFlag;

    char *tmpBuf;
    INPUT_BUF_Q mInBuf_Q;

    VencMBModeCtrl  mMBModeCtrl;
    VencMBSumInfo   mMbSumInfo;

    sGetMbInfo mGetMbInfo;
    unsigned int mMbNum;

    RGN_HANDLE mOverlayHandle;
    RGN_HANDLE mCoverHandle;
}SampleVencQPMAPContext;

#endif //#define __SAMPLE_VENC_QPMAP_H__
