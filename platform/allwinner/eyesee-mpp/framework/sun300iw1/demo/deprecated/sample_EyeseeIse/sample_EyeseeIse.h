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

#ifndef _SAMPLE_EYESEEISE_H_
#define _SAMPLE_EYESEEISE_H_

#include <string>
#include <deque>

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_clock.h>
#include <mpi_vo.h>

#include <Errors.h>

typedef struct SampleEyeseeIseCmdLineParam
{
    std::string mConfigFilePath;
}SampleEyeseeIseCmdLineParam;

class SampleEyeseeIseContext;
class EyeseeCameraListener
    : public EyeseeLinux::EyeseeCamera::PictureCallback
    , public EyeseeLinux::EyeseeCamera::InfoCallback
{
public:
    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
    void onPictureTaken(int chnId, const void *data, int size, EyeseeLinux::EyeseeCamera* pCamera);

    EyeseeCameraListener(SampleEyeseeIseContext *pContext);
    virtual ~EyeseeCameraListener(){}
private:
    SampleEyeseeIseContext *const mpContext;
};

class SampleEyeseeIseContext;
class EyeseeIseListener
    : public EyeseeLinux::EyeseeISE::PictureCallback
    , public EyeseeLinux::EyeseeISE::ErrorCallback
{
public:
    //bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
    void onPictureTaken(int chnId, const void *data, int size, EyeseeLinux::EyeseeISE* pISE);
    void onError(int chnId, int error, EyeseeLinux::EyeseeISE *pISE);

    EyeseeIseListener(SampleEyeseeIseContext *pContext);
    virtual ~EyeseeIseListener(){}
private:
    SampleEyeseeIseContext *const mpContext;
};

// not use recorder
class EyeseeRecorderListener : public EyeseeLinux::EyeseeRecorder::OnErrorListener
                            , public EyeseeLinux::EyeseeRecorder::OnInfoListener
                            , public EyeseeLinux::EyeseeRecorder::OnDataListener
{
public:
    EyeseeRecorderListener(SampleEyeseeIseContext *pOwner);
    void onError(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onInfo(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onData(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
private:
    SampleEyeseeIseContext *const mpOwner;
};

class SampleEyeseeIseContext
{
public:
    SampleEyeseeIseContext();
    ~SampleEyeseeIseContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();

    cdx_sem_t mSemExit;
    int mUILayer;

    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;
    VO_LAYER mCamVoLayer[2];
    int mCamChnId[4];

    ISE_CHN_ATTR_S mIseChnAttr[4];
    VO_LAYER mIseVoLayer[4];
    ISE_CHN mIseChnId[4][4];

    CameraInfo mCameraInfo[2];
    EyeseeLinux::EyeseeCamera *mpCamera[2];
    EyeseeLinux::EyeseeISE *mpIse[4];
    EyeseeLinux::EyeseeRecorder *mpRecorder[4];
    EyeseeCameraListener mCameraListener;
    EyeseeIseListener mIseListener;
    EyeseeRecorderListener mRecorderListener;   // not use
    cdx_sem_t mSemRenderStart;


    int mMuxerId[2];
    std::deque<std::string> mSegmentFiles;
    int mFileNum;

    int mCamPicNum;
    int mIsePicNum;
};

#endif  /* _SAMPLE_EYESEEISE_H_ */

