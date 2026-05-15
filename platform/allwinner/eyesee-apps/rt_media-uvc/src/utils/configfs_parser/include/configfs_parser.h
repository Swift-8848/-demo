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
#ifndef __PARSER_UVC_CONFIGFS_H__
#define __PARSER_UVC_CONFIGFS_H__

#define UVC_FORMAT_MJPEG_SUPPORT    (1)
#define UVC_FORMAT_H264_SUPPORT     (1 << 1)
#define UVC_FORMAT_YUYV_SUPPORT     (1 << 2)
#define UVC_FORMAT_NV12_SUPPORT     (1 << 3)

struct uvc_frame
{
    int bFrameIndex;
    int bmCapabilities;
    int dwDefaultFrameInterval;
    int dwFrameInterval;
    int dwMaxBitRate;
    int dwMaxVideoFrameBufferSize;
    int dwMinBitRate;
    int wHeight;
    int wWidth;
};

struct uvc_format
{
    int format; //V4L2_PIX_FMT_H264
    int frame_num;
    struct uvc_frame *frame;
};

struct uvc_configfs_para
{
    int format_num;
    int format_support;     //bit0 MJPEG, bit1 H264, bit2 YUYV, bit3 NV12
    int streaming_maxpacket;
    struct uvc_format *format;
};

struct uvc_configfs_para *init_parser_uvc_configfs(int uvc);

void destroy_parser_uvc_configfs(struct uvc_configfs_para *para);

struct uvc_frame *find_uvc_frame(struct uvc_configfs_para *para, int format_index, int frame_index);

#endif