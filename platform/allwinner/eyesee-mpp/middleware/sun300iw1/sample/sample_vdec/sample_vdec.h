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

#ifndef _SAMPLE_VDEC_H_
#define _SAMPLE_VDEC_H_

#include <plat_type.h>
#include <tsemaphore.h>

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleVDecCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleVDecCmdLineParam;

typedef struct SampleVDecConfig
{
    char mYuvFilePath[MAX_FILE_PATH_SIZE];  //dst file
    int mJpegNum;
    char mJpegOneFilePath[MAX_FILE_PATH_SIZE]; //jpeg src file for one file
    char mJpegMultiFilePath[MAX_FILE_PATH_SIZE]; //jpeg src file for multi files
    char mH264VbsPath[MAX_FILE_PATH_SIZE];  //h264 vbs file
    char mH264LenPath[MAX_FILE_PATH_SIZE];  //h264 len file
    char mH265VbsPath[MAX_FILE_PATH_SIZE];  //h265 vbs file
    char mH265LenPath[MAX_FILE_PATH_SIZE];  //h265 len file
    PAYLOAD_TYPE_E mType;
    int mOutputPixelFormat;
    int mVdecBufSize;
    int mVideoWidth; //video stream frame size
    int mVideoHeight;
    int mVdecMaxWidth; //vdec max output frame size.
    int mVdecMaxHeight;
    int mVdecExtraFrameNum;
}SampleVDecConfig;

typedef struct SampleVDecContext
{
    SampleVDecCmdLineParam mCmdLinePara;
    SampleVDecConfig mConfigPara;

    FILE *mFpSrcFile;   //src
    FILE *mFpDstFile;   //dst

    MPP_SYS_CONF_S mSysConf;
    VDEC_CHN mVDecChn;
    VDEC_CHN_ATTR_S mVDecAttr;
}SampleVDecContext;

#endif  /* _SAMPLE_VDEC_H_ */

