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
#ifndef _SAMPLE_ISPOSD_H_
#define _SAMPLE_ISPOSD_H_

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_clock.h>
#include <mpi_region.h>
#include <mm_comm_venc.h>
#include "rgb_ctrl.h"


#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleIspOsdCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleIspOsdCmdLineParam;

typedef struct SampleIspOsdConfig{
    int mCaptureWidth;
    int mCaptureHeight;
    PIXEL_FORMAT_E mPicFormat;
    int mFrameRate;
    int mBitrate;
    PAYLOAD_TYPE_E EncoderType;

    PIXEL_FORMAT_E mBitmapFormat;
    int overlay_x;
    int overlay_y;

    int InvColEn;
    int InvColMode;
    int InvColLumThresh;
    
    char OutputFilePath[MAX_FILE_PATH_SIZE];
    int mTestDuration;  //unit:s, 0 mean infinite
}SampleIspOsdConfig;

typedef struct SampleIspOsdContext{
    SampleIspOsdCmdLineParam mCmdLinePara;
    SampleIspOsdConfig mConfigPara;
    cdx_sem_t mSemExit;

    MPP_SYS_CONF_S mSysConf;

    ISP_DEV mISPDev;
    VI_DEV mVIDev;
    VI_CHN mVIChn;

    VENC_CHN mVEChn;
    VENC_CHN_ATTR_S mVencChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    volatile BOOL mbEncThreadExitFlag;
    pthread_t mEncThreadId;
    pthread_t ispDebugThreadId;
    pthread_t ispDebugRgbThreadId;

    RGN_HANDLE mOverlayHandle;
    RGB_PIC_S  ispDebugRgb;

    FILE* mOutputFileFp;
}SampleIspOsdContext;

#endif
