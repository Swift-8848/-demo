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
#ifndef _SAMPLE_AI_BDII_H_
#define _SAMPLE_AI_BDII_H_

#include <string>
#include <deque>

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_clock.h>
#include <mpi_vo.h>

#include <Errors.h>
#include <mm_comm_sys.h>
#include <mm_comm_video.h>
#include <mm_comm_vo.h>

#include <EyeseeBDII.h>

typedef struct SampleAIBDII_CmdLineParam
{
    std::string mConfigFilePath;
}SampleAIBDII_CmdLineParam;

typedef struct SampleAIBDIIConfig
{
    int mCaptureWidth;
    int mCaptureHeight;
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    int mFrameRate;

    int mEnableDisp;
    int mDisplayWidth;
    int mDisplayHeight;
    int mPreviewRotation;

    int mBDIIEnable;
    
    int mTestDuration;  //unit:s, 0 mean infinite
}SampleAIBDIIConfig;

class SampleAIBDIIContext;

class EyeseeCameraListener
    : public EyeseeLinux::EyeseeCamera::InfoCallback
{
public:
    EyeseeCameraListener(SampleAIBDIIContext *pContext);
    virtual ~EyeseeCameraListener(){}

    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
private:
    SampleAIBDIIContext *const mpContext;
};


class EyeseeBDIIListener
    : public EyeseeLinux::EyeseeBDII::BDIIDataCallback
    , public EyeseeLinux::EyeseeBDII::ErrorCallback
{
public:
    EyeseeBDIIListener(SampleAIBDIIContext *pContext);
    virtual ~EyeseeBDIIListener(){}

    void onBDIIData(int chnId, const EyeseeLinux::CVE_BDII_RES_OUT_S *data, EyeseeLinux::EyeseeBDII* pBDII);
    void onError(int chnId, int error, EyeseeLinux::EyeseeBDII *pBDII);
private:
    SampleAIBDIIContext *const mpContext;
};


class SampleAIBDIIContext
{
public:
    SampleAIBDIIContext();
    ~SampleAIBDIIContext();

    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();

    SampleAIBDII_CmdLineParam mCmdLinePara;
    SampleAIBDIIConfig mConfigPara;

    cdx_sem_t mSemExit;
    int mUILayer;

    MPP_SYS_CONF_S mSysConf;

    VO_DEV mVoDev;
    //VO_CHN mVoChn[2];
    VO_LAYER mVoLayer[3];
    VO_VIDEO_LAYER_ATTR_S mLayerAttr[3];

    CameraInfo mCameraInfo[2];
    int mCamChnId[2];
    EyeseeLinux::EyeseeCamera *mpCamera[2];

    EyeseeLinux::EyeseeBDII *mpBDII;

    EyeseeCameraListener *mpCameraCallback;
    EyeseeBDIIListener *mpBDIIListener;
};

#endif  /* _SAMPLE_AI_BDII_H_ */

