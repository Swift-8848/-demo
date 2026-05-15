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
#define LOG_TAG "g2d_scale"
#include <utils/plat_log.h>

#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys_linux_ioctl.h>

#include <PIXEL_FORMAT_E_g2d_format_convert.h>
#include "V4l2Camera/sunxi_camera_v2.h"
#include "g2d_scale.h"

/**
  use g2d to convert picture format to dst_format, scale picture size to dst_size, and rotate. But rotate forbid scale.
  e.g. nv12@640x360 -> rgb888@640x360
  We think srcFrameBuffer and dstFrameBuffer of pScaleInfo are all iommu memory that are alloc by ion.

  @return
    0:success
    -1:fail
*/
int ScalePictureByG2d(ScalePictureParam *pScaleInfo, int nG2dFd)
{
    int ret = 0;
    g2d_blt_h blit;
    g2d_fmt_enh eSrcFormat, eDstFormat;
    g2d_color_gmt eSrcG2dColorSpace, eDstG2dColorSpace;

    //check if scale when rotate.
    if (180 == pScaleInfo->nRotate)
    {
        if ((pScaleInfo->mSrcValidRect.Width != pScaleInfo->mDstValidRect.Width)
            || (pScaleInfo->mSrcValidRect.Height != pScaleInfo->mDstValidRect.Height))
        {
            aloge("fatal error! g2d rotate forbid scale![%dx%d][%dx%d]", pScaleInfo->mSrcValidRect.Width,
                pScaleInfo->mSrcValidRect.Height, pScaleInfo->mDstValidRect.Width, pScaleInfo->mDstValidRect.Height);
            return -1;
        }
    }
    else if ((90 == pScaleInfo->nRotate) || (270 == pScaleInfo->nRotate))
    {
        if ((pScaleInfo->mSrcValidRect.Width != pScaleInfo->mDstValidRect.Height)
            || (pScaleInfo->mSrcValidRect.Height != pScaleInfo->mDstValidRect.Width))
        {
            aloge("fatal error! g2d rotate forbid scale![%dx%d][%dx%d]", pScaleInfo->mSrcValidRect.Width,
                pScaleInfo->mSrcValidRect.Height, pScaleInfo->mDstValidRect.Width, pScaleInfo->mDstValidRect.Height);
            return -1;
        }
    }

    ret = convert_PIXEL_FORMAT_E_to_g2d_fmt_enh(pScaleInfo->eSrcPixFormat, &eSrcFormat);
    if(ret!=SUCCESS)
    {
        aloge("fatal error! src pixel format[0x%x] is invalid!", pScaleInfo->eSrcPixFormat);
        return -1;
    }
    ret = convert_PIXEL_FORMAT_E_to_g2d_fmt_enh(pScaleInfo->eDstPixFormat, &eDstFormat);
    if(ret!=SUCCESS)
    {
        aloge("fatal error! dst pixel format[0x%x] is invalid!", pScaleInfo->eDstPixFormat);
        return -1;
    }
    ret = convert_v4l2_colorspace_to_g2d_color_gmt(pScaleInfo->eSrcColorSpace, &eSrcG2dColorSpace);
    if(ret!=SUCCESS)
    {
        aloge("fatal error! v4l2 color space[0x%x] is invalid!", pScaleInfo->eSrcColorSpace);
        return -1;
    }
    ret = convert_v4l2_colorspace_to_g2d_color_gmt(pScaleInfo->eDstColorSpace, &eDstG2dColorSpace);
    if(ret!=SUCCESS)
    {
        aloge("fatal error! dst v4l2 color space[0x%x] is invalid!", pScaleInfo->eDstColorSpace);
        return -1;
    }

    //config blit
    memset(&blit, 0, sizeof(g2d_blt_h));
    switch (pScaleInfo->nRotate)
    {
    case 0:
        blit.flag_h = G2D_ROT_0;
        break;
    case 90:
        blit.flag_h = G2D_ROT_90;
        break;
    case 180:
        blit.flag_h = G2D_ROT_180;
        break;
    case 270:
        blit.flag_h = G2D_ROT_270;
        break;
    default:
        aloge("fatal error! rotation[%d] is invalid!", pScaleInfo->nRotate);
        blit.flag_h = G2D_BLT_NONE_H;
        return -1;
    }
    if (pScaleInfo->bHFlip)
    {
        blit.flag_h |= G2D_ROT_H;
    }
    if (pScaleInfo->bVFlip)
    {
        blit.flag_h |= G2D_ROT_V;
    }
    //alogd("src format[0x%x] -> dst format[0x%x]", eSrcFormat, eDstFormat);
    //blit.src_image_h.bbuff = 1;
    //blit.src_image_h.color = 0xff;
    blit.src_image_h.format = eSrcFormat;
    blit.src_image_h.laddr[0] = pScaleInfo->mSrcPhyAddrs[0];
    blit.src_image_h.laddr[1] = pScaleInfo->mSrcPhyAddrs[1];
    blit.src_image_h.laddr[2] = pScaleInfo->mSrcPhyAddrs[2];
    //blit.src_image_h.haddr[] =
    blit.src_image_h.width = pScaleInfo->mSrcPicSize.Width;
    blit.src_image_h.height = pScaleInfo->mSrcPicSize.Height;
    blit.src_image_h.align[0] = 0;
    blit.src_image_h.align[1] = 0;
    blit.src_image_h.align[2] = 0;
    blit.src_image_h.clip_rect.x = pScaleInfo->mSrcValidRect.X;
    blit.src_image_h.clip_rect.y = pScaleInfo->mSrcValidRect.Y;
    blit.src_image_h.clip_rect.w = pScaleInfo->mSrcValidRect.Width;
    blit.src_image_h.clip_rect.h = pScaleInfo->mSrcValidRect.Height;
    blit.src_image_h.gamut = eSrcG2dColorSpace;
    blit.src_image_h.bpremul = 0;
    //blit.src_image_h.alpha = 0xff;
    blit.src_image_h.mode = G2D_PIXEL_ALPHA;   //G2D_PIXEL_ALPHA, G2D_GLOBAL_ALPHA
    blit.src_image_h.fd = -1;
    blit.src_image_h.use_phy_addr = 1;
    //blit.src_image_h.color_range =

    //blit.dst_image_h.bbuff = 1;
    //blit.dst_image_h.color = 0xff;
    blit.dst_image_h.format = eDstFormat;
    blit.dst_image_h.laddr[0] = pScaleInfo->mDstPhyAddrs[0];
    blit.dst_image_h.laddr[1] = pScaleInfo->mDstPhyAddrs[1];
    blit.dst_image_h.laddr[2] = pScaleInfo->mDstPhyAddrs[2];
    //blit.dst_image_h.haddr[] =
    blit.dst_image_h.width = pScaleInfo->mDstPicSize.Width;
    blit.dst_image_h.height = pScaleInfo->mDstPicSize.Height;
    blit.dst_image_h.align[0] = 0;
    blit.dst_image_h.align[1] = 0;
    blit.dst_image_h.align[2] = 0;
    blit.dst_image_h.clip_rect.x = pScaleInfo->mDstValidRect.X;
    blit.dst_image_h.clip_rect.y = pScaleInfo->mDstValidRect.Y;
    blit.dst_image_h.clip_rect.w = pScaleInfo->mDstValidRect.Width;
    blit.dst_image_h.clip_rect.h = pScaleInfo->mDstValidRect.Height;
    blit.dst_image_h.gamut = eDstG2dColorSpace;
    blit.dst_image_h.bpremul = 0;
    //blit.dst_image_h.alpha = 0xff;
    blit.dst_image_h.mode = G2D_PIXEL_ALPHA;   //G2D_PIXEL_ALPHA, G2D_GLOBAL_ALPHA
    blit.dst_image_h.fd = -1;
    blit.dst_image_h.use_phy_addr = 1;
    //blit.dst_image_h.color_range =

    ret = ioctl(nG2dFd, G2D_CMD_BITBLT_H, (unsigned long)&blit);
    if(ret < 0)
    {
        aloge("fatal error! bit-block(image) transfer failed[%d]", ret);
        system("cd /sys/class/sunxi_dump;echo 0x14A8000,0x14A8100 > dump;cat dump");
    }

    return ret;
}

