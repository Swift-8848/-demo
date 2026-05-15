#ifndef _VOLCENGINE_RTCLITE_VEDIO_H_
#define _VOLCENGINE_RTCLITE_VEDIO_H_

#include <memoryAdapter.h>
#include <mpi_isp.h>
#include <mpi_vo.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "config.h"
#include "mm_comm_mux.h"
#include "mm_comm_sys.h"
#include "mm_comm_vi.h"
#include "mm_comm_video.h"
#include "mpi_mux.h"
#include "mpi_sys.h"
#include "mpi_venc.h"
#include "mpi_vi.h"
#include "sc_interface.h"
#include "tmessage.h"
#include "tsemaphore.h"
#include "utility/log.h"
#include "vencoder.h"

typedef enum H264_PROFILE_E {
    H264_PROFILE_BASE = 0,
    H264_PROFILE_MAIN,
    H264_PROFILE_HIGH,
} H264_PROFILE_E;

typedef struct Volcengine_VideoContext {
    MPP_SYS_CONF_S mSysConf;

    VI_DEV mViDev;
    VI_CHN mViChn;
#if (ENABLE_LOCAL_PREVIEW == 1)
    int nUILayer;
    VI_CHN mViChn_UI;
    VO_DEV nVoDev;
    VO_CHN nVOChn;
    VO_LAYER nVoLayer;
    VO_VIDEO_LAYER_ATTR_S stLayerAttr;
#endif
    VI_ATTR_S mViAttr;

    VENC_CHN mVeChn;
    VENC_CHN_ATTR_S mVencChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    s2DfilterParam m2DnrPara;
    Venc3dFilterParam m3DnrPara;
    VENC_PARAM_H264_VUI_S H264Vui;
    VencVe2IspD2DLimit mVe2IspD2DLimit;
    VencForceConfWin stConfWin;
    VENC_IspVeLinkAttr stIspVeLinkAttr;

    ISP_DEV mIspDev;

    pthread_t mThdId;
    int mOverFlag;
} Volcengine_VideoContext;

int volcengine_video_init(Volcengine_VideoContext* pContext);
int volcengine_video_start(Volcengine_VideoContext* pContext);
int volcengine_video_stop(Volcengine_VideoContext* pContext);
int volcengine_video_deinit(Volcengine_VideoContext* pContext);

typedef int (*volcengine_ipc_stream_cb)(unsigned char* buffer, unsigned int len);
void volcengine_video_register_stream_cb(volcengine_ipc_stream_cb cb);

#endif /* _VOLCENGINE_RTCLITE_VEDIO_H_ */
