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

#ifndef _SAMPLE_PLAYER_H_
#define _SAMPLE_PLAYER_H_

#include <string>
#include <mm_comm_sys.h>
#include <mm_comm_video.h>
#include <mm_comm_vo.h>
#include <tsemaphore.h>
#include <EyeseePlayer.h>

typedef struct SamplePlayerCmdLineParam
{
    std::string mConfigFilePath;
}SamplePlayerCmdLineParam;

typedef struct SamplePlayerConfig
{
    std::string mFilePath;
    PIXEL_FORMAT_E mPicFormat; //MM_PIXEL_FORMAT_YUV_PLANAR_420
    int mVdecOutputMaxWidth;    //0 means no restraint
    int mVdecOutputMaxHeight;
    int mDisplayWidth;
    int mDisplayHeight;
    bool mbForbidAudio;
    ROTATE_E mRotation;  //clock wise: 0:0, 1:90, 2:180, 3:270
    bool mbRotateUseG2d;
    bool mbSetVideolayer;   //true:set valid video layer, false: not set layer
    VO_INTF_TYPE_E mIntfType;   //VO_INTF_LCD
    VO_INTF_SYNC_E mIntfSync;
    int mVeFreq;    //unit:MHz, 0: use default value
    bool mbLoop;    //true: loop forever; false: not loop
    int mSelectTrackIndex;
    float mfVps;
    float mAudioVolume;
}SamplePlayerConfig;

class SamplePlayerContext;

class EyeseePlayerListener : public EyeseeLinux::EyeseePlayer::OnCompletionListener
                            , public EyeseeLinux::EyeseePlayer::OnErrorListener
                            , public EyeseeLinux::EyeseePlayer::OnVideoSizeChangedListener
                            , public EyeseeLinux::EyeseePlayer::OnInfoListener
                            , public EyeseeLinux::EyeseePlayer::OnSeekCompleteListener
{
public:
    EyeseePlayerListener(SamplePlayerContext *pOwner);
    void onCompletion(EyeseeLinux::EyeseePlayer *pMp);
    bool onError(EyeseeLinux::EyeseePlayer *pMp, int what, int extra);
    void onVideoSizeChanged(EyeseeLinux::EyeseePlayer *pMp, int width, int height);
    bool onInfo(EyeseeLinux::EyeseePlayer *pMp, int what, int extra);
    void onSeekComplete(EyeseeLinux::EyeseePlayer *pMp);
private:
    SamplePlayerContext *const mpOwner;
};

class SamplePlayerContext
{
public:
    SamplePlayerContext();
    ~SamplePlayerContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();
    SamplePlayerCmdLineParam mCmdLinePara;
    SamplePlayerConfig mConfigPara;

    cdx_sem_t mSemExit;
    //int mUILayer;

    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;

    EyeseeLinux::EyeseePlayer *mpPlayer;
    EyeseePlayerListener mPlayerListener;
    int mLoopNum;
};

#endif  /* _SAMPLE_PLAYER_H_ */

