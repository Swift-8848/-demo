
#ifndef _SAMPLE_PLAYER_H_
#define _SAMPLE_PLAYER_H_

#include <string>
#include <pthread.h>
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
    ROTATE_E mRotation;  //clock wise: 0:0, 1:90, 2:180, 3:270
    bool mbRotateUseG2d;
    bool mbSetVideolayer;   //true:set valid video layer, false: not set layer
    int mSelectTrackIndex;
    float mfVps;
    float mAudioVolume;
    int mRotationDebug;  //0:disable, 1:enable rotation debug mode
}SamplePlayerConfig;

class SampleVdecDynRotPlayerContext;

class EyeseePlayerListener : public EyeseeLinux::EyeseePlayer::OnCompletionListener
                            , public EyeseeLinux::EyeseePlayer::OnErrorListener
                            , public EyeseeLinux::EyeseePlayer::OnVideoSizeChangedListener
                            , public EyeseeLinux::EyeseePlayer::OnInfoListener
                            , public EyeseeLinux::EyeseePlayer::OnSeekCompleteListener
{
public:
    EyeseePlayerListener(SampleVdecDynRotPlayerContext *pOwner);
    void onCompletion(EyeseeLinux::EyeseePlayer *pMp);
    bool onError(EyeseeLinux::EyeseePlayer *pMp, int what, int extra);
    void onVideoSizeChanged(EyeseeLinux::EyeseePlayer *pMp, int width, int height);
    bool onInfo(EyeseeLinux::EyeseePlayer *pMp, int what, int extra);
    void onSeekComplete(EyeseeLinux::EyeseePlayer *pMp);
private:
    SampleVdecDynRotPlayerContext *const mpOwner;
};

class SampleVdecDynRotPlayerContext
{
public:
    SampleVdecDynRotPlayerContext();
    ~SampleVdecDynRotPlayerContext();
    EyeseeLinux::status_t ParseCmdLine(int argc, char *argv[]);
    EyeseeLinux::status_t loadConfig();

    // Keyboard thread function for dynamic rotation
    static void* KeyboardInputThread(void* pThreadData);
    void initRotation();
    void rotationDebug(SampleVdecDynRotPlayerContext* pContext, ROTATE_E val);
    SamplePlayerCmdLineParam mCmdLinePara;
    SamplePlayerConfig mConfigPara;

    cdx_sem_t mSemExit;
    int mUILayer;

    MPP_SYS_CONF_S mSysConf;
    VO_DEV mVoDev;
    VO_LAYER mVoLayer;
    VO_VIDEO_LAYER_ATTR_S mLayerAttr;
    RECT_S mOriginalVoDispRect;  // Store original display rectangle for rotation

    EyeseeLinux::EyeseePlayer *mpPlayer;
    EyeseePlayerListener mPlayerListener;
    int mLoopNum;

    pthread_t mKeyboardThread;  // Thread for keyboard input handling
    BOOL mKeyboardThreadRunning;  // Flag to control keyboard thread
    int mCurrentRotation;  // Current rotation angle (0, 1, 2, 3)
};

#endif  /* _SAMPLE_PLAYER_H_ */

