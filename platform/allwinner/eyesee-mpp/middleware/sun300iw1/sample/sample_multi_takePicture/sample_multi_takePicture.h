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

#ifndef _SAMPLE_TAKE_PICTURE_H_
#define _SAMPLE_TAKE_PICTURE_H_

#include <plat_type.h>
#include <tsemaphore.h>

#define MAX_FILE_PATH_SIZE  (256)

typedef struct SampleTakePictureCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
} SampleTakePictureCmdLineParam;

enum TAKE_PICTURE_MODE_E
{
    TAKE_PICTURE_MODE_NULL = 0,
    TAKE_PICTURE_MODE_NORMAL,   // stream off -> stream on -> take picture -> stream off -> stream on
    TAKE_PICTURE_MODE_FAST,     // same as normal mode but do not need to stream off/on, use preview capture setting.
    TAKE_PICTURE_MODE_CONTINUOUS, //fast mode, take picture more times, need set PictureInterval(if 0, encode frame by frame), need set PictureNumber.
};

typedef struct SampleTakePictureConfig
{
    int DevNum;
    int IspDev;
    int ViStitchIspChannelId;
    int SrcWidth;
    int SrcHeight;
    int FrameRate;
    unsigned int stitch_mode;
    unsigned int tdm_spdn_en;
    unsigned int SrcFormat;
    unsigned int OutputFormat;
    enum v4l2_colorspace mColorSpace;
    int mViDropFrmCnt;

    enum TAKE_PICTURE_MODE_E mTakePictureMode;
    int mTakePictureNum;
    int mTakePictureInterval;
    int mJpegWidth;
    int mJpegHeight;
    char mStoreDirectory[MAX_FILE_PATH_SIZE];   //e.g.: /mnt/extsd

    int mEncodeRotate;
    int mHorizonFlipFlag;

    BOOL mCropEnable;
    int mCropRectX;
    int mCropRectY;
    int mCropRectWidth;
    int mCropRectHeight;

    unsigned int mThumbWidth;
    unsigned int mThumbHeight;
    int mThumbQuality;
    int mThumbSaveFlag;

    int mEncppEnable;
    unsigned int mVeFreq;
    unsigned int mOnline;
    unsigned int mTdmTxValidNum;
    unsigned int mTdmTxInvalidNum;
    unsigned int mTdmTxValidOffset;
} SampleTakePictureConfig;

typedef struct TakePicture_Cap_S {
    pthread_t thid;
    VI_DEV Dev;
    VI_CHN Chn;
    int s32MilliSec;
    VIDEO_FRAME_INFO_S pstFrameInfo;
    SampleTakePictureConfig mConfigPara;
    void *mpContext;    //SampleTakePictureContext*

    int mRawStoreNum;
    int mJpegStoreNum;

    VENC_CHN mChn;
    VENC_CHN_ATTR_S mChnAttr;
    VENC_PARAM_JPEG_S mJpegParam;
    VENC_EXIFINFO_S mExifInfo;
    VENC_STREAM_S mOutStream;
    VENC_JPEG_THUMB_BUFFER_S mJpegThumbBuf;
    cdx_sem_t mSemFrameBack;
    unsigned int mCurFrameId;
} TakePicture_Cap_S;

typedef struct SampleTakePictureContext
{
    SampleTakePictureCmdLineParam mCmdLinePara;
    TakePicture_Cap_S privCap[MAX_VIPP_DEV_NUM][MAX_VIR_CHN_NUM];
} SampleTakePictureContext;

#endif  /* _SAMPLE_TAKE_PICTURE_H_ */
