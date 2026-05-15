//#define LOG_NDEBUG 0
#define LOG_TAG "sample_VdecDynRot_Player"
#include <utils/plat_log.h>

#include <sys/stat.h>
#include <cstdio>
#include <csignal>
#include <iostream>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

#include <hwdisplay.h>
#include <confparser.h>
#include <mpi_sys.h>
#include <mpi_vo.h>
#include <mpi_vdec.h>

#include "sample_VdecDynRot_Player_config.h"
#include "sample_VdecDynRot_Player.h"

using namespace std;
using namespace EyeseeLinux;

static SampleVdecDynRotPlayerContext *pSampleVdecDynRotPlayerContext = NULL;

static void handle_exit(int signo)
{
    alogd("user want to exit!");
    if(pSampleVdecDynRotPlayerContext!=NULL)
    {
        cdx_sem_up(&pSampleVdecDynRotPlayerContext->mSemExit);
    }
}

void EyeseePlayerListener::onCompletion(EyeseePlayer *pMp)
{
    alogd("receive onCompletion message!");
    cdx_sem_up(&mpOwner->mSemExit);
}

bool EyeseePlayerListener::onError(EyeseePlayer *pMp, int what, int extra)
{
    alogd("receive onError message![%d][%d]", what, extra);    //what: EyeseeLinux::EyeseePlayer::MEDIA_ERROR_UNKNOWN, extra: 
    switch(what)
    {
        case EyeseeLinux::EyeseePlayer::MEDIA_ERROR_IO:
            break;
        default:
            break;
    }
    return true;
}

void EyeseePlayerListener::onVideoSizeChanged(EyeseePlayer *pMp, int width, int height)
{
    alogd("receive onVideoSizeChanged message!size[%dx%d]", width, height);
}

bool EyeseePlayerListener::onInfo(EyeseePlayer *pMp, int what, int extra)
{
    alogd("receive onInfo message! media_info_type[%d] extra[%d]", what, extra);    //what: EyeseeLinux::EyeseePlayer::MEDIA_INFO_UNKNOWN
    switch(what)
    {
        case EyeseeLinux::EyeseePlayer::MEDIA_INFO_VIDEO_RENDERING_START:
            break;
        default:
            break;
    }
    return true;
}

void EyeseePlayerListener::onSeekComplete(EyeseePlayer *pMp)
{
    alogd("receive onSeekComplete message!");
}

EyeseePlayerListener::EyeseePlayerListener(SampleVdecDynRotPlayerContext *pOwner)
    : mpOwner(pOwner)
{
}

SampleVdecDynRotPlayerContext::SampleVdecDynRotPlayerContext()
    :mPlayerListener(this)
{
    cdx_sem_init(&mSemExit, 0);
    //mUILayer = HLAY(2, 0);
    mVoDev = -1;
    mVoLayer = -1;
    mpPlayer = NULL;
    mLoopNum = 0;
    mKeyboardThreadRunning = FALSE;
    mCurrentRotation = 0;
    bzero(&mConfigPara,sizeof(mConfigPara));
    bzero(&mOriginalVoDispRect,sizeof(mOriginalVoDispRect));
}

SampleVdecDynRotPlayerContext::~SampleVdecDynRotPlayerContext()
{
    cdx_sem_deinit(&mSemExit);
    if(mpPlayer!=NULL)
    {
        aloge("fatal error! EyeseePlayer is not destruct!");
    }
}

