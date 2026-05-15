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

#include "g2d_interface.h"
#include "tiny_player.h"
#define ROTATE_BUFFER_NUM 1
void *g2d_vbuf[ROTATE_BUFFER_NUM];
void *g2d_pbuf[ROTATE_BUFFER_NUM];
int   g2d_buf_fd[ROTATE_BUFFER_NUM];
static int last_width;
static int last_height;
static int buffer_index;

#if TINA_LINUX_SUPPORT
int hw_rotate_enable_lbc(video_frame_para_t *pic, int rotate)
{
//     tmpDispFrm->nLbcMod                       = picture->nLbcLossyComMod;
// tmpDispFrm->bIsLossy                      = picture->bIsLossy;
// tmpDispFrm->bRcEn                         = picture->bRcEn;
// tmpDispFrm->nLbcSize                      = picture->nLbcSize;
    return 0;
}
#endif

int hw_rotate_disable_lbc(video_frame_para_t *pic, int rotate)
{
    __g2d_para_base_t src = {0};
    __g2d_para_base_t dst = {0};
    VideoPicture *frame = pic->h_pic;
    int dst_rotate = 0;
    int dst_width = 0;
    int dst_height = 0;

    switch(rotate)
    {
        case TINY_PLAYER_ROTATE_0:
        dst_rotate = G2D_ROT_0;
        dst_width = frame->nWidth;
        dst_height = frame->nHeight;
        break;
        case TINY_PLAYER_ROTATE_90:
        dst_rotate = G2D_ROT_90;
        dst_width = frame->nHeight;
        dst_height = frame->nWidth;
        break;
        case TINY_PLAYER_ROTATE_180:
        dst_rotate = G2D_ROT_180;
        dst_width = frame->nWidth;
        dst_height = frame->nHeight;
        break;
        case TINY_PLAYER_ROTATE_270:
        dst_rotate = G2D_ROT_270;
        dst_width = frame->nHeight;
        dst_height = frame->nWidth;
        break;
        default:
        dst_rotate = G2D_ROT_0;
        break;
    }

    if(frame->ePixelFormat == PIXEL_FORMAT_YV12)
    {
        if(frame->nWidth != last_width || frame->nHeight != last_height)
        {
            last_width = frame->nWidth;
            last_height = frame->nHeight;
            for(int i=0;i<ROTATE_BUFFER_NUM;i++)
            {
                if(g2d_vbuf[i])
                {
                    mem_pfree(g2d_vbuf[i],0);
                    g2d_vbuf[i] = NULL;
                    g2d_pbuf[i] = NULL;
                    g2d_buf_fd[i] = 0;
                }
            }
            for(int i=0;i<ROTATE_BUFFER_NUM;i++)
            {
                g2d_vbuf[i] = mem_palloc(frame->nWidth * frame->nHeight * 3 / 2);
                memset(g2d_vbuf[i],0,frame->nWidth * frame->nHeight * 3 / 2);
                g2d_pbuf[i] = mem_va2pa(g2d_vbuf[i]);
                g2d_buf_fd[i] = mem_va2fd(g2d_vbuf[i]);
            }
            buffer_index = 0;
        }
        else
        {
            buffer_index++;
            if(buffer_index > (ROTATE_BUFFER_NUM-1))
            {
                buffer_index = 0;
            }
        }

        src.format = G2D_FORMAT_YUV420_PLANAR;
        src.width  = frame->nWidth;
        src.height = frame->nHeight;
        src.clip_rect.x = 0;
        src.clip_rect.y = 0;
        src.clip_rect.w = frame->nWidth;
        src.clip_rect.h = frame->nHeight;
        src.fd = pic->fd;

        dst.format = G2D_FORMAT_YUV420_PLANAR;
        dst.width  = dst_width;
        dst.height = dst_height;
        dst.clip_rect.x = 0;
        dst.clip_rect.y = 0;
        dst.clip_rect.w = dst_width;
        dst.clip_rect.h = dst_height;
        dst.fd = g2d_buf_fd[buffer_index];


        int ret = g2d_ext_rotate(&src, &dst, dst_rotate);

        pic->fd         = g2d_buf_fd[buffer_index];
        pic->width      = dst.width;
        pic->height     = dst.height;

        //修正裁剪域
        {
            int cropStartX  = pic->crop.x;
            int cropStartY  = pic->crop.y;
            int cropWidth   = pic->crop.w;
            int cropHeight  = pic->crop.h;

            if (1 == rotate)
            {
                cropStartX = frame->nHeight - frame->nBottomOffset;
                cropStartY = 0;
                cropWidth  = pic->crop.h;
                cropHeight = pic->crop.w;
            }
            else if(2 == rotate)
            {
                cropStartX = frame->nWidth - frame->nRightOffset;
                cropStartY = frame->nHeight - frame->nBottomOffset;
                cropWidth  = pic->crop.w;
                cropHeight = pic->crop.h;
            }
            else if(3 == rotate)
            {
                cropStartX = 0;
                cropStartY = frame->nWidth - frame->nRightOffset;
                cropWidth  = pic->crop.h;
                cropHeight = pic->crop.w;
            }

            pic->crop.x =  cropStartX;
            pic->crop.y =  cropStartY;
            pic->crop.w =  cropWidth;
            pic->crop.h =  cropHeight;
        }

    }

    return 0;
}

int hw_rotate_frame(video_frame_para_t *pic, int rotate)
{
    if(rotate == 0 || pic == NULL)
    {
        return 0;
    }

#if TINA_LINUX_SUPPORT
    if(pic->h_pic->nLbcLossyComMod > 0)
    {
        hw_rotate_enable_lbc(pic, rotate);
    }
    else
#endif
    {
        hw_rotate_disable_lbc(pic, rotate);
    }
}

