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

#ifndef _SAMPLE_ADec_H_
#define _SAMPLE_ADec_H_

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_clock.h>

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleADecCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleADecCmdLineParam;

typedef struct SampleADecConfig
{
    char mCompressAudioFilePath[MAX_FILE_PATH_SIZE];    //compressed audio file source
    //char mDecompressAudioFilePath[MAX_FILE_PATH_SIZE];  //target pcm file
    PAYLOAD_TYPE_E mType;                         /*the type of payload*/
    int mSampleRate;
    int mChannelCnt;
    int mBitWidth;
    int mHeaderLen;
    int mFrameSize;
    int mFirstPktLen;
}SampleADecConfig;

typedef struct ADTSHeader{
    unsigned int SyncWord:12;
    unsigned int MpegVer:1;
    unsigned int Layer:2;
    unsigned int ProtectionAbsent:1;
    unsigned int Profile:2;
    unsigned int FreqIdx:4;
    unsigned int PrivateStream:1;
    unsigned int ChnConf:3;
    unsigned int Originality:1;
    unsigned int Home:1;
    unsigned int CRStream:1;
    unsigned int CRStart:1;
    unsigned int FrameLen:13;    //include this header(size: ProtectionAbsent==1?7:9)
    unsigned int BufferFullness:11;
    unsigned int NumFrames:2;
    unsigned int CRC:16;
}ADTSHeader;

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
}WaveHeader;

typedef struct SampleADecStreamNode
{
    AUDIO_STREAM_S mAStream;
    struct list_head mList;
}SampleADecStreamNode;

typedef struct SampleADecStreamManager
{
    struct list_head mIdleList; //SampleADecStreamNode
    struct list_head mUsingList;
    int mNodeCnt;
    pthread_mutex_t mLock;
    AUDIO_STREAM_S* (*PrefetchFirstIdleStream)(void *pThiz);
    int (*UseStream)(void *pThiz, AUDIO_STREAM_S *pStream);
    int (*ReleaseStream)(void *pThiz, unsigned int nFrameId);
}SampleADecStreamManager;
int initSampleADecStreamManager();
int destroySampleADecStreamManager();

typedef struct SampleADecContext
{
    SampleADecCmdLineParam mCmdLinePara;
    SampleADecConfig mConfigPara;

    FILE *mFpAudioFile; //src
    FILE *mFpPcmFile;   //dst
    SampleADecStreamManager mStreamManager;
    pthread_mutex_t mWaitStreamLock;
    int mbWaitStreamFlag;
    cdx_sem_t mSemStreamCome;
    cdx_sem_t mSemEofCome;

    MPP_SYS_CONF_S mSysConf;
    ADEC_CHN mADecChn;
    //MPP_CHN_S mADecChn;
    ADEC_CHN_ATTR_S mADecAttr;

    AUDIO_DEV mAIODev; 
    AO_CHN mAOChn;
    CLOCK_CHN mClkChn;
    AIO_ATTR_S mAIOAttr;
    CLOCK_CHN_ATTR_S mClockChnAttr;

    int loop_cnt;
    int ao_eof_flag;
}SampleADecContext;
int initSampleADecContext();
int destroySampleADecContext();

#endif  /* _SAMPLE_ADEC_H_ */