status_t SampleVdecDynRotPlayerContext::ParseCmdLine(int argc, char *argv[])
{
    alogd("this program path:[%s], arg number is [%d]", argv[0], argc);
    status_t ret = NO_ERROR;
    int i=1;
    while(i < argc)
    {
        if(!strcmp(argv[i], "-path"))
        {
            if(++i >= argc)
            {
                std::string errorString;
                errorString = "fatal error! use -h to learn how to set parameter!!!";
                cout<<errorString<<endl;
                ret = -1;
                break;
            }
            mCmdLinePara.mConfigFilePath = argv[i];
        }
        else if(!strcmp(argv[i], "-h"))
        {
            std::string helpString;
            helpString += "CmdLine param example:\n";
            helpString += "\t run -path /home/sample_VdecDynRot_Player.conf\n";
            helpString += "\nConfig file parameters:\n";
            helpString += "\t rotation_debug: 0 (disable) or 1 (enable dynamic rotation via keyboard)\n";
            helpString += "\t When rotation_debug=1, use keys 0-3 for rotation (0°, 90°, 180°, 270°), q to quit\n";
            cout<<helpString<<endl;
            ret = 1;
            break;
        }
        else
        {
            std::string ignoreString;
            ignoreString += "ignore invalid CmdLine param:[";
            ignoreString += argv[i];
            ignoreString += ", type -h to get how to set parameter!";
            cout<<ignoreString<<endl;
        }
        i++;
    }
    return ret;
}

status_t SampleVdecDynRotPlayerContext::loadConfig()
{
    int ret;
    char *ptr;
    std::string& ConfigFilePath = mCmdLinePara.mConfigFilePath;
    if(ConfigFilePath.empty())
    {
        alogd("user not set config file. use default test parameter!");
        mConfigPara.mFilePath = "/mnt/extsd/test.mp4";
        mConfigPara.mPicFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        mConfigPara.mVdecOutputMaxWidth = 0;
        mConfigPara.mVdecOutputMaxHeight = 0;
        mConfigPara.mDisplayWidth = 480;
        mConfigPara.mDisplayHeight = 640; 
        mConfigPara.mRotation = ROTATE_NONE;
        mConfigPara.mbRotateUseG2d = true;
        mConfigPara.mbSetVideolayer = true;
        mConfigPara.mSelectTrackIndex = 0;
        mConfigPara.mfVps = 1;
        mConfigPara.mAudioVolume = 0.9;
        mConfigPara.mRotationDebug = 0;
        return SUCCESS;
    }
    CONFPARSER_S stConfParser;
    ret = createConfParser(ConfigFilePath.c_str(), &stConfParser);
    if(ret < 0)
    {
        aloge("load conf fail");
        return UNKNOWN_ERROR;
    }
    mConfigPara.mFilePath = GetConfParaString(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_FILE_PATH, NULL);
    char *pStrPixelFormat = (char*)GetConfParaString(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_PIC_FORMAT, NULL); 
    if(!strcasecmp(pStrPixelFormat, "yu12"))
    {
        mConfigPara.mPicFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
    }
    else if(!strcasecmp(pStrPixelFormat, "yv12"))
    {
        mConfigPara.mPicFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
    }
    else if(!strcasecmp(pStrPixelFormat, "nv21"))
    {
        mConfigPara.mPicFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    }
    else if(!strcasecmp(pStrPixelFormat, "nv12"))
    {
        mConfigPara.mPicFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
    }
    else
    {
        aloge("fatal error! conf file pic_format is [%s]?", pStrPixelFormat);
        mConfigPara.mPicFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    }
    mConfigPara.mVdecOutputMaxWidth = GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_VDEC_OUTPUT_MAX_WIDTH, 0);
    mConfigPara.mVdecOutputMaxHeight = GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_VDEC_OUTPUT_MAX_HEIGHT, 0);
    mConfigPara.mDisplayWidth = GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_DISPLAY_WIDTH, 0);
    mConfigPara.mDisplayHeight = GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_DISPLAY_HEIGHT, 0);
    mConfigPara.mRotation = (ROTATE_E)GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_ROTATION, 0);
    mConfigPara.mbRotateUseG2d = (bool)GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_ROTATE_USE_G2D, 0);
    mConfigPara.mbSetVideolayer = (bool)GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_SET_VIDEOLAYER, 0); 
    mConfigPara.mSelectTrackIndex = GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_SELECT_TRACK_INDEX, 0);
    mConfigPara.mfVps = (float)GetConfParaDouble(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_VPS, 1);
    mConfigPara.mAudioVolume = (float)GetConfParaDouble(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_AUDIO_VOLUME, 1);
    mConfigPara.mRotationDebug = GetConfParaInt(&stConfParser, SAMPLE_VDECDYNROT_PLAYER_KEY_ROTATION_DEBUG, 0);
    destroyConfParser(&stConfParser);
    return SUCCESS;
}

