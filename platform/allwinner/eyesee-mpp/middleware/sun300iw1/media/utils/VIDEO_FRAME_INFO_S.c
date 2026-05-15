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
//#define LOG_NDEBUG 0
#define LOG_TAG "video_frame_info"
#include <utils/plat_log.h>

#include "plat_errno.h"
#include "plat_type.h"

#include <VIDEO_FRAME_INFO_S.h>

ERRORTYPE getVideoFrameBufferSizeInfo(PARAM_IN VIDEO_FRAME_INFO_S *pFrame, PARAM_OUT VideoFrameBufferSizeInfo *pSizeInfo)
{
    if(NULL == pFrame || NULL == pSizeInfo)
    {
        aloge("fatal error! pFrame[%p], pSizeInfo[%p]", pFrame, pSizeInfo);
        return FAILURE;
    }
    ERRORTYPE ret = SUCCESS;
    switch(pFrame->VFrame.mPixelFormat)
    {
        case MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420:
        case MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420:
        case MM_PIXEL_FORMAT_AW_NV21M:
            pSizeInfo->mYSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight;
            pSizeInfo->mUSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight/2;
            pSizeInfo->mVSize = 0;
            break;
        case MM_PIXEL_FORMAT_YVU_PLANAR_420:
        case MM_PIXEL_FORMAT_YUV_PLANAR_420:
            pSizeInfo->mYSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight;
            pSizeInfo->mUSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight/4;
            pSizeInfo->mVSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight/4;
            break;
        case MM_PIXEL_FORMAT_YUV_AW_AFBC:
        case MM_PIXEL_FORMAT_YUV_AW_LBC_2_0X:
        case MM_PIXEL_FORMAT_YUV_AW_LBC_2_5X:
        case MM_PIXEL_FORMAT_YUV_AW_LBC_1_5X:
        case MM_PIXEL_FORMAT_YUV_AW_LBC_1_0X:
            pSizeInfo->mYSize = pFrame->VFrame.mStride[0];
            pSizeInfo->mUSize = pFrame->VFrame.mStride[1];
            pSizeInfo->mVSize = pFrame->VFrame.mStride[2];
            break;
        case MM_PIXEL_FORMAT_RAW_SBGGR8:
        case MM_PIXEL_FORMAT_RAW_SGBRG8:
        case MM_PIXEL_FORMAT_RAW_SGRBG8:
        case MM_PIXEL_FORMAT_RAW_SRGGB8:
            pSizeInfo->mYSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight;
            pSizeInfo->mUSize = 0;
            pSizeInfo->mVSize = 0;
            break;
        case MM_PIXEL_FORMAT_RAW_SBGGR10:
        case MM_PIXEL_FORMAT_RAW_SGBRG10:
        case MM_PIXEL_FORMAT_RAW_SGRBG10:
        case MM_PIXEL_FORMAT_RAW_SRGGB10:
            pSizeInfo->mYSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight*10/8;
            pSizeInfo->mUSize = 0;
            pSizeInfo->mVSize = 0;
            break;
        case MM_PIXEL_FORMAT_RAW_SBGGR12:
        case MM_PIXEL_FORMAT_RAW_SGBRG12:
        case MM_PIXEL_FORMAT_RAW_SGRBG12:
        case MM_PIXEL_FORMAT_RAW_SRGGB12:
            pSizeInfo->mYSize = pFrame->VFrame.mWidth*pFrame->VFrame.mHeight*12/8;
            pSizeInfo->mUSize = 0;
            pSizeInfo->mVSize = 0;
            break;
        default:
            aloge("fatal error! not support pixel format[0x%x]", pFrame->VFrame.mPixelFormat);
            ret = FAILURE;
            break;
    }
    return ret;
}

