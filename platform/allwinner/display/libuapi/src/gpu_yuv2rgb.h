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
#ifndef _GPU_YUV2RGB_H_
#define _GPU_YUV2RGB_H_

#ifdef SUNXI_DISPLAY_GPU
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <GLES2/gl2.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2ext.h>
#include <EGL/fbdev_window.h>
#include <libdrm/drm_fourcc.h>
#include <time.h>
#include <sys/time.h>

/*FORMAT*/
#define FORMAT_YUV420 0
#define FORMAT_NV12 1
#define FORMAT_NV21 2
#define FORMAT_YU12 3
#define FORMAT_YV12 4
#define FORMAT_YUYV 5
#define FORMAT_RGBA8888 6
#define FORMAT_RGB565 7
#define FORMAT_ARGB8888 8
/*EGL*/
static EGLDisplay dpy;
static EGLSurface surface;
static EGLContext context;
fbdev_window Ewin;

EGLImageKHR input_img;
EGLImageKHR output_img;

GLuint vertex_shader;
GLuint fragment_shader;
GLuint program;
static GLint vTexSamplerHandler;
GLuint outputFbo;
GLuint outputRbo;

#define GPU_IONBUF 0
#define GPU_FRAMEBUFFER 1

typedef struct {
    unsigned int window_height;
    unsigned int window_width;
    unsigned int depth;
    unsigned int fsaa;
} mmark_context;

typedef struct {
    int cropx;
    int cropy;
    int cropwidth;
    int cropheight;
    int srcwidth;
    int srcheight;
    int srcformat;
} Srcresource;

typedef struct {
    int dstx;
    int dsty;
    int dstwidth;
    int dstheight;
    int dstformat;
    int screenheight;
} Dstresource;

void InitGLResource(int flag);
void DestoryGLResource(int flag);
int ShaderYUVtoRGB(Dstresource * dst_resource);
int ShaderYUVtoRGB_toionbuf(Dstresource * dst_resource);
int gl_createSRCKHR(int dma_fd, Srcresource * src_resource);
void DestorySrcKHR();
EGLImageKHR gl_createDSTKHR(int output_fd, Dstresource * dst_resource);
void DestoryDstKHR(EGLImageKHR swap_img);
#endif
#endif