// Keyboard input thread for dynamic rotation
void* SampleVdecDynRotPlayerContext::KeyboardInputThread(void* pThreadData)
{
    SampleVdecDynRotPlayerContext* pContext = (SampleVdecDynRotPlayerContext*)pThreadData;
    int ret;

    alogd("keyboard input thread start!");

    // Set terminal to raw mode for immediate key capture
    struct termios old_tio, new_tio;
    tcgetattr(STDIN_FILENO, &old_tio);
    new_tio = old_tio;
    new_tio.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio);

    // Set stdin to non-blocking mode
    int old_flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, old_flags | O_NONBLOCK);

    while (pContext->mKeyboardThreadRunning)
    {
        char key = 0;
        if (read(STDIN_FILENO, &key, 1) == 1)
        {
            switch (key)
            {
                case '0':
                case '1':
                case '2':
                case '3':
                {
                    int rotation = key - '0';
                    alogd("set rotation to %d degrees", rotation * 90);

                    // Set rotation through EyeseePlayer
                    pContext->mpPlayer->setRotation((ROTATE_E)rotation, pContext->mConfigPara.mbRotateUseG2d);
                    pContext->mCurrentRotation = rotation;

                    // Adjust VO display if needed (similar to reference implementation)
                    if (pContext->mConfigPara.mRotationDebug)
                    {
                        pContext->rotationDebug(pContext, (ROTATE_E)rotation);
                    }
                    break;
                }
                case 'q':
                case 'Q':
                {
                    alogd("quit by user input");
                    cdx_sem_up(&pContext->mSemExit);
                    break;
                }
                default:
                    break;
            }
        }

        usleep(100000); // 100ms delay
    }

    // Restore terminal settings
    tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
    fcntl(STDIN_FILENO, F_SETFL, old_flags);

    alogd("keyboard input thread exit!");
    return NULL;
}

void SampleVdecDynRotPlayerContext::initRotation()
{
    // Store original display rectangle
    AW_MPI_VO_GetVideoLayerAttr(mVoLayer, &mLayerAttr);
    mOriginalVoDispRect.X = mLayerAttr.stDispRect.X;
    mOriginalVoDispRect.Y = mLayerAttr.stDispRect.Y;
    mOriginalVoDispRect.Width = mLayerAttr.stDispRect.Width;
    mOriginalVoDispRect.Height = mLayerAttr.stDispRect.Height;

    mCurrentRotation = (int)mConfigPara.mRotation;
    alogd("init rotation: %d degrees", mCurrentRotation * 90);
}

void SampleVdecDynRotPlayerContext::rotationDebug(SampleVdecDynRotPlayerContext* pContext, ROTATE_E val)
{
    pContext->mpPlayer->setRotation(val, pContext->mConfigPara.mbRotateUseG2d);

    // Similar to the reference implementation
    VO_VIDEO_LAYER_ATTR_S stLayerAttr;
    AW_MPI_VO_GetVideoLayerAttr(mVoLayer, &stLayerAttr);

    // Store original dimensions if not already stored
    if (mOriginalVoDispRect.Width == 0 || mOriginalVoDispRect.Height == 0)
    {
        mOriginalVoDispRect = stLayerAttr.stDispRect;
    }

    // Adjust display rectangle based on rotation
    if (mCurrentRotation == 1 || mCurrentRotation == 3)  // 90 or 270 degrees
    {
        // Swap width and height
        stLayerAttr.stDispRect.Width = mOriginalVoDispRect.Height;
        stLayerAttr.stDispRect.Height = mOriginalVoDispRect.Width;
    }
    else  // 0 or 180 degrees
    {
        // Use original dimensions
        stLayerAttr.stDispRect.Width = mOriginalVoDispRect.Width;
        stLayerAttr.stDispRect.Height = mOriginalVoDispRect.Height;
    }

    AW_MPI_VO_SetVideoLayerAttr(mVoLayer, &stLayerAttr);
    alogd("rotation debug: set display rect to [%d,%d,%dx%d] for rotation %d", 
          stLayerAttr.stDispRect.X, stLayerAttr.stDispRect.Y,
          stLayerAttr.stDispRect.Width, stLayerAttr.stDispRect.Height,
          mCurrentRotation * 90);
}

