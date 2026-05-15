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
#ifndef _SAMPLE_REGION_H_
#define _SAMPLE_REGION_H_

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_clock.h>
#include <mpi_vo.h>
#include <mpi_region.h>
#include <mm_comm_venc.h>


#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleRegionCmdLineParam
{    
    char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleRegionCmdLineParam;

typedef struct SampleRegionConfig{    
    int mCaptureWidth;    
    int mCaptureHeight;    
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420    
    int mFrameRate;
    int mDispWidth;
    int mDispHeight;
    int mTestDuration;  //unit:s, 0 mean infinite

    PIXEL_FORMAT_E mBitmapFormat;
    int overlay_x;
    int overlay_y;
    int overlay_w;
    int overlay_h;
    bool overlay_InvColEn;
    bool overlay_draw_rectangle;
    INVERT_COLOR_MODE_E overlay_InvColMode;
    int overlay_InvColLumThresh;

    int cover_x;
    int cover_y;
    int cover_w;
    int cover_h;

    int orl_x;
    int orl_y;
    int orl_w;
    int orl_h;
    int orl_thick;
    int orl_num;

    int mOnlineEnable;
    int mOnlineShareBufNum;

    int mVippDevID;
    int mVeChnID;

    bool mbAttachToVi;
    bool mbAttachToVe;
    bool add_venc_channel;
    bool mChangeDisplayAttrEnable;
    bool mVencRoiEnable;

    int encoder_count;
    int bit_rate;
    PAYLOAD_TYPE_E EncoderType;
    char OutputFilePath[MAX_FILE_PATH_SIZE];
}SampleRegionConfig;

typedef struct SampleRegionContext{    
    SampleRegionCmdLineParam mCmdLinePara;    
    SampleRegionConfig mConfigPara;
    cdx_sem_t mSemExit;    
    int mUILayer;    
    MPP_SYS_CONF_S mSysConf;    
    VO_DEV mVoDev;    
    VO_LAYER mVoLayer;    
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;    
    VO_CHN mVOChn;    
    CLOCK_CHN mClockChn;    
    CLOCK_CHN_ATTR_S mClockChnAttr;    
    VI_DEV mVIDev;    
    VI_CHN mVIChn;
    VI_CHN mVI2VEncChn;

    //VENC_
    VENC_CHN mVEChn;
    VENC_CHN_ATTR_S mVEncChnAttr;
    VENC_RC_PARAM_S mVencRcParam;
    volatile BOOL mbEncThreadExitFlag;
    pthread_t mEncThreadId;

    RGN_HANDLE mOverlayHandle;
    RGN_HANDLE mCoverHandle;
    RGN_HANDLE mOrlHandle;

    FILE* mOutputFileFp;
}SampleRegionContext;

//int initSampleVI2VOContext();
//int destroySampleVI2VOContext();





#endif
