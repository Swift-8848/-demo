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

#ifndef _SAMPLE_AO2AI_H_
#define _SAMPLE_AO2AI_H_

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_clock.h>

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleAO2AICmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleAO2AICmdLineParam;

typedef struct SampleAO2AIConfig
{
    char mPcmSrcPath[MAX_FILE_PATH_SIZE];
    char mPcmDstPath[MAX_FILE_PATH_SIZE];
    char mAacDstPath[MAX_FILE_PATH_SIZE];
    int mSampleRate;
    int mChannelCnt;
    int mBitWidth;
    int mFrameSize;
    int ai_aec_en;
    int aec_delay_ms;

    int ai_ans_en;
    int ai_ans_mode;
    int ai_agc_en;

    char mPcmSrcPath_slave[MAX_FILE_PATH_SIZE];
    int mSampleRate_slave;
    int mChannelCnt_slave;
    int mBitWidth_slave;
    int mFrameSize_slave;
}SampleAO2AIConfig;

typedef struct SampleAO2AIFrameNode
{
    AUDIO_FRAME_S mAFrame;
    struct list_head mList;
}SampleAO2AIFrameNode;

typedef struct SampleAO2AIFrameManager
{
    struct list_head mIdleList; //SampleAO2AIFrameNode
    struct list_head mUsingList;
    int mNodeCnt;
    pthread_mutex_t mLock;
    AUDIO_FRAME_S* (*PrefetchFirstIdleFrame)(void *pThiz);
    int (*UseFrame)(void *pThiz, AUDIO_FRAME_S *pFrame);
    int (*ReleaseFrame)(void *pThiz, unsigned int nFrameId);
}SampleAO2AIFrameManager;
int initSampleAO2AIFrameManager(SampleAO2AIFrameManager *pFrameManager, int nFrameNum, SampleAO2AIConfig *pConfigPara);
int destroySampleAO2AIFrameManager(SampleAO2AIFrameManager *pFrameManager);

typedef struct SampleAO2AIContext
{
    SampleAO2AICmdLineParam mCmdLinePara;
    SampleAO2AIConfig mConfigPara;

    FILE *mFpPcmFile;
    SampleAO2AIFrameManager mFrameManager;
    pthread_mutex_t mWaitFrameLock;
    int mbWaitFrameFlag;
    cdx_sem_t mSemFrameCome;
    cdx_sem_t mSemEofCome;

    MPP_SYS_CONF_S mSysConf;
    AUDIO_DEV mAIODev;
    AO_CHN mAOChn;
    AI_CHN mAIChn;
    AI_CHN mAIChn2;
    AIO_ATTR_S mAIOAttr;
    CLOCK_CHN mClockChn;
    CLOCK_CHN_ATTR_S mClockChnAttr;

    pthread_t mAiSaveDataTid;
    pthread_t mAiSaveDataTidPcm;
    volatile BOOL mOverFlag;


    
    AENC_CHN mAencChn;
    AENC_ATTR_S mAencAttr;

    int eof_flag;

    FILE *mFpPcmFile_slave;
    SampleAO2AIFrameManager mFrameManager_slave;
    pthread_mutex_t mWaitFrameLock_slave;
    int mbWaitFrameFlag_slave;
    cdx_sem_t mSemFrameCome_slave;
    cdx_sem_t mSemEofCome_slave;
    int eof_flag_slave;
    AO_CHN mAOChn_slave;
}SampleAO2AIContext;
int initSampleAO2AIContext(SampleAO2AIContext *pContext);
int destroySampleAO2AIContext(SampleAO2AIContext *pContext);

#endif  /* _SAMPLE_AO2AI_H_ */

