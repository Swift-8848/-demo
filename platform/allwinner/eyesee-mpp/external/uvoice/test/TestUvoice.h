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
#ifndef _TESTUVOICE_H_
#define _TESTUVOICE_H_

#include <pthread.h>

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_ai.h>

#include <uvoice.h>
#include "SaveFile.h"

#define MAX_FILE_PATH_SIZE (256)

typedef struct TestUvoiceCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}TestUvoiceCmdLineParam;

typedef struct TestUvoiceConfig
{
    char mDirPath[MAX_FILE_PATH_SIZE];
    char mFileName[MAX_FILE_PATH_SIZE];
    unsigned int mSampleRate;
    unsigned int mChannelCount;
    unsigned int mBitWidth;
    int mCapureDuration; //unit:s, 0:infinite
    int mUvoiceDataInterval;    //unit:ms, 0:any value.
    int mbSaveWav;
}TestUvoiceConfig;

typedef struct
{
    //uvoice corp define these member.
    uvoiceCommand eCmd;
    char strUvoiceCommand[128];
    struct list_head mList;
} TestUvoiceResult;


typedef struct TestUvoiceContext
{
    TestUvoiceCmdLineParam mCmdLinePara;
    TestUvoiceConfig mConfigPara;

    message_queue_t  mMessageQueue;

    MPP_SYS_CONF_S mSysConf;
    AUDIO_DEV mAIDev;
    AI_CHN mAIChn;
    AIO_ATTR_S mAIOAttr;
    int mPcmSize;   //unit: byte
    int64_t mPcmDurationMs;   //unit:ms

    SaveWavFile *mpSaveWavFile;
    void* mpUvoice;
    char *mpAudioBuffer;    // match 160ms suit to uvoicelib.
    unsigned int mAudioBufferSize;
    unsigned int mAudioValidSize;
    pthread_mutex_t mUvoiceListLock;
    struct list_head mUvoiceResultList; //TestUvoiceResult
}TestUvoiceContext;

TestUvoiceContext* constructTestUvoiceContext();
void destructTestUvoiceContext(TestUvoiceContext *pContext);

#endif  /* _TESTUVOICE_H_ */

