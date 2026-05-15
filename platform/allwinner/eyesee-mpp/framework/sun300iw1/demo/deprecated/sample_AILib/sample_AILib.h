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
#ifndef _SAMPLE_AILIb_H_
#define _SAMPLE_AILIb_H_

#include <string>
#include <mm_comm_sys.h>
#include <mm_comm_video.h>
#include <mm_comm_vo.h>
#include <tsemaphore.h>
#include <EyeseeCamera.h>
#include <EyeseeRecorder.h>


typedef struct SampleAILibCmdLineParam
{
    std::string mConfigFilePath;
}SampleAILibCmdLineParam;

typedef struct SampleAILibConfig
{
    int cam_id;
    int mCaptureWidth;
    int mCaptureHeight;
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    int mFrameRate;
    int mDisplayWidth;
    int mDisplayHeight;
    int mPreviewRotation;

    int mEveEnable;
    int mModEnable;
    int mVRPLEnable;

    int mRecEnable;
    
    int mTestDuration;  //unit:s, 0 mean infinite
}SampleAILibConfig;

class SampleAILibContext;

class EyeseeCameraCallback
    : public EyeseeLinux::EyeseeCamera::InfoCallback
    , public EyeseeLinux::EyeseeCamera::VLPRDataCallback
    , public EyeseeLinux::EyeseeCamera::FaceDetectDataCallback
    , public EyeseeLinux::EyeseeCamera::MODDataCallback
{
public:
    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);

    void onVLPRData(int chnId, const AW_AI_CVE_VLPR_RULT_S *data, EyeseeLinux::EyeseeCamera* pCamera);
    void onFaceDetectData(int chnId, const AW_AI_EVE_EVENT_RESULT_S *data, EyeseeLinux::EyeseeCamera* pCamera);
    void onMODData(int chnId, const AW_AI_CVE_DTCA_RESULT_S *data, EyeseeLinux::EyeseeCamera *pCamera);

    EyeseeCameraCallback(SampleAILibContext *pContext);
    virtual ~EyeseeCameraCallback(){}
private:
    SampleAILibContext *const mpContext;
};

class EyeseeRecorderListener : public EyeseeLinux::EyeseeRecorder::OnErrorListener
                             , public EyeseeLinux::EyeseeRecorder::OnInfoListener
                             , public EyeseeLinux::EyeseeRecorder::OnDataListener
{
public:
    EyeseeRecorderListener(SampleAILibContext *mpContext);
    void onError(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onInfo(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onData(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
private:
    SampleAILibContext *const mpContext;
};


class SampleAILibContext
{
public:
    SampleAILibContext();
    ~SampleAILibContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();
    EyeseeLinux::status_t initCVEFuncParam(AW_AI_CVE_DTCA_PARAM &paramDTCA, AW_AI_CVE_CLBR_PARAM &paramCLBR);

    SampleAILibCmdLineParam mCmdLinePara;
    SampleAILibConfig mConfigPara;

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
    EyeseeLinux::EyeseeRecorder *mpRecorder;
    EyeseeRecorderListener mRecorderListener;
    int mMuxerId;
};

#endif  /* _SAMPLE_AILIb_H_ */

