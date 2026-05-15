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
#ifndef _SAMPLE_MULTI_VI2VENC2MUXER_H_
#define _SAMPLE_MULTI_VI2VENC2MUXER_H_

#include <mm_common.h>
#include <mm_comm_video.h>
#include <mm_comm_vi.h>
#include <mm_comm_venc.h>
#include <mm_comm_mux.h>
#include <mm_comm_sys.h>
#include <tsemaphore.h>
#include "tmessage.h"

#define MAX_FILE_PATH_SIZE (256)
#define MAX_RECORDER_COUNT  (4)

typedef struct SampleMultiVi2venc2muxerCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleMultiVi2venc2muxerCmdLineParam;

typedef enum RecordState
{
    REC_NOT_PREPARED = 0,
    REC_PREPARED,
    REC_RECORDING,
    REC_STOP,
    REC_ERROR,
}RECSTATE_E;

typedef enum MultiVi2Venc2MuxerMsgType
{
    Rec_NeedSetNextFd = 0,
    Rec_FileDone,
    MsgQueue_Stop,
}MultiVi2Venc2MuxerMsgType;

typedef struct SampleMultiVi2venc2muxerConfig
{
    //vipp configure
    int mVipp0;
    PIXEL_FORMAT_E mVipp0Format;
    int mVipp0CaptureWidth;
    int mVipp0CaptureHeight;
    int mVipp0Framerate;
    int mVipp0BufNum;
    int mVipp1;
    PIXEL_FORMAT_E mVipp1Format;
    int mVipp1CaptureWidth;
    int mVipp1CaptureHeight;
    int mVipp1Framerate;
    int mVipp1BufNum;
    BOOL bVipp1SensorSwitch;

    //params of every video encode line
    int mVideoAVipp;    //vipp to connect, -1 means disable.
    char mVideoAFile[MAX_FILE_PATH_SIZE];
    int mVideoAFileCnt;
    int mVideoAFramerate;
    int mVideoABitrate;
    int mVideoAWidth;
    int mVideoAHeight;
    PAYLOAD_TYPE_E mVideoAEncoderType;
    int mVideoARcMode;      //rc_mode for H264/H265 0:CBR  1:VBR  2:FIXQP  3:QPMAP
    int nVideoAKeyFrameInterval;
    int bVideoAVeRecRefBufReduceEnable;
    int bVideoALinkIsp2Ve;
    int bVideoALinkVe2Isp;
    int mVideoADuration;    //per output media file time len (s)
    int mVideoATimelapse;   // -1:disable timelapse; 0:enable slow photograph; >0:enable timelapse, interval's unit is us

    int mVideoBVipp;
    char mVideoBFile[MAX_FILE_PATH_SIZE];
    int mVideoBFileCnt;
    int mVideoBFramerate;
    int mVideoBBitrate;
    int mVideoBWidth;
    int mVideoBHeight;
    PAYLOAD_TYPE_E mVideoBEncoderType;
    int mVideoBRcMode;
    int nVideoBKeyFrameInterval;
    int bVideoBVeRecRefBufReduceEnable;
    int bVideoBLinkIsp2Ve;
    int bVideoBLinkVe2Isp;
    int mVideoBDuration;
    int mVideoBTimelapse;

    int mVideoCVipp;
    char mVideoCFile[MAX_FILE_PATH_SIZE];
    int mVideoCFileCnt;
    int mVideoCFramerate;
    int mVideoCBitrate;
    int mVideoCWidth;
    int mVideoCHeight;
    PAYLOAD_TYPE_E mVideoCEncoderType;
    int mVideoCRcMode;
    int nVideoCKeyFrameInterval;
    int bVideoCVeRecRefBufReduceEnable;
    int bVideoCLinkIsp2Ve;
    int bVideoCLinkVe2Isp;
    int mVideoCDuration;
    int mVideoCTimelapse;

    int mVideoDVipp;
    char mVideoDFile[MAX_FILE_PATH_SIZE];
    int mVideoDFileCnt;
    int mVideoDFramerate;
    int mVideoDBitrate;
    int mVideoDWidth;
    int mVideoDHeight;
    PAYLOAD_TYPE_E mVideoDEncoderType;
    int mVideoDRcMode;
    int nVideoDKeyFrameInterval;
    int bVideoDVeRecRefBufReduceEnable;
    int bVideoDLinkIsp2Ve;
    int bVideoDLinkVe2Isp;
    int mVideoDDuration;
    int mVideoDTimelapse;

    int mVideoEVipp;
    char mVideoEFileJpeg[MAX_FILE_PATH_SIZE];
    int mVideoEFileJpegCnt;
    int mVideoEWidth;
    int mVideoEHeight;
    PAYLOAD_TYPE_E mVideoEEncoderType;
    int mVideoEPhotoInterval;   //unit:s, take picture every interval seconds.

    int mTestDuration;  //unit:s
}SampleMultiVi2venc2muxerConfig;

