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

#ifndef _SAMPLE_IDENTIFY_QRCODE_H_
#define _SAMPLE_IDENTIFY_QRCODE_H_

#include <plat_type.h>
#include <tsemaphore.h>

#define MAX_FILE_PATH_SIZE  (256)

typedef struct IdentifyQRCode_Cap_S {
    VIDEO_FRAME_INFO_S pstFrameInfo;
    pthread_t thid;
    int mThExitFlag;
    VI_DEV Dev;
    VI_CHN Chn;
    int s32MilliSec;
    void *mpContext;    //SampleIdentifyQRCodeContext*
    unsigned int mCurFrameId;
} IdentifyQRCode_Cap_S;

typedef struct SampleIdentifyQRCodeCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
} SampleIdentifyQRCodeCmdLineParam;

typedef struct SampleIdentifyQRCodeConfig
{
    int DevNum;
    int SrcWidth;
    int SrcHeight;
    int FrameRate;
    unsigned int SrcFormat;
    enum v4l2_colorspace mColorSpace;
    int mViDropFrmCnt;
    int mEncppEnable;
    unsigned int mTestDuration;
    char mStoreDirectory[MAX_FILE_PATH_SIZE];	//e.g.: /mnt/extsd
} SampleIdentifyQRCodeConfig;

typedef struct SampleIdentifyQRCodeContext
{
    SampleIdentifyQRCodeCmdLineParam mCmdLinePara;
    SampleIdentifyQRCodeConfig mConfigPara;

    IdentifyQRCode_Cap_S privCap;
} SampleIdentifyQRCodeContext;

#endif  /* _SAMPLE_IDENTIFY_QRCODE_H_ */
