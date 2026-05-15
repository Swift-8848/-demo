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
/*************************************************************************
    > File Name: convert.h
    > Author:
    > Mail:
    > Created Time:
 ************************************************************************/

#ifndef _CONVERT_H
#define _CONVERT_H

#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

#define WORD  unsigned short
#define DWORD unsigned int
#define LONG  unsigned int


/* Bitmap header */
typedef struct tagBITMAPFILEHEADER {
    WORD bfType;
    DWORD bfSize;
    WORD bfReserved1;
    WORD bfReserved2;
    DWORD bfOffBits;
}__attribute__((packed)) BITMAPFILEHEADER;

/* Bitmap info header */
typedef struct tagBITMAPINFOHEADER {
    DWORD biSize;
    LONG biWidth;
    LONG biHeight;
    WORD biPlanes;
    WORD biBitCount;
    DWORD biCompression;
    DWORD biSizeImage;
    LONG biXPelsPerMeter;
    LONG biYPelsPerMeter;
    DWORD biClrUsed;
    DWORD biClrImportant;
}__attribute__((packed)) BITMAPINFOHEADER;

typedef int (*ConverFunc)(void *rgbData,void *yuvData,int width,int height);

int NV21ToYV12(void *save_YV12,void *NV21,int width,int height);
int YUYVToNV21(void *save_NV21,void *YUYV,int width,int height);
int RGB24ToRGB555(void *RGB555,void *RGB24,int width,int height);
int RGB24ToRGB565(void *RGB565,void *RGB24,int width,int height);
int NV12ToRGB24(void *RGB24,void *NV12,int width,int height);
int NV21ToRGB24(void *RGB24,void *NV21,int width,int height);
int YUV422PToRGB24(void *RGB24,void *YUV422P,int width,int height);
int YUV420ToRGB24(void *RGB24,void *YUV420,int width,int height);
int YVU420ToRGB24(void *RGB24,void *YVU420,int width,int height);
int YUYVToRGB24(void *RGB24,void *YUYV,int width,int height);
int YVYUToRGB24(void *RGB24,void *YVYU,int width,int height);
int UYVYToRGB24(void *RGB24,void *UYVY,int width,int height);
int VYUYToRGB24(void *RGB24,void *VYUY,int width,int height);
int NV16ToRGB24(void *RGB24,void *NV16,int width,int height);
int NV61ToRGB24(void *RGB24,void *NV61,int width,int height);
int YV12ToRGB24(void *RGB24,void *YV12,int width,int height);
int YUVToRGBfile(const char *rgb_path,char *yuv_data,ConverFunc func,int width,int heighti);
int YUVToBMP565(const char *bmp_path,char *yuv_data,ConverFunc func,int width,int height);
int YUVToBMP555(const char *bmp_path,char *yuv_data,ConverFunc func,int width,int height);
int YUVToBMP(const char *bmp_path,char *yuv_data,ConverFunc func,int width,int height);
int saveYUV_NV21(char *path, void *NV21, int width, int height);
int saveY_UV_NV21(char *path, void *NV21, int width, int height);

#endif