typedef struct VippConfig
{
    bool    mbValid;
    ISP_DEV mIspDev;
    VI_DEV  mViDev;
    VI_ATTR_S mViAttr;

    //config param
    PIXEL_FORMAT_E mPixelFormat;
    int mCaptureWidth;
    int mCaptureHeight;
    int mFramerate;
    int nBufNum;
    BOOL bSensorSwitch;

    bool mbEnable;  //indicate if vipp is enable.
}VippConfig;

typedef struct 
{
    char strFilePath[MAX_FILE_PATH_SIZE];
    struct list_head mList;
}FilePathNode;


typedef struct Vi2venc2muxerContext
{
    bool mbValid;
    char mName[MAX_FILE_PATH_SIZE]; //e.g.:"VideoA"

    //config params
    char mVideoFile[MAX_FILE_PATH_SIZE];
    MEDIA_FILE_FORMAT_E mFileFormat;
    int mVideoFileCnt;  //0:means don't remove files.
    int mVideoFramerate;
    int mVideoBitrate;
    int mVideoWidth;    //encode dst width.
    int mVideoHeight;
    PAYLOAD_TYPE_E mVideoEncoderType;
    int mVideoRcMode;   //0:CBR  1:VBR  2:FIXQP  3:ABR
    int nKeyFrameInterval;
    int bVeRecRefBufReduceEnable;
    int bLinkIsp2Ve;
    int bLinkVe2Isp;
    int nLinkVirtualSource; //only for V821 SOFTWARE_TDM_FOR_ISP, vipp1 and vipp5. 0:sensorB, 1:sensorC.
    int mVideoDuration; //unit:s
    int mVideoTimelapse;    //unit:us, -1:disable timelapse; 0:enable slow photograph; >0:enable timelapse

    //component info
    VippConfig *mpConnectVipp;
    VI_CHN mViChn;

    VENC_CHN mVeChn;
    VENC_CHN_ATTR_S mVencChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    int mEncppSharpAttenCoefPer;

    //MUX_GRP mMuxGrp;
    //MUX_GRP_ATTR_S mMuxGrpAttr;
    MUX_CHN mMuxChn;
    MUX_CHN_ATTR_S mMuxChnAttr;

    int mFileIdCounter;
    pthread_mutex_t mFilePathListLock;
    struct list_head mFilePathList; //FilePathNode
}Vi2venc2muxerContext;

typedef struct PictureBuffer
{
    unsigned char *mpData0;
    unsigned char *mpData1;
    unsigned char *mpData2;
    unsigned int mLen0;
    unsigned int mLen1;
    unsigned int mLen2;
    unsigned int mThumbOffset;
    unsigned int mThumbLen;
    unsigned int mDataSize;
}PictureBuffer;
typedef struct TakeJpegContext
{
    bool mbValid;
    char mName[MAX_FILE_PATH_SIZE]; //e.g.:"VideoEJpeg"

    //config params
    char mJpegFile[MAX_FILE_PATH_SIZE];
    int mJpegFileCnt;
    int mJpegWidth;
    int mJpegHeight;
    PAYLOAD_TYPE_E mVideoEncoderType;
    int mPhotoInterval; //unit:s

    //component info
    VippConfig *mpConnectVipp;
    VI_CHN mViChn;

    VENC_CHN mVeChn;
    VENC_CHN_ATTR_S mVencChnAttr;

    //PictureBuffer mJpegBuffer;
    int mJpegCounter;
    pthread_mutex_t mFilePathListLock;
    struct list_head mFilePathList; //FilePathNode
    
    pthread_t mTakePictureThreadId;
    bool mbExitFlag;
    int mEncppSharpAttenCoefPer;
}TakeJpegContext;

typedef struct SampleMultiVi2venc2muxerContext
{
    SampleMultiVi2venc2muxerCmdLineParam mCmdLinePara;
    SampleMultiVi2venc2muxerConfig mConfigPara;

    cdx_sem_t mSemExit;
    MPP_SYS_CONF_S mSysConf;
    VippConfig mVippConfigs[MAX_VIPP_DEV_NUM];
    Vi2venc2muxerContext mRecorders[MAX_RECORDER_COUNT];
    TakeJpegContext mTakeJpegCtx;

    pthread_t mMsgQueueThreadId;
    message_queue_t mMsgQueue;
}SampleMultiVi2venc2muxerContext;

typedef struct MultiVi2Venc2Muxer_MessageData
{
    Vi2venc2muxerContext *pRecCtx;
}MultiVi2Venc2Muxer_MessageData;

#endif  /* _SAMPLE_MULTI_VI2VENC2MUXER_H_ */

