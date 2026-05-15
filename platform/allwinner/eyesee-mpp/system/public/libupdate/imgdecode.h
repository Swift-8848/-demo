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

#ifndef __IMAGE_DECODE_H____
#define __IMAGE_DECODE_H____    1

//////////////////////////#include "../types.h"
//------------------------------------------------------------------------------------------------------------
#define PLUGIN_TYPE             IMGDECODE_PLUGIN_TYPE
#define PLUGIN_NAME             "imgDecode"             //scott note
#define PLUGIN_VERSION          0x0100
#define PLUGIN_AUTHOR           "scottyu"
#define PLUGIN_COPYRIGHT        "scottyu"

//------------------------------------------------------------------------------------------------------------
//插件的通用接口
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
// image 解析接口
//------------------------------------------------------------------------------------------------------------
#ifndef u32
typedef unsigned int u32;
#endif

#ifndef uint
typedef unsigned int uint;
#endif

#ifndef uchar
typedef unsigned char uchar;
#endif


typedef void *HIMAGE;
typedef void *HIMAGEITEM;

extern HIMAGE Img_Open(char * ImageFile);

extern long long Img_GetSize(HIMAGE hImage);

extern HIMAGEITEM Img_OpenItem(HIMAGE hImage, char * MainType, char * subType);

extern long long Img_GetItemSize(HIMAGE hImage, HIMAGEITEM hItem);

extern unsigned int Img_GetItemStart(HIMAGE hImage, HIMAGEITEM hItem);

extern unsigned int Img_ReadItem(HIMAGE hImage, HIMAGEITEM hItem, void *buffer, unsigned int buffer_size);

extern unsigned int Img_ReadItem_Continue(HIMAGE hImage, HIMAGEITEM hItem, void *buffer, unsigned int buffer_size, unsigned int file_offset);

extern int Img_CloseItem(HIMAGE hImage, HIMAGEITEM hItem);

extern void Img_Close(HIMAGE hImage);

//------------------------------------------------------------------------------------------------------------
// THE END !
//------------------------------------------------------------------------------------------------------------

#endif //__IMAGE_DECODE_H____
