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
#ifndef _SAMPLE_RECORDSWITCHFILENORMAL_H_
#define _SAMPLE_RECORDSWITCHFILENORMAL_H_

#include <string>
#include <deque>

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_clock.h>
#include <mpi_vo.h>

#include <Errors.h>

typedef struct SampleRecordSwitchFileNormalCmdLineParam
{
    std::string mConfigFilePath;
}SampleRecordSwitchFileNormalCmdLineParam;

enum SampleSegmentMethod
{
    SegmentByTime = 0,  //by time duration
    SegmentBySize,      //by file size.
};
typedef struct SampleRecordSwitchFileNormalConfig
{
    int mMainVippWidth;
    int mMainVippHeight;
    int mSubVippWidth;
    int mSubVippHeight;
    PIXEL_FORMAT_E eMainPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    PIXEL_FORMAT_E eSubPicFormat;
    int nDisplayWidth;
    int nDisplayHeight;
    int mFrameRate;
    PAYLOAD_TYPE_E mEncodeType;
    PAYLOAD_TYPE_E mAudioEncodeType;
    int mMainEncodeWidth;
    int mMainEncodeHeight;
    int mMainEncodeBitrate;
    bool bMainEncodeOnline;
    int nMainEncodeOnlineSharebufnum;
    int mSubEncodeWidth;
    int mSubEncodeHeight;
    int mSubEncodeBitrate;

    std::string mSegmentFolderPath;
    unsigned int mSegmentCount;  //keeping segment files when app running.
    SampleSegmentMethod mSegmentMethod;
    int mSegmentDuration;  //unit:s, 0 mean infinite
    int mSegmentSize;   //unit: Byte. 0 mean infinite.
}SampleRecordSwitchFileNormalConfig;

class SampleRecordSwitchFileNormalContext;
class EyeseeCameraListener
    : public EyeseeLinux::EyeseeCamera::PictureCallback
    , public EyeseeLinux::EyeseeCamera::InfoCallback
{
public:
    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
    void onPictureTaken(int chnId, const void *data, int size, EyeseeLinux::EyeseeCamera* pCamera);

    EyeseeCameraListener(SampleRecordSwitchFileNormalContext *pContext);
    virtual ~EyeseeCameraListener(){}
private:
    SampleRecordSwitchFileNormalContext *const mpContext;
};

class EyeseeRecorderListener : public EyeseeLinux::EyeseeRecorder::OnErrorListener
                            , public EyeseeLinux::EyeseeRecorder::OnInfoListener
                            , public EyeseeLinux::EyeseeRecorder::OnDataListener
{
public:
    EyeseeRecorderListener(SampleRecordSwitchFileNormalContext *pOwner);
    void onError(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onInfo(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onData(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
private:
    SampleRecordSwitchFileNormalContext *const mpOwner;
};

class SampleRecordSwitchFileNormalContext
{
public:
    SampleRecordSwitchFileNormalContext();
    ~SampleRecordSwitchFileNormalContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();
    static EyeseeLinux::status_t CreateFolder(const std::string& strFolderPath);
    std::string MakeSegmentFileName(bool bMainFile);
    SampleRecordSwitchFileNormalCmdLineParam mCmdLinePara;
    SampleRecordSwitchFileNormalConfig mConfigPara;
    bool bSubVippEnable;
    bool bDisplayEnable;
    bool bSubEncodeEnable;

    cdx_sem_t mSemExit;
    //int mUILayer;

    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;

    CameraInfo mCameraInfo;
    EyeseeLinux::EyeseeCamera *mpCamera;
    EyeseeLinux::EyeseeRecorder *mpMainRecorder;
    EyeseeLinux::EyeseeRecorder *mpSubRecorder;
    EyeseeCameraListener mCameraListener;
    EyeseeRecorderListener mMainRecorderListener;
    EyeseeRecorderListener mSubRecorderListener;
    cdx_sem_t mSemRenderStart;
    int mMainMuxerId;
    int mSubMuxerId;
    EyeseeLinux::Mutex mFilesLock;
    std::deque<std::string> mMainSegmentFiles;
    std::deque<std::string> mSubSegmentFiles;
    int mMainFileNum;
    int mSubFileNum;
    int mMainVencId;
    int mSubVencId;
};

#endif  /* _SAMPLE_RECORDSWITCHFILENORMAL_H_ */

