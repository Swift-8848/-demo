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
#ifndef _SAMPLE_UVC2VDECVO_H_
#define _SAMPLE_UVC2VDECVO_H_

#include <plat_type.h>
#include <tsemaphore.h>
#include <mm_comm_uvc.h>
#include <mpi_sys.h>

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleUvc2VdecVoCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleUvc2VdecVoCmdLineParam;

typedef struct SampleUvc2VdecVoConfig
{
    char mDevName[20];
    UVC_CAPTURE_FORMAT mPicFormat;
    int mCaptureVideoBufCnt;
    int mCaptureWidth;
    int mCaptureHeight;
    int mCaptureFrameRate;

    BOOL mbDecodeSubOutEnable;
    int mDecodeSubOutWidthScalePower;
    int mDecodeSubOutHeightScalePower;
    int mDisplayMainX;
    int mDisplayMainY;
    int mDisplayMainWidth;
    int mDisplayMainHeight;
    int mDisplaySubX;
    int mDisplaySubY;
    int mDisplaySubWidth;
    int mDisplaySubHeight;
    int mTestFrameCount;
}SampleUvc2VdecVoConfig;

typedef struct VdecDoubleFrameInfo
{            
    VIDEO_FRAME_INFO_S mMainFrame;  //0: main stream; 1 : sub stream. note: sub stream just for mjepg vdec now!
    int mMainRefCnt;
    VIDEO_FRAME_INFO_S mSubFrame;
    int mSubRefCnt;
}VdecDoubleFrameInfo;

#define MAX_FRAMEPAIR_ARRAY_SIZE (30)
typedef struct SampleUvc2VdecVoContext
{
    SampleUvc2VdecVoCmdLineParam mCmdLineParam;
    SampleUvc2VdecVoConfig  mConfigParam;
    cdx_sem_t mSemExit;
    UVC_CHN mUvcChn;
    MPP_SYS_CONF_S mSysconf;
    VDEC_CHN mVdecChn;
    VO_DEV mVoDev;
    int mUILayer;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;
    VO_CHN mVOChn;
    VO_LAYER mSubVoLayer;
    VO_VIDEO_LAYER_ATTR_S mSubLayerAttr;
    VO_CHN mSubVOChn;

    pthread_mutex_t mFrameLock;
    int mFrameCounter;
    int mHoldFrameNum;
    VdecDoubleFrameInfo mDoubleFrameArray[MAX_FRAMEPAIR_ARRAY_SIZE];
    int mValidDoubleFrameBufferNum;
}SampleUvc2VdecVoContext;


#endif