int main(int argc, char *argv[])
{
    int result = 0;
    cout<<"hello, sample_VdecDynRot_Player!"<<endl;
    GLogConfig stGLogConfig =
    {
        .FLAGS_logtostderr = 1,
        .FLAGS_colorlogtostderr = 1,
        .FLAGS_stderrthreshold = _GLOG_WARN,
        .FLAGS_minloglevel = _GLOG_INFO,
        .FLAGS_logbuflevel = -1,
        .FLAGS_logbufsecs = 0,
        .FLAGS_max_log_size = 1,
        .FLAGS_stop_logging_if_full_disk = 1,
    };
    strcpy(stGLogConfig.LogDir, "/tmp/log");
    strcpy(stGLogConfig.InfoLogFileNameBase, "LOG-");
    strcpy(stGLogConfig.LogFileNameExtension, "IPC-");
    log_init(argv[0], &stGLogConfig);
    SampleVdecDynRotPlayerContext *pContext = new SampleVdecDynRotPlayerContext;
    pSampleVdecDynRotPlayerContext = pContext;
    //parse command line param
    if(pContext->ParseCmdLine(argc, argv) != NO_ERROR)
    {
        //aloge("fatal error! command line param is wrong, exit!");
        result = -1;
        return result;
    }
    //parse config file.
    if(pContext->loadConfig() != SUCCESS)
    {
        aloge("fatal error! no config file or parse conf file fail");
        result = -1;
        return result;
    }
    //register process function for SIGINT, to exit program.
    if (signal(SIGINT, handle_exit) == SIG_ERR)
        perror("can't catch SIGSEGV");
    //init mpp system
    memset(&pContext->mSysConf, 0, sizeof(MPP_SYS_CONF_S));
    pContext->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->mSysConf);
    AW_MPI_SYS_Init();

    pContext->mpPlayer = new EyeseePlayer;
    pContext->mVoDev = 0;
    AW_MPI_VO_Enable(pContext->mVoDev);
    //AW_MPI_VO_AddOutsideVideoLayer(pContext->mUILayer);
    //AW_MPI_VO_CloseVideoLayer(pContext->mUILayer);//close ui layer.
    VO_LAYER hlay = 0;
    while(hlay < VO_MAX_LAYER_NUM)
    {
        if(SUCCESS == AW_MPI_VO_EnableVideoLayer(hlay))
        {
            break;
        }
        hlay++;
    }
    if(hlay >= VO_MAX_LAYER_NUM)
    {
        aloge("fatal error! enable video layer fail!");
    }
    AW_MPI_VO_GetVideoLayerAttr(hlay, &pContext->mLayerAttr);
    pContext->mLayerAttr.stDispRect.X = 0;
    pContext->mLayerAttr.stDispRect.Y = 0;
    pContext->mLayerAttr.stDispRect.Width = pContext->mConfigPara.mDisplayWidth;
    pContext->mLayerAttr.stDispRect.Height = pContext->mConfigPara.mDisplayHeight;
    AW_MPI_VO_SetVideoLayerAttr(hlay, &pContext->mLayerAttr);
    pContext->mVoLayer = hlay;
    alogd("requestSurface hlay=%d", pContext->mVoLayer);

    // Initialize rotation settings
    pContext->initRotation();
    pContext->mpPlayer->setOnCompletionListener(&pContext->mPlayerListener);
    pContext->mpPlayer->setOnErrorListener(&pContext->mPlayerListener);
    pContext->mpPlayer->setOnVideoSizeChangedListener(&pContext->mPlayerListener);
    pContext->mpPlayer->setOnInfoListener(&pContext->mPlayerListener);
    pContext->mpPlayer->setOnSeekCompleteListener(&pContext->mPlayerListener);
    pContext->mpPlayer->setDataSource(pContext->mConfigPara.mFilePath);
    std::vector<EyeseePlayer::TrackInfo> trackInfo;
    pContext->mpPlayer->getTrackInfo(trackInfo);
    for (std::vector<EyeseePlayer::TrackInfo>::iterator it = trackInfo.begin(); it != trackInfo.end(); ++it)
    {
        switch (it->mTrackType)
        {
            case EyeseePlayer::TrackInfo::MEDIA_TRACK_TYPE_VIDEO:
            {
                alogd("%s, CodeType: %d, Width: %d, Height: %d",
                    it->mLanguage.c_str(), it->mVideoTrackInfo.mCodecType,
                    it->mVideoTrackInfo.mWidth, it->mVideoTrackInfo.mHeight);
                break;
            }
            case EyeseePlayer::TrackInfo::MEDIA_TRACK_TYPE_AUDIO:
            {
                alogd("%s, CodeType: %d, SampleRate: %d, ChannelNum: %d",
                    it->mLanguage.c_str(), it->mAudioTrackInfo.mCodecType,
                    it->mAudioTrackInfo.mSampleRate, it->mAudioTrackInfo.mChannelNum);
                break;
            }
            case EyeseePlayer::TrackInfo::MEDIA_TRACK_TYPE_TIMEDTEXT:
            {
                alogd("%s", it->mLanguage.c_str());
                break;
            }
            default:
                alogw("unsuport Track Type: %d", it->mTrackType);
                break;
        }
    }
    pContext->mpPlayer->selectTrack(pContext->mConfigPara.mSelectTrackIndex);
    //mCMP->setAudioStreamType(AUDIO_STREAM_MUSIC/*AudioManager.STREAM_MUSIC*/);
    if(pContext->mConfigPara.mbSetVideolayer)
    {
        pContext->mpPlayer->setDisplay(pContext->mVoLayer);
    }
    pContext->mpPlayer->setOutputPixelFormat(pContext->mConfigPara.mPicFormat);
    pContext->mpPlayer->enableScaleMode(true, pContext->mConfigPara.mVdecOutputMaxWidth, pContext->mConfigPara.mVdecOutputMaxHeight);
    pContext->mpPlayer->setRotation(pContext->mConfigPara.mRotation, pContext->mConfigPara.mbRotateUseG2d);
    pContext->mpPlayer->setVps(pContext->mConfigPara.mfVps);
    int nInputVbsSize = 0;
    alogd("vdec input vbs size:[%d]Bytes", nInputVbsSize);
    pContext->mpPlayer->setVdecInputBufferSize(nInputVbsSize);
    pContext->mpPlayer->prepare();
    pContext->mpPlayer->setVolume(pContext->mConfigPara.mAudioVolume, pContext->mConfigPara.mAudioVolume);
    pContext->mpPlayer->start();

    // Start keyboard thread for dynamic rotation if rotation debug is enabled
    if (pContext->mConfigPara.mRotationDebug)
    {
        alogd("rotation debug mode enabled, start keyboard thread");
        pContext->mKeyboardThreadRunning = TRUE;
        int ret = pthread_create(&pContext->mKeyboardThread, NULL, SampleVdecDynRotPlayerContext::KeyboardInputThread, pContext);
        if (ret != 0)
        {
            aloge("fatal error! pthread create fail[%d]", ret);
            pContext->mKeyboardThreadRunning = FALSE;
        }
    }

    float leftVolume = 0, rightVolume = 0;
    pContext->mpPlayer->getVolume(&leftVolume, &rightVolume);
    alogd("[0]get volume:left[%f], right[%f]", leftVolume, rightVolume);
    //test volume
