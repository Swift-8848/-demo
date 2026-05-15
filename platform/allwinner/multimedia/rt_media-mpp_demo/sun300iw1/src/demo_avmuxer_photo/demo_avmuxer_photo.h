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
#ifndef _DEMO_AV_AIGLASS_H_
#define _DEMO_AV_AIGLASS_H_

#include <pthread.h>

#include "rt-media/uapi_rt_media.h"

#include <mm_common.h>
#include <mm_comm_sys.h>
#include <mm_comm_mux.h>
#include <mm_comm_aio.h>
#include <mm_comm_aenc.h>
#include <tmessage.h>
#include <RecorderMode.h>

#define MAX_FILE_PATH_SIZE  (128)

typedef enum
{
    AIGlassMode_Normal = 0,
    AIGlassMode_Record = 1,
    AIGlassMode_Picture = 2,
} AIGlassMode;

typedef struct DemoAvAIGlassCmdLineParam
{
    char strConfigFilePath[MAX_FILE_PATH_SIZE];
} DemoAvAIGlassCmdLineParam;

typedef struct DemoAvAIGlassConfig
{
    AIGlassMode eAIGlassMode; //0:normal mode, 1:aiglass record mode, 2:aiglass picture mode.

    int nTakePictureNum;
    int nPictureInterval; //unit:ms, for take picture continue.
    char strPictureDir[MAX_FILE_PATH_SIZE]; //directory to store pictures, e.g. "/mnt/extsd/aiglass"

    int nPcmChnCnt; //0 means disable audio
    int nPcmBitWidth;
    int nPcmSampleRate;
    int nAiVolume;
    PAYLOAD_TYPE_E eAudioEncodeType;
    int nAudioBitrate;

    char strVideoFile[MAX_FILE_PATH_SIZE];
    int nTestDuration; //unit:s
} DemoAvAIGlassConfig;

typedef struct DemoAvAIGlassContext
{
    DemoAvAIGlassCmdLineParam stCmdLineParam;
    DemoAvAIGlassConfig stConfig;

    int nChnId;
    PresetRtMediaChnConfig presetChnConfig;
    VideoInputConfig AWVideoInputChnConfig;
    catch_jpeg_config stCatchJpegConfig;
    char strPicturePath[MAX_FILE_PATH_SIZE];

    MPP_SYS_CONF_S stSysConf;
    AUDIO_DEV nAIDevId;
    AI_CHN nAIChnId;
    AIO_ATTR_S stAioAttr;
    AENC_CHN nAEncChnId;
    AENC_CHN_ATTR_S stAEncAttr;

    char strVideoFileDir[MAX_FILE_PATH_SIZE];    //tail don't contain '/', e.g.,/mnt/extsd/aiglass
    char strVideoFileName[MAX_FILE_PATH_SIZE];
    MEDIA_FILE_FORMAT_E eFileFormat;
    MUX_CHN nMuxChn;
    MUX_CHN_ATTR_S stMuxChnAttr;
    RecordFileDurationPolicy ePolicy;
    int bMuxChnSetSpsppsFlag;
    pthread_mutex_t MuxChnLock;
    int nMuxVideoStreamId;
    int nMuxAudioStreamId;

    pthread_t StreamDispatchThreadId;
    message_queue_t  StreamDispatchCmdQueue;

    //int max_bitstream_count; //max encoded video frame count.
    int stream_count_0; //count encoded video frame number, for channel0.
    cdx_sem_t finish_sem;
    //int video_finish_flag; //indicate video frame count is finish.
    uint64_t pre_pts; //record previous video frame pts. unit:us
    int pre_pts_in_seconds; //record last video frame pts diff in seconds.
    int cb_stream_cnt_in_seconds; //the stream count between two seconds.
} DemoAvAIGlassContext;

#endif  /* _DEMO_AV_AIGLASS_H_ */

