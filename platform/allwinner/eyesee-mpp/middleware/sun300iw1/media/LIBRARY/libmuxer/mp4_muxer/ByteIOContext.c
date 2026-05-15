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
#define LOG_TAG "ByteIOContext"
#include <utils/plat_log.h>

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>

#include <encoder_type.h>
#include "Mp4Muxer.h"
#include "ByteIOContext.h"

void put_buffer_cache(void *mov, ByteIOContext *s, char *buf, int size)
{
#if 0
    int64_t tm1, tm2, tm3;
    tm1 = CDX_GetNowUs();
#endif
	//mov->mpFsWriter->fsWrite(mov->mpFsWriter, buf, size);
    s->fsWrite(s, buf, size);
#if 0
    tm2 = CDX_GetNowUs();
    if((tm2-tm1)/1000 > 40)
    {
        if(mov->tracks[0].enc)
        {
            alogd("[%dx%d]Be careful, forbid to appear this case: fwrite [%d]kByte, [%lld]ms >40ms", 
                __FUNCTION__, __LINE__, mov->tracks[0].enc->width, mov->tracks[0].enc->height, size/1024, (tm2-tm1)/1000);
        }
        else
        {
            alogd("Be careful, forbid to appear this case: fwrite [%d]kByte, [%lld]ms >40ms", 
                __FUNCTION__, __LINE__, size/1024, (tm2-tm1)/1000);
        }
        
    }
#endif
    return;
}

void put_byte_cache(void *mov, ByteIOContext *s, int b)
{
    put_buffer_cache(mov, s, (char*)&b, 1);
}

void put_le32_cache(void *mov, ByteIOContext *s, unsigned int val)
{
	put_buffer_cache(mov, s, (char*)&val, 4);
}

void put_be32_cache(void *mov, ByteIOContext *s, unsigned int val)
{
	val= ((val<<8)&0xFF00FF00) | ((val>>8)&0x00FF00FF);
    val= (val>>16) | (val<<16);
    put_buffer_cache(mov, s, (char*)&val, 4);
}

// void put_le16_cache(ByteIOContext *s, unsigned int val)
// {
//     put_byte(s, val);
//     put_byte(s, val >> 8);
// }
// 
void put_be16_cache(void *mov, ByteIOContext *s, unsigned int val)
{
    put_byte_cache(mov, s, val >> 8);
    put_byte_cache(mov, s, val);
}
// 
// void put_le24_cache(ByteIOContext *s, unsigned int val)
// {
//     put_le16(s, val & 0xffff);
//     put_byte(s, val >> 16);
// }
// 
void put_be24_cache(void *mov, ByteIOContext *s, unsigned int val)
{
    put_be16_cache(mov, s, val >> 8);
    put_byte_cache(mov, s, val);
}

void put_tag_cache(void *mov, ByteIOContext *s, const char *tag)
{
    while (*tag) {
        put_byte_cache(mov, s, *tag++);
    }
}

