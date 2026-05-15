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
#ifndef _SAMPLE_UVC_H_
#define _SAMPLE_UVC_H_

#include <semaphore.h>
#include <pthread.h>
#include "video.h"


#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleUVCFormat {
    unsigned int iWidth;
    unsigned int iHeight;
    unsigned int iFormat;
    unsigned int iInterval; // units:100ns
} SampleUVCFormat;

typedef struct SampleUVCFrame {
    void *pVirAddr;
    void *pPhyAddr;
    unsigned int iBufLen;
} SampleUVCFrame;

typedef struct SampleUVCDevice {
    int iDev; // must be set before open video device
    int iCapDev;

    int iFd;

    int bIsStreaming;

    int iCtrlSetCur;
    struct uvc_streaming_control stProbe;
    struct uvc_streaming_control stCommit;

    unsigned int iWidth;
    unsigned int iHeight;
    unsigned int iFormat;
    unsigned int iInterval; // units:100ns

    SampleUVCFrame *pstFrames;
	int iCurrBufIndex;
	int iCurrBufBytesUsed;
    int iBufsNum;

    void *pPrivite;
    void *pLocalCameraHdl;
	void *pLocalEncoderHdl;
	sem_t waitUVCsem;
	sem_t localFillSem;
	pthread_t localCameraPthread;
} SampleUVCDevice;

typedef struct SampleUVCCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];

} SampleUVCCmdLineParam;


typedef struct SampleUVCInfo {
    pthread_t tEncTrd;
    pthread_t tFaceTrd;

    int iVippDev;
    int iVippChn;
    int iVencChn;
    int iIspDev;

    pthread_mutex_t mFrmLock;
} SampleUVCInfo;

typedef struct SampleUVCContext
{
    int bUseEve;

    int iUVCDev;
    int iCapDev;
    int iCapWidth;
    int iCapHeight;
    int iCapFrameRate;
    unsigned int eCapFormat;

    unsigned int eEncoderType;
    int iEncWidth;
    int iEncHeight;
    int iEncBitRate;
    int iEncFrameRate;
    int iEncQuality;

    SampleUVCCmdLineParam mCmdLinePara;

    SampleUVCInfo mUVCInfo;
    SampleUVCDevice stUVCDev;
} SampleUVCContext;

int initSampleUVCContext();
int destroySampleUVCContext();

#endif  /* _SAMPLE_UVC_H_ */
