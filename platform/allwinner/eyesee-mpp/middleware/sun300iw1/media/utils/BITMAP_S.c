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
#define LOG_TAG "BITMAP_S"
#include <utils/plat_log.h>

#include "plat_errno.h"
#include "plat_type.h"

#include <BITMAP_S.h>

#define SWAP(px, py)        \
    do {                    \
        unsigned int tmp;   \
        tmp = *(px);        \
        *(px) = *(py);      \
        *(py) = tmp;        \
    } while (0)

int BITMAP_S_GetdataSize(PARAM_IN const BITMAP_S *pBitmap)
{
    int nSize = 0;
    if(NULL == pBitmap)
    {
        aloge("fatal error! pBitmap == NULL, return!");
        return 0;
    }
    switch(pBitmap->mPixelFormat)
    {
        case MM_PIXEL_FORMAT_RGB_1555:
        case MM_PIXEL_FORMAT_RGB_4444:
            nSize = pBitmap->mWidth * pBitmap->mHeight * 2;
            break;
        case MM_PIXEL_FORMAT_RGB_8888:
            nSize = pBitmap->mWidth * pBitmap->mHeight * 4;
            break;
        default:
            aloge("fatal error! unknown pixel format[0x%x]", pBitmap->mPixelFormat);
            break;
    }
    return nSize;
}

ERRORTYPE BITMAP_S_FlipData(PARAM_INOUT BITMAP_S *pBitmap, PARAM_IN BMP_FLIP_FLAG_E flip_dir)
{
    ERRORTYPE ret = SUCCESS;
    int width = pBitmap->mWidth;
    int height = pBitmap->mHeight;

    if (flip_dir < BMP_FLIP_NONE || flip_dir > BMP_FLIP_BOTH_FLIP)
    {
        aloge("fatal error! unknown flip direction[%d]!", flip_dir);
        ret = FAILURE;
        return ret;
    }

    switch (pBitmap->mPixelFormat)
    {
        case MM_PIXEL_FORMAT_RGB_1555:
        {
            unsigned short *data = pBitmap->mpData;
            if (flip_dir & BMP_FLIP_HFLIP)
            {
                for (int i = 0; i < height; i++)
                {
                    for (int j = 0; j < width/2; j++)
                        SWAP(data+i*width+j, data+(i+1)*width-1-j);
                }
            }
            if (flip_dir & BMP_FLIP_VFLIP)
            {
                for (int i = 0; i < width; i++)
                {
                    for (int j = 0; j < height/2; j++)
                        SWAP(data+j*width+i, data+(height-j-1)*width+i);
                }
            }
            break;
        }
        case MM_PIXEL_FORMAT_RGB_8888:
        {
            unsigned int *data = pBitmap->mpData;
            if (flip_dir & BMP_FLIP_HFLIP)
            {
                for (int i = 0; i < height; i++)
                {
                    for (int j = 0; j < width/2; j++)
                        SWAP(data+i*width+j, data+(i+1)*width-1-j);
                }
            }
            if (flip_dir & BMP_FLIP_VFLIP)
            {
                for (int i = 0; i < width; i++)
                {
                    for (int j = 0; j < height/2; j++)
                        SWAP(data+j*width+i, data+(height-j-1)*width+i);
                }
            }
            break;
        }
        default:
        {
            aloge("fatal error! unknown pixel format[0x%x]", pBitmap->mPixelFormat);
            ret = FAILURE;
            break;
        }
    }

    return ret;
}
