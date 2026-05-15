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
#ifndef _SAMPLE_ADAS_H_
#define _SAMPLE_ADAS_H_

#include <string>
#include <mm_comm_sys.h>
#include <mm_comm_video.h>
#include <mm_comm_vo.h>
#include <tsemaphore.h>
#include <EyeseeCamera.h>
#include "sample_adas_ui.h"

typedef struct SampleAdasCmdLineParam
{
    std::string mConfigFilePath;
}SampleAdasCmdLineParam;

typedef struct SampleAdasConfig
{
    int cam_id;
    int mCaptureWidth;
    int mCaptureHeight;
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    int mFrameRate;
    int mDisplayWidth;
    int mDisplayHeight;
    int mPreviewRotation;
    int mAdasEnable;
    int mAdasUiEnable;
    int mTestDuration;  //unit:s, 0 mean infinite
}SampleAdasConfig;

class SampleAdasContext;

class EyeseeCameraCallback
    : public EyeseeLinux::EyeseeCamera::InfoCallback
    , public EyeseeLinux::EyeseeCamera::AdasDataCallback
{
public:
    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
    void onAdasOutData(int chnId, AW_AI_ADAS_DETECT_R_ *p_sResult,EyeseeLinux::EyeseeCamera* pCamera);
	void onAdasOutData_v2(int chnId, AW_AI_ADAS_DETECT_R__v2 *p_sResult,EyeseeLinux::EyeseeCamera* pCamera);
    EyeseeCameraCallback(SampleAdasContext *pContext);
    virtual ~EyeseeCameraCallback(){}
private:
    SampleAdasContext *const mpContext;
};


class SampleAdasUi;
class SampleAdasContext
{
public:
    SampleAdasContext();
    ~SampleAdasContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, const char *argv[]);
    EyeseeLinux::status_t loadConfig();
    SampleAdasCmdLineParam mCmdLinePara;
    SampleAdasConfig mConfigPara;
    cdx_sem_t mSemExit;
    int mUILayer;
    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;
    CameraInfo mCameraInfo;
    EyeseeLinux::EyeseeCamera *mpCamera;
    EyeseeCameraCallback mCameraCallbacks;
    EyeseeLinux::EyeseeCamera *mpRecCamera;
    SampleAdasUi *mSampleAdasUi;
    int mMuxerId;
};

#endif  /* _SAMPLE_ADAS_H_ */

