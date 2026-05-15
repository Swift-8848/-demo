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
#ifndef _SAMPLE_AEC_H_
#define _SAMPLE_AEC_H_

#include <stdbool.h>

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_clock.h>

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleAecCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleAecCmdLineParam;

typedef struct SampleAecConfig
{
    char mPcmSrcPath[MAX_FILE_PATH_SIZE];
    char mPcmDstPath[MAX_FILE_PATH_SIZE];
    char mPcmAecPath[MAX_FILE_PATH_SIZE];
    int mSampleRate;
    int mMicNum;
    int mChannelCnt;
    int mBitWidth;
    int mFrameSize; //sample number
    int mAiVolume;
    int mAoVolume;
    int mAiAecEn;
    int mAecRefDelay; //unit:ms
    int mAecNlpMode; //kAecNlpModerate
    int mAecBypass;
    int mAiAnsEn;
    int mAiAnsMode;
    int mAiAgcEn;
    float mAiAgcTargetDb;
    float mAiAgcMaxGainDb;
    bool mbAddWavHeader;
}SampleAecConfig;

typedef struct SampleAecFrameNode
{
    AUDIO_FRAME_S mAFrame;
    struct list_head mList;
}SampleAecFrameNode;

typedef struct SampleAecFrameManager
{
    struct list_head mIdleList; //SampleAecFrameNode
    struct list_head mUsingList;
    int mNodeCnt;
    pthread_mutex_t mLock;
    AUDIO_FRAME_S* (*PrefetchFirstIdleFrame)(void *pThiz);
    int (*UseFrame)(void *pThiz, AUDIO_FRAME_S *pFrame);
    int (*ReleaseFrame)(void *pThiz, unsigned int nFrameId);
}SampleAecFrameManager;

typedef struct SampleAecContext
{
    SampleAecCmdLineParam mCmdLinePara;
    SampleAecConfig mConfigPara;

    int nPlayChnNum;
    int nPlaySampleRate;
    int nPlayBitsPerSample;

    FILE *mFpPcmFile;
    //SampleAecFrameManager mFrameManager;
    //pthread_mutex_t mWaitFrameLock;
    //int mbWaitFrameFlag;
    //cdx_sem_t mSemFrameCome;
    cdx_sem_t mSemEofCome;

    FILE *mFpSaveWavFile;
    int mSavePcmSize;   //unit:bytes
    FILE *mFpSaveAecWavFile;
    int mSaveAecPcmSize;   //unit:bytes
    unsigned long long nLastFramePts; //unit:ms

    MPP_SYS_CONF_S mSysConf;
    AUDIO_DEV mAIODev;
    AO_CHN mAOChn;
    AI_CHN mAIChn;
    AIO_ATTR_S mAIOAttr;
    CLOCK_CHN mClockChn;
    CLOCK_CHN_ATTR_S mClockChnAttr;

    pthread_t mSendPcmAoTid;
    pthread_t mAiSaveDataTidPcm;
    volatile BOOL mOverFlag;    //exit flag

    int eof_flag;   //sent by ao

    //various test
    int mPauseSendTm;   //unit:ms. when reach this time, pause send pcm data.
    int mPauseDuration; //unit:ms, the duration of pause sending pcm data.
    bool mbPauseDone;   //has already pause.
}SampleAecContext;
int initSampleAecContext(SampleAecContext *pContext);
int destroySampleAecContext(SampleAecContext *pContext);

int initSampleAecFrameManager(SampleAecFrameManager *pFrameManager, int nFrameNum, SampleAecConfig *pConfigPara, SampleAecContext* pCtx);
int destroySampleAecFrameManager(SampleAecFrameManager *pFrameManager);

#endif  /* _SAMPLE_AEC_H_ */

