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
#ifndef _DEMO_MJPEG_DUAL_STREAM_H_
#define _DEMO_MJPEG_DUAL_STREAM_H_

#include <stdbool.h>
#include <pthread.h>

#include <AW_VideoInput_API.h>

#include <tsemaphore.h>

#define MAX_FILE_PATH_SIZE  (128)

typedef struct DemoMjpegDualStreamCmdLineParam
{
    char strConfigFilePath[MAX_FILE_PATH_SIZE];
} DemoMjpegDualStreamCmdLineParam;

typedef struct DemoMjpegDualStreamConfig
{
    int nVippId;
    int nVippBufNum;
    RT_PIXELFORMAT_TYPE ePixFormat;
    int nVippCaptureWidth;
    int nVippCaptureHeight;
    int nVippFrameRate;
    int nVideoFrameRate;
    int nVideoWidth;
    int nVideoHeight;
    int nVideoBitrate;
    char strVideoFile[MAX_FILE_PATH_SIZE];

    bool bEnableInsertSubStream;
    int nSubVippId; //-1 means disable encode.
    int nSubVippBufNum;
    RT_PIXELFORMAT_TYPE eSubPixFormat;
    int nSubVippCaptureWidth;
    int nSubVippCaptureHeight;
    int nSubVippFrameRate;
    int nSubVideoFrameRate;
    int nSubVideoWidth;
    int nSubVideoHeight;
    RT_VENC_CODEC_TYPE eSubVideoEncodeType;
    int nSubVideoBitrate;
    eVencProductMode eSubVideoProductMode;
    VENC_RC_MODE eSubVideoRcMode;
    char strSubVideoFile[MAX_FILE_PATH_SIZE];

    int nTestDuration;
} DemoMjpegDualStreamConfig;

typedef struct DemoMjpegDualStreamContext
{
    DemoMjpegDualStreamCmdLineParam stCmdLineParam;
    DemoMjpegDualStreamConfig stConfig;

    VideoInputConfig stMainChnConfig;
    FILE *pMainFile;

    VideoInputConfig stSubChnConfig;
    FILE *pSubFile;

    uint64_t pre_pts; //unit:us
    uint64_t pre_pts_in_seconds; //unit:s
    int cb_stream_cnt_in_seconds;
    int nStreamCount; //count encoded video frame number

    uint64_t pre_subpts; //unit:us
    uint64_t pre_subpts_in_seconds; //unit:s
    int cb_substream_cnt_in_seconds;
    int nSubStreamCount;
    char *pSubStreamBuf;
    int nSubStreamBufSize;

    cdx_sem_t finish_sem;
} DemoMjpegDualStreamContext;

#endif  /* _DEMO_MJPEG_DUAL_STREAM_H_ */