//    int i;
//    for(i=0; i<5; i++)
//    {
//        leftVolume = rightVolume = 1.0;
//        pContext->mpPlayer->setVolume(leftVolume, rightVolume);
//        alogd("[1]set volume:left[%f], right[%f]", leftVolume, rightVolume);
//        pContext->mpPlayer->getVolume(&leftVolume, &rightVolume);
//        alogd("[1]get volume:left[%f], right[%f]", leftVolume, rightVolume);
//        sleep(10);
//        leftVolume = rightVolume = 0.1;
//        pContext->mpPlayer->setVolume(leftVolume, rightVolume);
//        alogd("[2]set volume:left[%f], right[%f]", leftVolume, rightVolume);
//        pContext->mpPlayer->getVolume(&leftVolume, &rightVolume);
//        alogd("[2]get volume:left[%f], right[%f]", leftVolume, rightVolume);
//        sleep(10);
//    }

    //test vps
    /*{
        sleep(10);

        float fVps;
        fVps = 0.75;
        alogd("vps[%f]", fVps);
        pContext->mpPlayer->setVps(fVps);
        sleep(10);

        fVps = 1;
        alogd("vps[%f]", fVps);
        pContext->mpPlayer->setVps(fVps);
        sleep(10);

        fVps = 1.25;
        alogd("vps[%f]", fVps);
        pContext->mpPlayer->setVps(fVps);
        sleep(10);

        fVps = 1.5;
        alogd("vps[%f]", fVps);
        pContext->mpPlayer->setVps(fVps);
        sleep(10);

        fVps = 2;
        alogd("vps[%f]", fVps);
        pContext->mpPlayer->setVps(fVps);
        sleep(10);

        fVps = 3;
        alogd("vps[%f]", fVps);
        pContext->mpPlayer->setVps(fVps);
        sleep(100);

        alogd("restore vps[%f]", pContext->mConfigPara.mfVps);
        pContext->mpPlayer->setVps(pContext->mConfigPara.mfVps);
    }*/
    //test pause and resume
    /*{
        sleep(5);

        alogd("pause");
        pContext->mpPlayer->pause();
        sleep(5);

        alogd("play again");
        pContext->mpPlayer->start();
        sleep(5);

        alogd("pause");
        pContext->mpPlayer->pause();
        sleep(5);

        alogd("play again");
        pContext->mpPlayer->start();
        sleep(5);

        alogd("pause");
        pContext->mpPlayer->pause();
        sleep(5);

        alogd("play again");
        pContext->mpPlayer->start();
        sleep(5);

        alogd("pause");
        pContext->mpPlayer->pause();
        sleep(5);

        alogd("play again");
        pContext->mpPlayer->start();
    }*/
    cdx_sem_down(&pContext->mSemExit);

    // Stop keyboard thread if running
    if (pContext->mKeyboardThreadRunning)
    {
        alogd("stop keyboard thread");
        pContext->mKeyboardThreadRunning = FALSE;
        pthread_join(pContext->mKeyboardThread, NULL);
    }
    
    //close player
    pContext->mpPlayer->stop();
    pContext->mpPlayer->reset();
    delete pContext->mpPlayer;
    pContext->mpPlayer = NULL;
    //close vo
    AW_MPI_VO_DisableVideoLayer(pContext->mVoLayer);
    pContext->mVoLayer = -1;
    //AW_MPI_VO_RemoveOutsideVideoLayer(pContext->mUILayer);
    AW_MPI_VO_Disable(pContext->mVoDev);
    pContext->mVoDev = -1;
    //exit mpp system
    AW_MPI_SYS_Exit(); 
    delete pContext;
    pContext = NULL;
    log_quit();
    cout<<"bye, sample_VdecDynRot_Player!"<<endl;
    return result;
}

