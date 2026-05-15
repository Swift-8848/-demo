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
 *       Filename:  de_interface.h
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  2022年02月25日 15时59分40秒
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#ifndef __DE_INTERFACE_H__
#define __DE_INTERFACE_H__
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <stdbool.h>
#include "type.h"
#include "sunxi_display2.h"

#define layer_info_t struct disp_layer_config2

typedef enum
{
	THUMB_FORMAT_YUV420     = 0x0,//设置缩略图格式为yuv（暂未支持）
	THUMB_FORMAT_ARGB	  	= 0x1,//设置缩略图格式为argb
	THUMB_FORMAT_ABGR	  	= 0x2,//设置缩略图格式为argb
	THUMB_FORMAT_RGB		= 0x3,//设置缩略图格式为rgb（暂未支持）
	THUMB_FORMAT_BGR	    = 0x4,//设置缩略图格式为bgr
	THUMB_FORMAT_AUTO       = 0x5,//由解码器设置格式（推荐使用）
} thumb_format_e;

typedef enum{
    LAYER_MODE_NORMAL,
    LAYER_MODE_SCALER,
} layer_mode_e;

typedef struct{
    int x;
    int y;
    int width;
    int height;
} layer_rect_t;

typedef struct{
    int   use_phyaddr;
    void *phyaddr[3];
    int   fd;
    int   width;
    int   height;
    layer_rect_t crop;
    int   format;
} layer_fb_t;



int layer_init(void);
int layer_exit(void);
int layer_format_to_de(thumb_format_e format);
layer_info_t *layer_request_by_mode(layer_mode_e mode);
layer_info_t *layer_request_by_id(int channel_id, int layer_id);
int layer_release(layer_info_t *layer);
int layer_set_enable(layer_info_t *layer, int enable);
int layer_set_fb(layer_info_t *layer, layer_fb_t *fb);
int layer_set_src_rect(layer_info_t *layer, layer_rect_t *rect);
int layer_set_scn_rect(layer_info_t *layer, layer_rect_t *rect);
int layer_set_cache(int enable);
int layer_get_lcd_size(int *width, int *height);

#endif /*endif __DE_INTERFACE_H__*/
