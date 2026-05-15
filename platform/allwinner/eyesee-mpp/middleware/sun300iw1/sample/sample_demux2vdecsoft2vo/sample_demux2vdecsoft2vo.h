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
#ifndef __SAMPLE_DEMUX2VDECSOFT2VO_H__
#define __SAMPLE_DEMUX2VDECSOFT2VO_H__

#include <confparser.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "DemuxCompStream.h"
#include "mm_comm_demux.h"
#include "mm_comm_sys.h"
#include "mm_comm_clock.h"
#include "mm_comm_vdecsoft.h"
#include "mm_comm_vo.h"
#include "mpi_demux.h"
#include "mpi_sys.h"
#include "mpi_vdecsoft.h"
#include "mpi_vo.h"
#include "tsemaphore.h"

#define MAX_FILE_PATH_LEN (128)

typedef enum {
    STATE_PREPARED = 0,
    STATE_PAUSE,
    STATE_PLAY,
    STATE_STOP,
} STATE_E;

enum CLOCK_COMP_PORT_INDEX {
    CLOCK_PORT_AUDIO = 0,     // to audio render
    CLOCK_PORT_VIDEO = 1,     // to video render
    CLOCK_PORT_DEMUX = 2,     // to demux
    CLOCK_PORT_VDECSOFT = 3,  // to vdecsoft
};

typedef struct Demuxer2VdecSoft2Vo_CmdLineParam {
    char mConfigFilePath[MAX_FILE_PATH_LEN];
} DEMUXER2VDECSOFT2VO_CMDLINEPARAM_S;

typedef struct Demuxer2Vdec2Vo_Config {
    char srcFile[MAX_FILE_PATH_LEN];

    int seekTime;

    int mMaxVdecOutputWidth;
    int mMaxVdecOutputHeight;
    int mInitRotation;
    int mUserSetPixelFormat;

    int mTestDuration;

    int mDisplayX;
    int mDisplayY;
    int mDisplayWidth;
    int mDisplayHeight;


    int nVoChnFrameRate;

} DEMUXER2VDECSOFT2VO_CONFIG_S;

typedef struct sample_demux2vdecsoft2vo_s {
    DEMUXER2VDECSOFT2VO_CMDLINEPARAM_S mCmdLinePara;
    DEMUXER2VDECSOFT2VO_CONFIG_S mConfigPara;

    int srcFd;
    MPP_SYS_CONF_S mSysConf;

    cdx_sem_t mSemExit;

    DEMUX_CHN mDmxChn;
    DEMUX_CHN_ATTR_S mDmxChnAttr;
    DEMUX_MEDIA_INFO_S mDemuxMediaInfo;

    VDECSOFT_CHN mVdecSoftChn;
    VDECSOFT_CHN_ATTR_S mVdecChnAttr;

    int mUILayer;

    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_CHN mVoChn;
    VO_VIDEO_LAYER_ATTR_S mVoLayerAttr;
    VO_CHN_ATTR_S mVoChnAttr;

    CLOCK_CHN mClockChn;
    CLOCK_CHN_ATTR_S mClockChnAttr;

    STATE_E mState;
    int mTrackDisFlag;

    BOOL mOverFlag;

} SAMPLE_DEMUX2VDECSOFT2VO_S;

#endif  // #define __SAMPLE_DEMUX2VDECSOFT2VO_H__
