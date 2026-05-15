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
#ifndef _SAMPLE_USBCAMERA_H_
#define _SAMPLE_USBCAMERA_H_

#include <string>
#include <deque>

#include <mm_comm_sys.h>
#include <mm_comm_vo.h>

#include <EyeseeUSBCamera.h>
#include <EyeseeRecorder.h>

struct SampleUSBCamCmdLineParam
{
    std::string mConfigFilePath;
};

struct SampleUSBCamConfig
{
    std::string mUSBCamDevName;
    int mCaptureWidth;
    int mCaptureHeight;
    UVC_CAPTURE_FORMAT mPicFormat;
    int mFrameRate;
    int mFrameNum;

    int mVdecFlag;
    int mVdecBufSize;
    int mVdecPriority;
    int mVdecPicWidth;
    int mVdecPicHeight;
    PIXEL_FORMAT_E mVdecOutputPixelFormat;
    int mVdecSubPicEnable;
    int mVdecSubPicWidth;
    int mVdecSubPicHeight;
    PIXEL_FORMAT_E mVdecSubOutputPixelFormat;
    int mVdecExtraFrameNum;

    int mDispChnNum;
    int mDispWidth;
    int mDispHeight;
    int mPreviewRotation;

    UvcChn mPhotoChn;
    int mPhotoNum;
    int mPhotoInterval; //unit:ms
    bool mPhotoPostviewEnable;   //if enable postview encode.
    int mPhotoWidth;
    int mPhotoHeight;
    int mPhotoThumbWidth;
    int mPhotoThumbHeight;

    UvcChn mEncodeChn;
    PAYLOAD_TYPE_E mEncodeType;
    int mEncodeWidth;
    int mEncodeHeight;
    int mEncodeBitrate;
    std::string mDirPath;
    unsigned int mSegmentCounts;
    unsigned int mSegmentDuration;

    int mTestDuration;
};

class SampleUSBCamContext;

class EyeseeUSBCameraCallback
    : public EyeseeLinux::EyeseeUSBCamera::PictureCallback
    , public EyeseeLinux::EyeseeUSBCamera::InfoCallback
    , public EyeseeLinux::EyeseeUSBCamera::ErrorCallback
    , public EyeseeLinux::PictureRegionCallback
{
public:
    virtual void onError(UvcChn chnId, CameraMsgErrorType error, EyeseeLinux::EyeseeUSBCamera *pCamera) override;
    virtual bool onInfo(UvcChn chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeUSBCamera *pCamera) override;
    virtual void onPictureTaken(UvcChn chnId, const void *data, int size, EyeseeLinux::EyeseeUSBCamera* pCamera) override;
    virtual void addPictureRegion(std::list<PictureRegionType> &rPictureRegionList) override;

    enum class PicType
    {
        PicType_Main = 0,
        PicType_Thumb = 1,
    };
    EyeseeUSBCameraCallback(SampleUSBCamContext *pContext);
    virtual ~EyeseeUSBCameraCallback();
private:
    SampleUSBCamContext *const mpContext;
};

class EyeseeRecorderListener : public EyeseeLinux::EyeseeRecorder::OnErrorListener
                            , public EyeseeLinux::EyeseeRecorder::OnInfoListener
                            , public EyeseeLinux::EyeseeRecorder::OnDataListener
{
public:
    EyeseeRecorderListener(SampleUSBCamContext *pOwner);    
    virtual void onError(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra) override;
    virtual void onInfo(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra) override;
    virtual void onData(EyeseeLinux::EyeseeRecorder *pMr, int what, int extra) override;
private:
     SampleUSBCamContext  * const mpOwner;
};

class SampleUSBCamContext
{
public:
    SampleUSBCamContext();
    ~SampleUSBCamContext();
    SampleUSBCamContext(const SampleUSBCamContext &other) = delete; //do not allow to copy
    SampleUSBCamContext& operator=(const SampleUSBCamContext &other) = delete;

    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);   
    EyeseeLinux::status_t loadConfig();    
    static EyeseeLinux::status_t CreateFolder(const std::string& strFolderPath);   
    std::string MakeSegmentFileName();

    MPP_SYS_CONF_S mSysConf;
    SampleUSBCamCmdLineParam mCmdLineParam;
    SampleUSBCamConfig mConfigParam;

    EyeseeLinux::EyeseeUSBCamera::USBCameraCaptureParam mUSBCamCapParam;
    EyeseeLinux::EyeseeUSBCamera::USBCameraVdecParam mUsbCamVdecParam;
    //vo 
    int mUILayer;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;
    UvcChn mDisplayUvcChn;

    //muxid
    int mMuxerId;
    
    EyeseeLinux::EyeseeUSBCamera *mpUSBCamera;
    EyeseeLinux::EyeseeRecorder *mpRecorder;
    EyeseeUSBCameraCallback mUSBCameraListener;
    EyeseeRecorderListener mRecorderListener;

    std::deque<std::string> mSegmentFiles;
    unsigned int mFileNum;
    unsigned int mPicNum;
    std::vector<int> mPicNumArray;
    //unsigned int mFileNumMax;
    //unsigned int mSegmentSize;
    
    cdx_sem_t mSemExit;
    
};


#endif

