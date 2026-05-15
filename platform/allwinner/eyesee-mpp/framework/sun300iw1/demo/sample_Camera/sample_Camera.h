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

#ifndef _SAMPLE_CAMERA_H_
#define _SAMPLE_CAMERA_H_

#include <string>
#include <mm_comm_sys.h>
#include <mm_comm_video.h>
#include <mm_comm_vo.h>
#include <tsemaphore.h>
#include <EyeseeCamera.h>

typedef struct SampleCameraCmdLineParam
{
    std::string mConfigFilePath;
}SampleCameraCmdLineParam;

typedef struct OSDConfigPara
{
    RGN_TYPE_E mOSDType;
    int mOSDPriority;
    int mOSDColor;  //ARGB
    bool mbOSDColorInvert;
    int mInvertLumThresh;
    int mInvertUnitWidth;
    int mInvertUnitHeight;
    RECT_S mOSDRect;
}OSDConfigPara;

typedef struct SampleCameraConfig
{
    int mCaptureWidth;
    int mCaptureHeight;
    int mViClock;   //MHz, 0 means use default.
    int mDigitalZoom;   //0~10
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    enum v4l2_colorspace mColorSpace;
    int mFrameNum;
    int mFrameRate;
    int mDisplayFrameRate;  //0 means display every frame.
    int mDisplayWidth;
    int mDisplayHeight;
    int mPreviewRotation;
    RECT_S mUserRegion;
    RECT_S mB4G2dUserRegion;
    int nSwitchRenderTimes;

    bool mbAntishakeEnable;
    int mAntishakeInputBuffers;
    int mAntishakeOutputBuffers;
    int mAntishakeOperationMode;

    int mJpegWidth;
    int mJpegHeight;
    int mJpegQuality;
    int mJpegThumbWidth;
    int mJpegThumbHeight;
    int mJpegThumbQuality;
    bool mbJpegThumbfileFlag;
    int mJpegNum;
    int mJpegInterval;  //unit:ms
    std::string mJpegFolderPath;

    int jpeg_region_overlay_x;
    int jpeg_region_overlay_y;
    int jpeg_region_overlay_w;
    int jpeg_region_overlay_h;
    int jpeg_region_overlay_priority;
    int jpeg_region_overlay_invert;

    int jpeg_region_cover_x;
    int jpeg_region_cover_y;
    int jpeg_region_cover_w;
    int jpeg_region_cover_h;
    int jpeg_region_cover_color;
    int jpeg_region_cover_priority;
    
    std::vector<OSDConfigPara> mOSDConfigParams;

    int mTestDuration;  //unit:s, 0 mean infinite
}SampleCameraConfig;

class SampleCameraContext;

class EyeseeCameraCallback
    : public EyeseeLinux::EyeseeCamera::PictureCallback
    , public EyeseeLinux::EyeseeCamera::InfoCallback
{
public:
    bool onInfo(int chnId, CameraMsgInfoType info, int extra, EyeseeLinux::EyeseeCamera *pCamera);
    void onPictureTaken(int chnId, const void *data, int size, EyeseeLinux::EyeseeCamera* pCamera);

    enum PicType
    {
        PicType_Main = 0,
        PicType_Thumb = 1,
    };
    PicType mPicType;
    EyeseeCameraCallback(SampleCameraContext *pContext);
    virtual ~EyeseeCameraCallback(){}
private:
    SampleCameraContext *const mpContext;
};

class SampleCameraPictureRegionCallback : public EyeseeLinux::PictureRegionCallback
{
public:
    SampleCameraPictureRegionCallback(){}
    ~SampleCameraPictureRegionCallback(){};
    virtual void addPictureRegion(std::list<PictureRegionType> &rPictureRegionList);
};

class SampleCameraContext
{
public:
    SampleCameraContext();
    ~SampleCameraContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();
    static EyeseeLinux::status_t CreateFolder(const std::string& strFolderPath);
    SampleCameraCmdLineParam mCmdLinePara;
    SampleCameraConfig mConfigPara;
    bool bDisplayEnable;

    cdx_sem_t mSemExit;
    //int mUILayer;

    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;

    CameraInfo mCameraInfo;
    EyeseeLinux::EyeseeCamera *mpCamera;
    EyeseeCameraCallback mCameraCallbacks;
    EyeseeCameraCallback mCameraThumbPictureCallback;
    SampleCameraPictureRegionCallback mSampleCameraPictureRegionCallback;
    cdx_sem_t mSemRenderStart;
    int mPicNum;
    int mScalerOutChns;

    //std::list<EyeseeLinux::OSDRectInfo> mOSDRects;
    //RGN_HANDLE mOverlayHandle;
    //RGN_HANDLE mCoverHandle;
    std::list<RGN_HANDLE> mRgnHandleList;
};

#endif  /* _SAMPLE_CAMERA_H_ */

