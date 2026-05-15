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
#ifndef _DEMO_CODEC_PARALLEL_H_
#define _DEMO_CODEC_PARALLEL_H_

#include <pthread.h>

//#include <aw_util.h>

#include <mm_common.h>
#include <mm_comm_sys.h>
#include "mm_comm_vdec.h"
#include "mpi_vdec.h"
#include "mm_comm_vo.h"
#include "mpi_vo.h"
//#include "hwdisplay.h"
#include "tmessage.h"

#define MAX_FILE_PATH_SIZE (256)

/* Command Line parameter */
typedef struct DemoCodecParallelCmdLineParam
{
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}DemoCodecParallelCmdLineParam;

typedef struct DemoCodecParallelConfig
{
    // common
    int mTestDuration;

    // record
    int mRecordEnable;
    int mVippID;
    int mOnlineEnable;
    int mOnlineShareBufNum;
    int mVippBufNum;
    int mVippPixelFormat;
    int mVippColorSpace;
    int mVippWidth;
    int mVippHeight;
    int mVippFrameRate;
    int mVideoFrameRate;
    int mVideoBitrate;
    int mVideoWidth;
    int mVideoHeight;
    int mVideoEncoderType;
    int mVideoRcMode;
    char mDestVideoFile[MAX_FILE_PATH_SIZE];
    int mRecordDuration;

    // record sub
    int mSubRecordEnable;
    int mSubVippID;
    int mSubVippBufNum;
    int mSubVippPixelFormat;
    int mSubVippColorSpace;
    int mSubVippWidth;
    int mSubVippHeight;
    int mSubVippFrameRate;
    int mSubVideoFrameRate;
    int mSubVideoBitrate;
    int mSubVideoWidth;
    int mSubVideoHeight;
    int mSubVideoEncoderType;
    int mSubVideoRcMode;
    char mSubDestVideoFile[MAX_FILE_PATH_SIZE];
    int mSubRecordDuration;

    // play
    int mPlayEnable;
    int mVideoDecoderType;
    VDEC_CHN mVdecChn;
    char mSrcVideoFile[MAX_FILE_PATH_SIZE];
    char mSrcVideoLenFile[MAX_FILE_PATH_SIZE];
    int mVdecBufSize;
    int mVdecOutputPixelFormat;
    int mMaxVdecOutputWidth;
    int mMaxVdecOutputHeight;
    bool bVoDisplayOrSave; //true:display, false:save
    //int mUILayer;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_CHN mVoChn;
    int mDisplayX;
    int mDisplayY;
    int mDisplayWidth;
    int mDisplayHeight;
    VO_INTF_TYPE_E mDispType;
    VO_INTF_SYNC_E mDispSync;
    int mPlayFrameRate;
    char strVoSaveFrameFile[MAX_FILE_PATH_SIZE];
}DemoCodecParallelConfig;

typedef struct DemoCodecParallelStatistics
{
    int max_bitstream_count; //max encoded video frame count.
    int stream_count_0; //count encoded video frame number, for channel0.
    int video_finish_flag; //indicate video frame count is finish.
    uint64_t pre_pts; //record previous video frame pts. unit:us
    int pre_pts_in_seconds; //record last video frame pts diff in seconds.
    int cb_stream_cnt_in_seconds; //the stream count between two seconds.
} DemoCodecParallelStatistics;

typedef struct DemoCodecParallelContext
{
    MPP_SYS_CONF_S mSysConf;
    DemoCodecParallelCmdLineParam mCmdLinePara;
    DemoCodecParallelConfig mConfigPara;
    sem_t mSemExit;
    pthread_t mVdecThreadId;
    BOOL mVdecThreadExitFlag;
    DemoCodecParallelStatistics mStatis;
    DemoCodecParallelStatistics mSubStatis;
    FILE *mOutFile;
    FILE *mSubOutFile;
    FILE *pVoSaveFile;
}DemoCodecParallelContext;

#endif  /* _DEMO_CODEC_PARALLEL_H_ */

