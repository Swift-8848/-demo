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

#ifndef _SAMPLE_AENC_H_
#define _SAMPLE_AENC_H_

#include <plat_type.h>

#define MAX_FILE_PATH_SIZE (256)

#define SAMPLE_AENC_SRC_FILE_PATH   "sample_aenc_src_file"
#define SAMPLE_AENC_DST_FILE_PATH   "sample_aenc_dst_file"

#define DEFAULT_CONFIGURE_PATH  "/mnt/extsd/sample_aenc/sample_aenc.conf"
#define DEFAULT_SRC_FILE_PATH   "/mnt/extsd/sample_aenc/sample_aenc.wav"
#define DEFAULT_DST_FILE_PATH   "/mnt/extsd/sample_aenc/sample_aenc.aac"

#define WAVE_FORMAT_UNKNOWN    	(0x0000)
#define WAVE_FORMAT_PCM       	(0x0001)
#define WAVE_FORMAT_ADPCM  		(0x0011)
#define WAVE_FORMAT_G711_ALAW   (0x0006)
#define WAVE_FORMAT_G711_MULAW  (0x0007)
#define WAVE_FORMAT_G726_ADPCM  (0x0045)

typedef struct WaveHeader{
    int riff_id;
    int riff_sz;
    int riff_fmt;
    int fmt_id;
    int fmt_sz;
    short audio_fmt;
    short num_chn;
    int sample_rate;
    int byte_rate;
    short block_align;
    short bits_per_sample;
    int data_id;
    int data_sz;
} WaveHeader;
	
typedef struct SampleAEncCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleAEncCmdLineParam;

typedef struct SampleAEncConfig
{
    char mSrcFilePath[MAX_FILE_PATH_SIZE];
    char mDstFilePath[MAX_FILE_PATH_SIZE];
    PAYLOAD_TYPE_E mCodecType;
	int bAddWaveHeader;
}SampleAEncConfig;

typedef struct SampleAEncContext
{
    SampleAEncCmdLineParam mCmdLinePara;
    SampleAEncConfig mConfigPara;

    FILE *mFpSrcFile;   //pcm file
    FILE *mFpDstFile;   //compressed file
    int mDstFileSize;

    MPP_SYS_CONF_S mSysConf;
    AENC_CHN mAEncChn;
    AENC_ATTR_S mAEncAttr;
}SampleAEncContext;

#endif  /* _SAMPLE_AENC_H_ */

