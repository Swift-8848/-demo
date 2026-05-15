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
#ifndef _SAMPLE_RECORDER_H_
#define _SAMPLE_RECORDER_H_

#include <mm_common.h>
#include <mm_comm_video.h>
#include <mm_comm_vi.h>
#include <mm_comm_venc.h>
#include <mm_comm_mux.h>
#include <mm_comm_sys.h>
#include <mm_comm_vo.h>
#include <tsemaphore.h>
#include "tmessage.h"

#define MAX_FILE_PATH_SIZE (256)
#define MAX_RECORDER_COUNT  (16)

typedef struct SampleRecorderCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleRecorderCmdLineParam;

typedef enum RecorderState
{
    REC_NOT_PREPARED = 0,
    REC_PREPARED,
    REC_RECORDING,
    REC_STOP,
    REC_ERROR,
}RECSTATE_E;

typedef enum SampleRecorderMsgType
{
    Rec_NeedSetNextFd = 0,
    Rec_FileDone,
    MsgQueue_Stop,
}SampleRecorderMsgType;

typedef struct
{
    char strFilePath[MAX_FILE_PATH_SIZE];
    struct list_head mList;
}FilePathNode;

typedef struct SampleRecorderCondfig
{
    int mVIDev;
    int mIspDev;
    int mCapWidth;
    int mCapHeight;
    int mCapFrmRate;
    PIXEL_FORMAT_E mCapFormat;
    int mVIBufNum;
    int mEnableWDR;

    int mEncOnlineEnable;
    int mEncOnlineShareBufNum;
    PAYLOAD_TYPE_E mEncType;
    int mEncWidth;
    int mEncHeight;
    int mEncFrmRate;
    int mEncBitRate;
    int mEncRcMode;
    int mEncppSharpAttenCoefPer;

    int mDispX;
    int mDispY;
    int mDispWidth;
    int mDispHeight;
    VO_INTF_TYPE_E mDispDev;

    int mRecDuration;
    int mProductMode;
    int mRecFileCnt;
    char mOutFilePath[MAX_FILE_PATH_SIZE];
}SampleRecorderCondfig;

typedef struct SampleRecorder
{
    BOOL mbRecorderValid;
    VI_DEV mVIDev;
    VI_CHN mVIChn;
    ISP_DEV mIspDev;
    VI_ATTR_S mVIAttr;

    VENC_CHN mVeChn;
    VENC_CHN_ATTR_S mVeChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    int mEncppSharpAttenCoefPer;

    //MUX_GRP mMuxGrp;
    MUX_CHN mMuxChn;
    //MUX_GRP_ATTR_S mMuxGrpAttr;
    MUX_CHN_ATTR_S mMuxChnAttr;

    VO_LAYER mVOLayer;
    VO_CHN mVOChn;
    VO_VIDEO_LAYER_ATTR_S mVOLayerAttr;

    int mFileIdCounter;
    pthread_mutex_t mFilePathListLock;
    struct list_head mFilePathList; //FilePathNode
    SampleRecorderCondfig mConfig;
}SampleRecorder;

typedef struct SampleRecorderContext
{
    SampleRecorderCmdLineParam mCmdLinePara;

    int mTestDuration;
    int mProductMode;
    cdx_sem_t mSemExit;
    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVODev;
    VO_LAYER mUILayer;
    BOOL mbEnableVO;
    int recorder_num;
    SampleRecorder mRecorder[MAX_RECORDER_COUNT];

    pthread_t mMsgQueueThreadId;
    message_queue_t mMsgQueue;
}SampleRecorderContext;

typedef struct SampleRecorder_MessageData
{
    SampleRecorder *pRecorder;
}SampleRecorder_MessageData;

#endif
