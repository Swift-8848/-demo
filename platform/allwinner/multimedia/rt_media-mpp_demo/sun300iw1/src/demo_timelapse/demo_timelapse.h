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
#ifndef _DEMO_TIMELAPSE_H_
#define _DEMO_TIMELAPSE_H_

#include <pthread.h>

#include <AW_VideoInput_API.h>

#include <mm_common.h>
#include <mm_comm_sys.h>
#include <mm_comm_mux.h>
#include <RecorderMode.h>
#include <tsemaphore.h>

#define MAX_FILE_PATH_SIZE  (128)

typedef struct DemoTimelapseCmdLineParam
{
    char strConfigFilePath[MAX_FILE_PATH_SIZE];
} DemoTimelapseCmdLineParam;

typedef struct DemoTimelapseConfig
{
    int nVippId;
    int nVippBufNum;
    RT_PIXELFORMAT_TYPE ePixFormat;
    int nVippCaptureWidth;
    int nVippCaptureHeight;
    int nVippFrameRate;
    int nTimelapse; //unit:us, 0 means disable timelapse.
    int nVideoFrameRate;
    int nVideoBitrate;
    int nVideoWidth;
    int nVideoHeight;
    RT_VENC_CODEC_TYPE eVideoEncoderType;
    VENC_RC_MODE eVideoRcMode;
    char strVideoFile[MAX_FILE_PATH_SIZE];
    int nVideoMaxFrameNum; //0 means infinite
} DemoTimelapseConfig;

typedef struct DemoTimelapseContext
{
    DemoTimelapseCmdLineParam stCmdLineParam;
    DemoTimelapseConfig stConfig;
    MEDIA_FILE_FORMAT_E eFileFormat;

    VideoInputConfig stAWChnConfig;

    MPP_SYS_CONF_S SysConf;
    MUX_CHN nMuxChn;
    MUX_CHN_ATTR_S stMuxChnAttr;
    RecordFileDurationPolicy ePolicy;
    int bMuxChnSetSpsppsFlag;
    pthread_mutex_t MuxChnLock;
    int nMuxVideoStreamId;
    uint64_t ptsForTimeLapse; //unit:us

    int nStreamCount; //count encoded video frame number
    cdx_sem_t finish_sem;
    int video_finish_flag; //indicate video frame count is finish.
    uint64_t pre_pts; //record previous video frame pts. unit:us
    int pre_pts_in_seconds; //record last video frame pts diff in seconds.
    int cb_stream_cnt_in_seconds; //the stream count between two seconds.
}DemoTimelapseContext;

#endif  /* _DEMO_TIMELAPSE_H_ */

