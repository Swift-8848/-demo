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
#ifndef __FBV_H__
#define __FBV_H__

#include <linux/fb.h>
#include <sys/types.h>

#define FH_ERROR_OK     0
#define FH_ERROR_FILE   1	/* read/access error */
#define FH_ERROR_FORMAT 2	/* file format error */

#define FBV_SUPPORT_PNG

struct framebuffer {
	int fbh;
	unsigned char *fb_base;
	unsigned char *fb_tmp;
	unsigned int screen_x;
	unsigned int screen_y;
	struct fb_var_screeninfo var;
	struct fb_fix_screeninfo fix;
	unsigned int x_stride;
	int cpp;
	int displayed_buffer;
};
struct Image
{
	int width, height;
	unsigned char *rgb;
	unsigned char *fbbuffer;
	unsigned char *alpha;
	int do_free;
	unsigned int x_offs;
	unsigned int y_offs;
};

int fb_init(struct framebuffer *fb);
void fb_release(struct framebuffer *fb);
int fb_show(struct Image *i, struct framebuffer *fb);
int fb_display(unsigned char *rgbbuff, unsigned char * alpha,
               unsigned int x_size, unsigned int y_size,
               unsigned int x_pan, unsigned int y_pan,
               unsigned int x_offs, unsigned int y_offs);
int getCurrentRes(int *x, int *y);

#ifdef FBV_SUPPORT_BMP
int fh_bmp_id(char *name);
int fh_bmp_load(char *name, unsigned char *buffer, unsigned char **alpha, int x,int y);
int fh_bmp_getsize(char *name, int *x, int *y);
#endif

#ifdef FBV_SUPPORT_JPEG
int fh_jpeg_id(char *name);
int fh_jpeg_load(char *name, unsigned char *buffer, unsigned char **alpha, int x,int y);
int fh_jpeg_getsize(char *name, int *x, int *y);
#endif

#ifdef FBV_SUPPORT_PNG
int fh_png_id(char *name);
int fh_png_load(char *name, unsigned char *buffer, unsigned char **alpha, int x,int y);
int fh_png_getsize(char *name, int *x, int *y);
#endif


#ifndef min
#define min(a,b) ((a) < (b) ? (a) : (b))
#endif
#ifndef max
#define max(a,b) ((a) > (b) ? (a) : (b))
#endif

unsigned char * simple_resize(unsigned char * orgin,int ox,int oy,int dx,int dy);
unsigned char * alpha_resize(unsigned char * alpha,int ox,int oy,int dx,int dy);
unsigned char * color_average_resize(unsigned char * orgin,int ox,int oy,int dx,int dy);
unsigned char * rotate(unsigned char *i, int ox, int oy, int rot);
unsigned char * alpha_rotate(unsigned char *i, int ox, int oy, int rot);

#endif

