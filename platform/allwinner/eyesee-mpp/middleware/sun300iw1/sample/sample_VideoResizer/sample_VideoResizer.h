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
#ifndef _SAMPLE_VIDEORESIZER_H_
#define _SAMPLE_VIDEORESIZER_H_

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <pthread.h>

#include "mpi_sys.h"
#include "mpi_demux.h"
#include "mpi_vdec.h"
#include "mpi_venc.h"

#define MAX_FILE_PATH_LEN  (128)

typedef struct SampleVideoResizerCmdLineParam
{
    char strConfigFilePath[MAX_FILE_PATH_LEN];
}SampleVideoResizerCmdLineParam;

typedef struct SampleVideoResizerConfig
{
    char SrcFile[MAX_FILE_PATH_LEN];
    char DstFile[MAX_FILE_PATH_LEN];
    PAYLOAD_TYPE_E eEncodeType;
    int nDstWidth;
    int nDstHeight;
    ROTATE_E eRotation;
    float fBitrate; //unit:Mbps
    int nKeyFrameInterval;
}SampleVideoResizerConfig;

typedef struct SampleVideoResizerContext
{
    SampleVideoResizerCmdLineParam stCmdLinePara;
    SampleVideoResizerConfig stConfigPara;

    FILE *pDstFile;
    MPP_SYS_CONF_S stSysConf;

    DEMUX_CHN nDmxChn;
    DEMUX_CHN_ATTR_S stDmxChnAttr;
    DEMUX_MEDIA_INFO_S stDemuxMediaInfo;
    bool bDmxOverFlag;

    VDEC_CHN nVdecChn;
    VDEC_CHN_ATTR_S stVdecChnAttr;
    bool bVdecOverFlag;

    VENC_CHN nVencChn;
    VENC_CHN_ATTR_S stVencChnAttr;
    VENC_RC_PARAM_S stVencRcParam;
    VencHeaderData stSpsPpsInfo;

    bool bOverFlag;
}SampleVideoResizerContext;

SampleVideoResizerContext* createSampleVideoResizerContext();
int freeSampleVideoResizerContext(SampleVideoResizerContext *pContext);

#endif  /* _SAMPLE_VIDEORESIZER_H_ */

