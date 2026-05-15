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
#ifndef __SAMPLE_VENC_H__
#define __SAMPLE_VENC_H__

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

//#include "tmessage.h"
#include "tsemaphore.h"

#include "mm_common.h"

#include "sample_venc_mem.h"
#include "sample_venc_common.h"
#include <confparser.h>



#define IN_FRAME_BUF_NUM  (6)

#define MAX_FILE_PATH_LEN  (128)


typedef struct VencCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_LEN];
}VENCCMDLINEPARAM_S;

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

typedef struct VencConfig
{
    char intputFile[MAX_FILE_PATH_LEN];
    char outputFile[MAX_FILE_PATH_LEN];

    FILE * fd_in;
    FILE * fd_out;

    int srcWidth;
    int srcHeight;
    int dstWidth;
    int dstHeight;

    PAYLOAD_TYPE_E mVideoEncoderFmt;
    int srcPixFmt;
    int mEncUseProfile;
    int mVideoBitRate;
    int mVideoFrameRate;
    enum v4l2_colorspace mColorSpace;
    ROTATE_E rotate;

    int mRcMode;
    int mGopMode;
    int mGopSize;
    int mProductMode;
    //int mSensorType;
    int mKeyFrameInterval;

    /* VBR/CBR */
    int mInitQp;
    int mMinIQp;
    int mMaxIQp;
    int mMinPQp;
    int mMaxPQp;
    /* FixQp */
    int mIQp;
    int mPQp;
    /* VBR */
    int mMovingTh;
    int mQuality;
    int mPBitsCoef;
    int mIBitsCoef;

    int mTestDuration;
    int mFrontCutFrameNum;
    int mBackCutFrameNum;
    int mReadFrameNum;

    int mOsdEnable;
}VENCCONFIG_S;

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

typedef struct sample_venc_para_s
{
    VENCCONFIG_S mConfigPara;
    VENCCMDLINEPARAM_S mCmdLinePara;

    cdx_sem_t mSemExit;

    MPP_SYS_CONF_S mSysConf;
    VENC_CHN_ATTR_S mVencChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    VENC_CHN mVeChn;

    pthread_t mReadFrmThdId;
    pthread_t mSaveEncThdId;

    char *tmpBuf;

    INPUT_BUF_Q mInBuf_Q;

    BOOL mOverFlag;
    BOOL mFinishWriting;
    BOOL mFinishReading;

    unsigned int* mpGdcLdcProLutData;
    unsigned int mGdcLdcProLutDataLen;
}SAMPLE_VENC_PARA_S;





#endif //#define __SAMPLE_VENC_H__
