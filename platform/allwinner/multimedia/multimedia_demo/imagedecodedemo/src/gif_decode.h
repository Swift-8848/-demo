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
/*
 * =====================================================================================
 *
 *       Filename:  gif_decode.h
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  2022年03月21日 09时55分48秒
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  langaojie
 *   Organization:
 *
 * =====================================================================================
 */
#ifndef __GIF_DECODE_H__
#define __GIF_DECODE_H__
#include "gif_dec.h"

typedef enum
{
    GIF_STATUS_STOP,
    GIF_STATUS_PLAY,
}gif_status_e;

typedef enum
{
    GIF_MODE_CIRCLE,
    GIF_MODE_ONCE,
}gif_mode_e;

typedef struct
{
    void *addr;
    int width;
    int height;
}gif_buf_t;

typedef struct
{
    int x;
    int y;
    int w;
    int h;
}gif_rect_t;

typedef struct
{
    int (*display_frame)(void *src_buf, int src_width, int src_height);
    int (*rotate_frame)(void *src_buf, int src_width, int src_height, int rotate, void *dst_buf);
    int (*scaler_frame)(void *src_buf, int src_width, int src_height,\
                        void *dst_buf, int dst_width, int dst_height);
    int (*get_disp_para)(gif_rect_t *rect, int *scn_w, int *scn_h);
    void* (*requst_buf)(int size);
    void  (*free_buf)(void *viraddr);
}gif_cb_vector_t;



typedef struct
{
    int mode;
    int scaler;
    int rotate;
    int screen_width;
    int screen_height;
    gif_rect_t disp_area;
}gif_start_para_t;

typedef struct
{
    gif_start_para_t para;  //启动参数
    int status;             //播放状态
    int is_busy;            //线程状态
    int is_finish;          //播放一次完毕
    int is_first_frame_finish;  //播放完成第一帧
    gif_buf_t prev_buf;     //显示buffer
    gif_buf_t next_buf;     //预加载buffer
    gif_info_t *gif_info;   //当前gif信息
    gif_cb_vector_t cb;
}gif_ctrl_t;


//解码gif，用于动态显示
int gif_play_init(void);            //初始化gif播放器
int gif_play_exit(void);            //退出gif播放器
int gif_play_start(char *filename,int mode); //播放指定gif图片，循环播放
int gif_play_stop(void);            //停止播放
int gif_play_set_callback(gif_cb_vector_t *cb);    //设置回调，实现显示、旋转、缩放、内存操作
int gif_play_is_finish(void);       //是否播放完成一次
int gif_wait_first_frame(void);

//解码gif第一帧,用于静态显示
int gif_decode_sw(char *filename, void *output_buf, unsigned int *width, unsigned int *height, int *comp);


#endif