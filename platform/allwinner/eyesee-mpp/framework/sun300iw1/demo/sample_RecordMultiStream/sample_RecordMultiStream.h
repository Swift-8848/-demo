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
#ifndef __SAMPLE_RECORDMULTISTREAM_H__
#define __SAMPLE_RECORDMULTISTREAM_H__

#include <deque>

#include <plat_type.h>
#include <tsemaphore.h>
#include <mpi_sys.h>
#include <mpi_clock.h>
#include <mpi_vo.h>
#include <mpi_venc.h>

#include <string.h>

#include <Errors.h>

typedef struct SampleRecordMultiStreamCmdLineParam
{
    std::string mConfigFilePath;
}SampleRecordMultiStreamCmdLineParam;

typedef struct SampleRecordMultiStreamConfig
{
    int mCaptureWidth;
    int mCaptureHeight;
    int mViClock;
    int mVeClock;
    PIXEL_FORMAT_E mCaptureFormat;
    int mPreviewWidth;
    int mPreviewHeight;
    PIXEL_FORMAT_E mPreviewFormat;
    int mDigitalZoom;
    int mDispWidth;
    int mDispHeight;
    bool mbPreviewEnable;
    int mFrameRate;

    //first venc
    int mVipp0; //venc0 use which vipp's frames to encode.
    PAYLOAD_TYPE_E mEncodeType_0;
    int mDstFrameRate_0;
    int mEncodeWidth_0;
    int mEncodeHeight_0;
    int mIDRFrameInterval_0;
    int mEncodeBitrate_0;
    /* Only vipp0 & venc0 support online */
    int mOnlineEnable_0;
    int mOnlineShareBufNum_0;

    //second venc
    int mVipp1;
    PAYLOAD_TYPE_E mEncodeType_1;
    int mDstFrameRate_1;
    int mEncodeWidth_1;
    int mEncodeHeight_1;
    int mIDRFrameInterval_1;
    int mEncodeBitrate_1;

    PAYLOAD_TYPE_E mAudioEncodeType;
    int mAudioSampleRate;
    int mAudioChannelNum;
    int mAudioEncodeBitrate;    //bps

    int mSegmentCount;  //0: disable segment, >=1: keeping file number.
    int mSegmentDuration;   //unit:s

    int mEncodeDuration;  //unit:s, 0 mean infinite
    std::string mEncodeFolderPath;
    std::string mFileName;

    int mSkipStream;

    int mMuxCacheEnable;
    int mMuxCacheStrmIdsFilterEnable;

}SampleRecordMultiStreamConfig;

class SampleRecordMultiStreamContext;
class EyeseeCameraListener
    : public EyeseeLinux::EyeseeCamera::PictureCallback
    , public EyeseeLinux::EyeseeCamera::InfoCallback
{
public:
    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
    void onPictureTaken(int chnId, const void *data, int size, EyeseeLinux::EyeseeCamera *pCamera);

    EyeseeCameraListener(SampleRecordMultiStreamContext *pContext);
    virtual ~EyeseeCameraListener(){}
private:
    SampleRecordMultiStreamContext *const mpContext;
};

class EyeseeRecorderListener : public EyeseeLinux::EyeseeRecorder::OnErrorListener
                        , public EyeseeLinux::EyeseeRecorder::OnInfoListener
                        , public EyeseeLinux::EyeseeRecorder::OnDataListener
{
public:
    void onError(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onInfo(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);
    void onData(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra);

    EyeseeRecorderListener(SampleRecordMultiStreamContext *pOwner);
private:
    SampleRecordMultiStreamContext *const mpOwner;
};

class SampleRecordMultiStreamContext
{
public:
    SampleRecordMultiStreamContext();
    ~SampleRecordMultiStreamContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig(int argc, char *argv[]);
    static EyeseeLinux::status_t CreateFolder(const std::string &strFoldrpath);
    std::string MakeSegmentFileName();
    SampleRecordMultiStreamCmdLineParam mCmdLinePara;
    SampleRecordMultiStreamConfig mConfigPara;

    int mVipp0;
    int mVipp1;

    int mVencId0;   //vencId, app decide.
    int mVencId1;   //vencId, app decide.

    cdx_sem_t mSemExit;
    //int mUILayer;

    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;

    CameraInfo mCameraInfo;
    EyeseeLinux::EyeseeCamera *mpCamera;
    EyeseeLinux::EyeseeRecorder *mpRecorder;
    EyeseeCameraListener mCameraListener;
    EyeseeRecorderListener mRecorderListener;
    cdx_sem_t mSemRenderStart;

    int mMuxerId;
    std::deque<std::string> mSegmentFiles;
    int mFileNum;
};

#endif  /* __SAMPLE_RECORDMULTISTREAM_H__ */
