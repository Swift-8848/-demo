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
 *       Filename:  g2d_interface.h
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  2022年02月25日 16时00分30秒
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#ifndef __G2D_INTERFACE_H__
#define __G2D_INTERFACE_H__
#include "g2d_driver_enh.h"

typedef enum{
	G2D_ROTATE_0,
	G2D_ROTATE_90,
	G2D_ROTATE_180,
	G2D_ROTATE_270,
	G2D_ROTATE_H,
	G2D_ROTATE_V,
	G2D_ROTATE_MAX,
}__g2d_rotate_mode;

typedef struct {
	int x;
	int y;
	unsigned int w;
	unsigned int h;
} g2d_rect_t;

typedef struct
{
    int alpha;
    int alpha_mode;
	int format;
	unsigned int width;
	unsigned int height;
    unsigned int length;
	g2d_rect_t clip_rect;
    unsigned long vir_addr[3];
    unsigned long phy_addr[3];
	int fd;
} __g2d_para_base_t;

int g2d_init(void);
int g2d_exit(void);
int g2d_ext_fill(__g2d_para_base_t *src,unsigned int color);
int g2d_base_blt(__g2d_para_base_t *src,__g2d_para_base_t *dst,g2d_blt_flags blt_cmd);
int g2d_base_bld(__g2d_para_base_t *src, __g2d_para_base_t *dst, int src_num, g2d_bld_cmd_flag g2d_bld_cmd);
int g2d_ext_bld_alpha(__g2d_para_base_t *src, __g2d_para_base_t *dst, int src_num);
int g2d_ext_rotate(__g2d_para_base_t *src,__g2d_para_base_t *dst,int angle);
int g2d_ext_blt_conver(__g2d_para_base_t *src,__g2d_para_base_t *dst);
int g2d_format_conver(__g2d_para_base_t *src, __g2d_para_base_t *dst);


#endif /*__G2D_INTERFACE_H__*/
