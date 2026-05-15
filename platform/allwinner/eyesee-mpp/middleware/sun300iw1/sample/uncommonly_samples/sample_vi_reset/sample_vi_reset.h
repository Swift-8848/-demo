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

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleViResetCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleViResetCmdLineParam;

typedef struct SampleViResetConfig
{
    int mTestCount;
    int mFrameCountStep1;   //capture this number of frames, then reset vi.
    bool mbRunIsp;
    ISP_DEV mIspDev;
    VI_DEV mVippStart;    //vipp0~3
    VI_DEV mVippEnd;    //vipp0~3
    int mPicWidth;
    int mPicHeight;
    int mSubPicWidth;
    int mSubPicHeight;
    int mFrameRate;
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
}SampleViResetConfig;

typedef struct VirViChnInfo 
{
    pthread_t mThid;
    VI_DEV mVipp;
    VI_CHN mVirChn;
    AW_S32 mMilliSec;
    VIDEO_FRAME_INFO_S mFrameInfo;
    int mCaptureFrameCount;    //capture frame number.
} VirViChnInfo;

typedef struct SampleViResetContext
{
    SampleViResetCmdLineParam mCmdLinePara;
    SampleViResetConfig mConfigPara;

    VI_ATTR_S mViAttr;
    VI_CHN mVirChn;
    VirViChnInfo mVirViChnArray[MAX_VIPP_DEV_NUM][MAX_VIR_CHN_NUM];
    int mCaptureNum;
    bool mFirstVippRunFlag; //if vipp lined with isp is running, param is set to front.
    bool mbIspRunningFlag;
    int mTestNum;
    //VIDEO_FRAME_INFO_S mFrameInfo;
}SampleViResetContext;

#endif  /* _SAMPLE_VIRVI_H_ */

