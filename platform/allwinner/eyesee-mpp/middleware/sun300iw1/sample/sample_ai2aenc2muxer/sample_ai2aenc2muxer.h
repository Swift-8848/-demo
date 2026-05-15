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
#ifndef __SAMPLE_AI2AENC2MUXER_H__
#define __SAMPLE_AI2AENC2MUXER_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>

#include <mpi_mux.h>
#include <confparser.h>

#define MAX_FILE_PATH_LEN  (128)

#define DST_FILE_PATH       "dst_file"
#define CODEC_TYPE          "codec_type"
#define CAPTURE_DURATION    "cap_dura"
#define CHANNEL_COUNT       "chn_cnt"
#define BIT_WIDTH           "bit_width"
#define SAMPLE_RATE         "smp_rate"
#define KEY_BITRATE         "bitRate"

typedef struct SAMPLE_AI2AENC2MUXER_S
{
    char confFilePath[MAX_FILE_PATH_LEN];

    CONFPARSER_S mConfParser;
    MPP_SYS_CONF_S mSysConf;

    char mConfDstFile[MAX_FILE_PATH_LEN];
    MEDIA_FILE_FORMAT_E mConfFileFormat;
    PAYLOAD_TYPE_E mConfCodecType;
    int mConfCapDuration;   // unit: s
    int mConfChnCnt;
    int mConfBitWidth;
    int mConfSampleRate;
    int mConfBitRate;
    bool mConfAISaveFileFlag;

    MPP_CHN_S mAiChn;
    MPP_CHN_S mAEncChn;
    MPP_CHN_S mMppMuxChn;

    AUDIO_DEV mAIDevId;
    AI_CHN mAIChnId;
    AIO_ATTR_S mAioAttr;
    AENC_CHN mAEncChnId;
    AENC_CHN_ATTR_S mAEncAttr;

    //int mMuxerIdCounter;
    //MUX_GRP mMuxGrpId;
    //MUX_GRP_ATTR_S mMuxGrpAttr;
    MUX_CHN mMuxChn;
    MUX_CHN_ATTR_S mMuxChnAttr;
    int mFdDst;

    AUDIO_SAVE_FILE_INFO_S mSaveFileInfo;
}SAMPLE_AI2AENC2MUXER_S;

#endif //#define __SAMPLE_AI2AENC2MUXER_H__

