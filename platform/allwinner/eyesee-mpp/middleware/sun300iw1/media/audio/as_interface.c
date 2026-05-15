/******************************************************************************
  Copyright (C), 2017-2026, Allwinner Tech. Co., Ltd.
 ******************************************************************************
  File Name     : as_interface.c
  Version       : Initial Draft
  Author        : Allwinner PSW Team
  Created       : 2024/06/19
  Last Modified :
  Description   : mpi functions implement
  Function List :
  History       :
******************************************************************************/

#define LOG_NDEBUG 0
#define LOG_TAG "as_interface"
#include <utils/plat_log.h>
#include <SystemBase.h>
#include <math.h>
#include <as_interface.h>
#include <AudioSystem.h>

//static long gVolume;
static char aioDebugfsPath[256] = {0};
static unsigned int updateCnt = 0;

#define PERIOD_SIZE (1024)
#define PERIOD_COUNT (8)
#define UPDATE_AIO_DEBUGFS_INFO(update_flag, item_flag, item, type, buf, path)  \
    do {                                                                        \
        if (update_flag & item_flag) {                                          \
            update_flag &= ~item_flag;                                          \
            memset(buf, 0, sizeof(buf));                                        \
            sprintf(buf, "echo %x %d > %s\n", type, item, path);                \
            system(buf);                                                        \
        }                                                                       \
    } while(0)

enum {
    aiDEBit = 0,
    aiCCBit = 1,
    aiCTBit = 2,
    aiSRBit = 3,
    aiBWBit = 4,
    aiTCBit = 5,
    aiBMBit = 6,
    aiVOLBit = 7,

    aoDEBit = 8,
    aoCCBit = 9,
    aoCTBit = 10,
    aoSRBit = 11,
    aoBWBit = 12,
    aoTCBit = 13,
    aoBMBit = 14,
    aoVOLBit = 15,
    aoSoftVOLBit = 16,
};

// 0-none item need update; !0-some items need update.
static unsigned int aioDebugUpdataFlag = 0;
enum {
    aiDevEnableFlag = 1<<aiDEBit,     //ai dev updata falg
    aiChnCntFlag = 1<<aiCCBit,
    aiCardTypeFlag = 1<<aiCTBit,
    aiSampleRateFlag = 1<<aiSRBit,
    aiBitWidthFlag = 1<<aiBWBit,
    aiTrackCntFlag = 1<<aiTCBit,
    aibMuteFlag = 1<<aiBMBit,
    aiVolumeFlag = 1<<aiVOLBit,
    aoDevEnableFlag = 1<<aoDEBit,     //ao dev updata falg
    aoChnCntFlag = 1<<aoCCBit,
    aoCardTypeFlag = 1<<aoCTBit,
    aoSampleRateFlag = 1<<aoSRBit,
    aoBitWidthFlag = 1<<aoBWBit,
    aoTrackCntFlag = 1<<aoTCBit,
    aobMuteFlag = 1<<aoBMBit,
    aoVolumeFlag = 1<<aoVOLBit,
    aoSoftVolumeFlag = 1<<aoSoftVOLBit,
};

//
//These params about DevEnable, CardType, SampleRate, BitWidth,
//will be auto updated by alsa kernel.So we should not update it at here.
//
static int aiDevEnable;
static int aiChnCnt;
static int aiCardType;     //0-codec; 1-linein
static int aiSampleRate;
static int aiBitWidth;
static int aiTrackCnt;
static int aibMute;
static int aiVolume;

static int aoDevEnable;
static int aoChnCnt;
static int aoCardType;     //0-codec; 1-hdmi
static int aoSampleRate;
static int aoBitWidth;
static int aoTrackCnt;
static int aobMute;
static int aoVolume;
static int aoSoftVolume;
static int aoPALevel;   //0-low; 1-high

static int UpdateDebugfsInfo()
{
    //system("cat /proc/mounts | grep debugfs | awk '{print $2}'");
    // /proc/sys/debug/mpp/sunxi-aio
    if (aioDebugUpdataFlag)
    {
        if (updateCnt++ % 100 == 0)
        {
            FILE *stream;
            char *cmd = "cat /proc/mounts | grep debugfs | awk '{print $2}'";
            int nbytes;

            stream = popen(cmd, "r");
            if (stream == NULL)
                return -1;

            nbytes = fread(aioDebugfsPath, 1, sizeof(aioDebugfsPath), stream);
            if (feof(stream) && nbytes > 0) {

                for(; nbytes > 0; nbytes--) {
                    if ((aioDebugfsPath[nbytes - 1] == 0x0a) ||
                            (aioDebugfsPath[nbytes - 1] == 0x20))
                        aioDebugfsPath[nbytes - 1] = '\0';
                    else
                        break;
                }

                strncat(aioDebugfsPath, "/mpp/sunxi-aio", sizeof(aioDebugfsPath)- nbytes);
            }
            pclose(stream);
        }

        if (access(aioDebugfsPath, F_OK) != 0) {
            //alogv("sunxi-aio debugfs path not find!");
            return -1;
        }

        char buf[256] = {0};

        // format: echo X YZ > Path, here X must match code with aio.c in kernel
        // ai dev info
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiDevEnableFlag, aiDevEnable, aiDEBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiChnCntFlag, aiChnCnt, aiCCBit, buf, aioDebugfsPath);
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiCardTypeFlag, aiCardType, aiCTBit, buf, aioDebugfsPath);
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiSampleRateFlag, aiSampleRate, aiSRBit, buf, aioDebugfsPath);
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiBitWidthFlag, aiBitWidth, aiBWBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiTrackCntFlag, aiTrackCnt, aiTCBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aibMuteFlag, aibMute, aiBMBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aiVolumeFlag, aiVolume, aiVOLBit, buf, aioDebugfsPath);

        // ao dev info
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoDevEnableFlag, aoDevEnable, aoDEBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoChnCntFlag, aoChnCnt, aoCCBit, buf, aioDebugfsPath);
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoCardTypeFlag, aoCardType, aoCTBit, buf, aioDebugfsPath);
        //UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoSampleRateFlag, aoSampleRate, aoSRBit, buf, aioDebugfsPath);
       // UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoBitWidthFlag, aoBitWidth, aoBWBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoTrackCntFlag, aoTrackCnt, aoTCBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aobMuteFlag, aobMute, aoBMBit, buf, aioDebugfsPath);
        UPDATE_AIO_DEBUGFS_INFO(aioDebugUpdataFlag, aoVolumeFlag, aoVolume, aoVOLBit, buf, aioDebugfsPath);

        aioDebugUpdataFlag = 0;
/*
        // format: echo X YZ > Path, here X must match code with aio.c
        // ai dev info
        if (aioDebugUpdataFlag & aiDevEnableFlag)
        {
            aioDebugUpdataFlag &= ~aiDevEnableFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 0 %d > %s\n", aiDevEnable, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aiChnCntFlag)
        {
            aioDebugUpdataFlag &= ~aiChnCntFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 1 %d > %s\n", aiChnCnt, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aiCardTypeFlag)
        {
            aioDebugUpdataFlag &= ~aiCardTypeFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 2 %d > %s\n", aiCardType, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aiSampleRateFlag)
        {
            aioDebugUpdataFlag &= ~aiSampleRateFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 3 %d > %s\n", aiSampleRate, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aiBitWidthFlag)
        {
            aioDebugUpdataFlag &= ~aiBitWidthFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 4 %d > %s\n", aiBitWidth, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aiTrackCntFlag)
        {
            aioDebugUpdataFlag &= ~aiTrackCntFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 5 %d > %s\n", aiTrackCnt, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aibMuteFlag)
        {
            aioDebugUpdataFlag &= ~aibMuteFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 6 %d > %s\n", aibMute, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aiVolumeFlag)
        {
            aioDebugUpdataFlag &= ~aiVolumeFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 7 %d > %s\n", aiVolume, aioDebugfsPath);
            system(buf);
        }

        // ao dev info
        if (aioDebugUpdataFlag & aoDevEnableFlag)
        {
            aioDebugUpdataFlag &= ~aoDevEnableFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 8 %d > %s\n", aoDevEnable, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aoChnCntFlag)
        {
            aioDebugUpdataFlag &= ~aoChnCntFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo 9 %d > %s\n", aoChnCnt, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aoCardTypeFlag)
        {
            aioDebugUpdataFlag &= ~aoCardTypeFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo a %d > %s\n", aoCardType, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aoSampleRateFlag)
        {
            aioDebugUpdataFlag &= ~aoSampleRateFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo b %d > %s\n", aoSampleRate, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aoBitWidthFlag)
        {
            aioDebugUpdataFlag &= ~aoBitWidthFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo c %d > %s\n", aoBitWidth, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aoTrackCntFlag)
        {
            aioDebugUpdataFlag &= ~aoTrackCntFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo d %d > %s\n", aoTrackCnt, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aobMuteFlag)
        {
            aioDebugUpdataFlag &= ~aobMuteFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo e %d > %s\n", aibMute, aioDebugfsPath);
            system(buf);
        }
        if (aioDebugUpdataFlag & aoVolumeFlag)
        {
            aioDebugUpdataFlag &= ~aoVolumeFlag;
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "echo f %d > %s\n", aoVolume, aioDebugfsPath);
            system(buf);
        }
        aioDebugUpdataFlag = 0;
*/
    }

    return 0;
}

static int clearDebugfsInfoByHwDev(int pcmFlag)
{
    if (pcmFlag == 0)
    {
        aiDevEnable = 0;
        aiChnCnt = 0;
        aiCardType = 0;     //0-codec; 1-linein
        aiSampleRate = 0;
        aiBitWidth = 0;
        aiTrackCnt = 0;
        aibMute = 0;
        aiVolume = 0;
        aioDebugUpdataFlag |= 0xff;
    }
    else
    {
        aoDevEnable = 0;
        aoChnCnt = 0;
        aoCardType = 0;     //0-codec; 1-hdmi
        aoSampleRate = 0;
        aoBitWidth = 0;
        aoTrackCnt = 0;
        aobMute = 0;
        aoVolume = 0;
        aioDebugUpdataFlag |= 0xff00;
    }
    UpdateDebugfsInfo();

    return 0;
}

// pcmFlag: 0-cap update; 1-play update
void updateDebugfsByChnCnt(int pcmFlag, int cnt)
{
    if (pcmFlag == 0)
    {
        aiChnCnt = cnt;
        aioDebugUpdataFlag |= aiChnCntFlag;
    }
    else
    {
        aoChnCnt = cnt;
        aioDebugUpdataFlag |= aoChnCntFlag;
    }
}

int alsaSetPcmParams(PCM_CONFIG_S *pcmCfg)
{
    int pcmFlag = pcmCfg->pcm_flag;
    int ret;

    if (pcmFlag == 0) {
        ret = AudioRecordSetup(pcmCfg->ar, pcmCfg->sampleRate, pcmCfg->chnCnt, pcmCfg->bitsPerSample);
        if (ret != 0) {
            aloge("AudioRecordSetup failed\n");
            return -1;
        }
    } else if (pcmFlag == 1) {
        ret = AudioTrackSetup(pcmCfg->at, pcmCfg->sampleRate, pcmCfg->chnCnt, pcmCfg->bitsPerSample);
        if (ret != 0) {
            aloge("AudioTrackSetup failed\n");
            return -1;
        }
    } else {
        aloge("pcm flag %d is invaild\n", pcmCfg);
        return -1;
    }

    if(pcmCfg->chunkSize <= 0)
    {
        pcmCfg->chunkSize = PERIOD_SIZE;
    }

    pcmCfg->bitsPerFrame = pcmCfg->bitsPerSample * pcmCfg->chnCnt;
    pcmCfg->chunkBytes = pcmCfg->chunkSize * pcmCfg->bitsPerFrame / 8;

    alogd("----------------AS setting, pcm_stream(direction):%d, cardName:%s-%d----------------", pcmCfg->pcm_flag,
        pcmCfg->cardName, pcmCfg->snd_card_id);
    alogd(">>Channels:   %4d, BitWidth:  %4d,phsical_w:%4d, SampRate:   %4d", pcmCfg->chnCnt, pcmCfg->significantBitsPerSample,
        pcmCfg->bitsPerSample, pcmCfg->sampleRate);
    alogd(">>ChunkBytes: %4d, ChunkSize: %4d, BufferSize: %4d", pcmCfg->chunkBytes, (int)pcmCfg->chunkSize, (int)pcmCfg->bufferSize);

    return 0;
}

int alsaOpenPcm(PCM_CONFIG_S *pcmCfg, const char *card, int pcmFlag)
{
    int err;
    enum AUDIO_CONTROL_TYPE type = AUDIO_CONTROL_UNKNOWN;

    if ((pcmCfg->ar != NULL && pcmFlag == 0) || (pcmCfg->at != NULL && pcmFlag == 1)) {
        alogw("%s is opened already!", pcmFlag ? "audiotrack" : "audiorecord");
        return 0;
    }
    alogd("open pcm! card:[%s], pcmFlag:[%d](0-cap;1-play)", card, pcmFlag);

    // 0-cap; 1-play
    memset(pcmCfg->cardName, 0, sizeof(pcmCfg->cardName));
    if (strstr(card, "UAC1Gadget")) {
        if (pcmFlag == 0)
            strncpy(pcmCfg->cardName, "captureuac", sizeof(pcmCfg->cardName));
        else if (pcmFlag == 1)
            strncpy(pcmCfg->cardName, "playbackuac", sizeof(pcmCfg->cardName));
    }
    else
        strncpy(pcmCfg->cardName, card, sizeof(pcmCfg->cardName));

    if (pcmFlag == 0) {
        pcmCfg->ar = AudioRecordCreateWithNoSnoop(pcmCfg->cardName);
        if (!pcmCfg->ar) {
            aloge("ar create failed\n");
            return -1;
        }
        if (!strcmp(pcmCfg->cardName, "capture")) {
            type = AUDIO_CONTROL_NORMAL;
        } else if (!strcmp(pcmCfg->cardName, "multicard")) {
            type = AUDIO_CONTROL_AEC;
        } else
            type = AUDIO_CONTROL_UNKNOWN;
        AudioRecordMixControl(pcmCfg->ar, &type, sizeof(type));
    } else if (pcmFlag == 1) {
        if (!strcmp(pcmCfg->cardName, "playback")) {
            pcmCfg->at = AudioTrackCreate(pcmCfg->cardName);
            if (!pcmCfg->at) {
                aloge("at create failed\n");
                return -1;
            }
            AudioTrackTbufCtrl(pcmCfg->at, 0);
        }
        else if (!strcmp(pcmCfg->cardName, "playback1")) {
            pcmCfg->at = AudioTrackCreateWithStreamNoMix(pcmCfg->cardName, AUDIO_STREAM_SYSTEM);
            if (!pcmCfg->at) {
                aloge("at create failed\n");
                return -1;
            }
            type = AUDIO_CONTROL_AEC;
            AudioTrackMixControl(pcmCfg->at, &type, sizeof(type));
        }
        else if (!strcmp(pcmCfg->cardName, "playbackuac")) {
            pcmCfg->at = AudioTrackCreateWithStreamNoMix(pcmCfg->cardName, AUDIO_STREAM_SYSTEM);
            if (!pcmCfg->at) {
                aloge("at create failed\n");
                return -1;
            }
        }
        else {
            aloge("mixer name:%s is unknow", pcmCfg->cardName);
            return -1;
        }
    } else {
        aloge("pcm flag %d is invaild\n", pcmCfg);
        return -1;
    }

    pcmCfg->pcm_flag = pcmFlag;


    if(0 == pcmCfg->snd_card_id)
    {
        if (pcmCfg->snd_card_id == 0) {
            aiDevEnable = 1;
            aiCardType = 0;
            aiSampleRate = pcmCfg->sampleRate;
            aiBitWidth = pcmCfg->bitsPerSample;
            aiTrackCnt = pcmCfg->chnCnt;
            aioDebugUpdataFlag |= aiDevEnableFlag | aiCardTypeFlag | aiSampleRateFlag | aiBitWidthFlag | aiTrackCntFlag | aiVolumeFlag | aibMuteFlag;
        } else if (pcmCfg->snd_card_id == 1) {
            aoDevEnable = 1;
            aoCardType = strncmp(card, "default", 7)==0?0:1;
            aoSampleRate = pcmCfg->sampleRate;
            aoBitWidth = pcmCfg->bitsPerSample;
            aoTrackCnt= pcmCfg->chnCnt;
            aioDebugUpdataFlag |= aoDevEnableFlag | aoCardTypeFlag | aoSampleRateFlag | aoBitWidthFlag | aoTrackCntFlag | aoVolumeFlag | aobMuteFlag;
        }
    }

    return 0;
}

void alsaClosePcm(PCM_CONFIG_S *pcmCfg, int pcmFlag)
{
    //alogd("close pcm");
    clearDebugfsInfoByHwDev(pcmFlag);

    if ((pcmCfg->ar == NULL && pcmFlag == 0) || (pcmCfg->at == NULL && pcmFlag == 1)) {
        aloge("PCM is not open yet!");
        return;
    }

    if (pcmFlag != pcmCfg->pcm_flag) {
        aloge("PCM flag %d is not equal to open flag %d!", pcmFlag, pcmCfg->pcm_flag);
        return;
    }

    if (pcmFlag == 0) {
        AudioRecordStop(pcmCfg->ar);
        AudioRecordDestroy(pcmCfg->ar);
        pcmCfg->ar = NULL;
    }
    else if (pcmFlag == 1) {
        AudioTrackStop(pcmCfg->at);
        AudioTrackDestroy(pcmCfg->at);
        pcmCfg->at = NULL;
    }
}

void alsaPreparePcm(PCM_CONFIG_S *pcmCfg)
{
    int pcmFlag = pcmCfg->pcm_flag;
    int ret;

    alogd("prepare pcm:%s", pcmCfg->cardName);

    if ((pcmCfg->ar == NULL && pcmFlag == 0) || (pcmCfg->at == NULL && pcmFlag == 1)) {
        aloge("PCM is not open yet!");
        return;
    }

    if (pcmFlag == 0) {
        ret = AudioRecordStart(pcmCfg->ar);
        if (ret != 0) {
            aloge("AudioRecordStart failed\n");
            return;
        }
    } else if (pcmFlag == 1) {
        ret = AudioTrackStart(pcmCfg->at);
        if (ret != 0) {
            aloge("AudioTrackStart failed\n");
            return;
        }
    } else {
        aloge("pcm flag %d is invaild\n", pcmCfg);
        return;
    }

}


/**
  read pcm data from snd_pcm_t.

  @param rcount
    want to read alsaFrame number
  @return
    actually read alsaFrame number
*/
ssize_t alsaReadPcm(PCM_CONFIG_S *pcmCfg, void *data, size_t rcount)
{
    ssize_t ret = 0;
    ssize_t result = 0;
    int err = 0;
    ssize_t total_size = rcount * pcmCfg->bitsPerFrame / 8;

//    if (rcount != pcmCfg->chunkSize)
//        rcount = pcmCfg->chunkSize;

    if (pcmCfg == NULL || data == NULL || pcmCfg->ar == NULL || pcmCfg->pcm_flag != 0) {
        aloge("invalid input parameter(pcmCfg=%p, data=%p, ar=%p, flag=%d)!", pcmCfg, data, pcmCfg->ar, pcmCfg->pcm_flag);
        return -1;
    }

    while (total_size > 0) {
        /* if(0 == pcmCfg->snd_card_id) // bug fixing,consume too much time to excute shell command,when debugfs is not mounted.
        {
            UpdateDebugfsInfo();
        } */

        ret = AudioRecordRead(pcmCfg->ar, data, total_size);
        if (ret != total_size) {
            printf("read_size(%d) != frames_bytes_loop(%d)\n", ret, total_size);
            break;
        }

        if (ret > 0) {
            result += ret;
            total_size -= ret;
            data += ret;
        }
    }

    return result > 0 ? result / (pcmCfg->bitsPerFrame / 8) : ret;
}

ssize_t alsaWritePcm(PCM_CONFIG_S *pcmCfg, void *data, size_t wcount)
{
    ssize_t ret = 0;
    ssize_t result = 0;
    int err = 0;
    ssize_t total_size = wcount * pcmCfg->bitsPerFrame / 8;

    if (pcmCfg == NULL || data == NULL || pcmCfg->at == NULL || pcmCfg->pcm_flag != 1) {
        aloge("invalid input parameter(pcmCfg=%p, data=%p, ar=%p, flag=%d)!", pcmCfg, data, pcmCfg->at, pcmCfg->pcm_flag);
        return -1;
    }
#if 0
    if (snd_pcm_state(pcmCfg->handle) == SND_PCM_STATE_SUSPENDED) {
         while ((err = snd_pcm_resume(pcmCfg->handle)) == -EAGAIN) {
             aloge("snd_pcm_resume again!");
             sleep(1);
        }
        switch(snd_pcm_state(pcmCfg->handle))
        {
            case SND_PCM_STATE_XRUN:
            {
                snd_pcm_drop(pcmCfg->handle);
                break;
            }
            case SND_PCM_STATE_SETUP:
                break;
            default:
            {
                alogw("pcm_lib_state:%s",snd_pcm_state_name(snd_pcm_state(pcmCfg->handle)));
                snd_pcm_prepare(pcmCfg->handle);
                break;
            }
        }
        alsaSetPcmParams(pcmCfg);
    }
#endif

    while (total_size > 0) {
//        if(0 == pcmCfg->snd_card_id)
//        {
//            UpdateDebugfsInfo();
//        }

        ret = AudioTrackWrite(pcmCfg->at, data, total_size);
        if (ret > 0 && ret != total_size) {
            printf("write_size(%d) != frames_bytes_loop(%d)\n", ret, total_size);
            break;
        }

        if (ret < 0) {
            aloge("write error! ret:%d", ret);
            //0-cap; 1-play
            alsaClosePcm(pcmCfg, 1);
            //FIXME: reopen
            aloge("cardName:[%s], pcmFlag:[play]", pcmCfg->cardName);
            ret = alsaOpenPcm(pcmCfg, pcmCfg->cardName, 1);
            if (ret < 0) {
                aloge("alsaOpenPcm failed!");
                return ret;
            }
            ret = alsaSetPcmParams(pcmCfg);
            if (ret < 0) {
                aloge("alsa SetPcmParams failed!");
                return ret;
            }
            if (pcmCfg->at != NULL) {
                alsaPreparePcm(pcmCfg);
            }
            alogd("set pcm prepare finished!");
            return ret;
        }

        if (ret > 0) {
            result += ret;
            total_size -= ret;
            data += ret;
        }
    }

    return result > 0 ? result / (pcmCfg->bitsPerFrame / 8) : ret;
}

int alsaDrainPcm(PCM_CONFIG_S *pcmCfg)
{
    int pcmFlag = pcmCfg->pcm_flag;
    int ret = 0;

    if ((pcmCfg->ar == NULL && pcmFlag == 0) || (pcmCfg->at == NULL && pcmFlag == 1)) {
        aloge("PCM is not open yet!");
        return -1;
    }

    if (pcmFlag == 0) {
        ret = AudioRecordStop(pcmCfg->ar);
        if (ret != 0) {
            aloge("AudioRecordStop failed\n");
            return -1;
        }
    } else if (pcmFlag == 1) {
        ret = AudioTrackStop(pcmCfg->at);
        if (ret != 0) {
            aloge("AudioTrackStop failed\n");
            return -1;
        }
    } else {
        aloge("pcm flag %d is invaild\n", pcmCfg);
        return -1;
    }

    return ret;
}

static int alsaMixerGetVal(struct mixer_ctl *ctl, enum mixer_ctl_type type, int *val)
{
    int i;
    int ret = 0;
    unsigned int num_ctl_values = 0;

    if (type != MIXER_CTL_TYPE_BOOL && type != MIXER_CTL_TYPE_INT && type != MIXER_CTL_TYPE_ENUM) {
        aloge("It's not support type %d", type);
        return -1;
    }

    num_ctl_values = mixer_ctl_get_num_values(ctl);

    for (i = 0; i < num_ctl_values; i++) {
        ret = mixer_ctl_get_value(ctl, i);
        if (ret < 0) {
            aloge("Error: invalid value for index %u\n", i);
            return ret;
        }
    }

    *val = ret;
    return 0;
}

static int alsaMixerSetVal(struct mixer_ctl *ctl, enum mixer_ctl_type type, int val)
{
    int i;
    unsigned int num_ctl_values = 0;

    if (type != MIXER_CTL_TYPE_BOOL && type != MIXER_CTL_TYPE_INT && type != MIXER_CTL_TYPE_ENUM) {
        aloge("It's not support type %d", type);
        return -1;
    }

    num_ctl_values = mixer_ctl_get_num_values(ctl);

    for (i = 0; i < num_ctl_values; i++) {
        if (mixer_ctl_set_value(ctl, i, val)) {
            aloge("Error: invalid value for index %u\n", i);
            return -1;
        }
    }
	return 0;

}

int alsaOpenMixer(AIO_MIXER_S *mixer, const char *card)
{
    int err = 0;
    unsigned int card_num = 0;
    unsigned int i = 0;
    unsigned int num_ctls, num_values;
    const char *name;
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;

    if (mixer->handle != NULL) {
        return 0;
    }

    if (strstr(card, "0") || strstr(card, "audiocodec")) {
        card_num = 0;
    }
    else if  (strstr(card, "1") || strstr(card, "sndi2s0")) {
        card_num = 1;
    }
    else {
        aloge("mixer name:%s is unknow",card);
    }

    alogd("open mixer:%s num %u",card, card_num);

    mixer->handle = mixer_open(card_num);
    if (!mixer->handle) {
        aloge("Failed to open mixer\n");
        return -1;
    }

    num_ctls = mixer_get_num_ctls(mixer->handle);

    for (i = 0; i < num_ctls; i++)
    {
        ctl = mixer_get_ctl(mixer->handle, i);
        // open lineout and mic switch
        name = mixer_ctl_get_name(ctl);
        type = mixer_ctl_get_type(ctl);
        alogv("alsa_elem:%s type %u, num_values %u",name, type);

        if ( !strcmp(name, AUDIO_ADC_MIC1_SWITCH) )
        {
            alsaMixerSetVal(ctl, type, 1);
        }
        else if ( !strcmp(name, AUDIO_ADC_MIC2_SWITCH) )
        {
            alsaMixerSetVal(ctl, type, 0);  // disable mic2 by default
        }
        else if(!strcmp(name, AUDIO_LINEIN_SWITCH))
        {
            alsaMixerSetVal(ctl, type, 0);
        }
        else if (!strcmp(name, AUDIO_LINEOUT_VOL))
        {
            // lineout volume. 0x1f~0x02 : 0dB~-43.5dB, 1.5dB/step. 27 : -6dB.
            // user had better not change this ctrls, nor will cause wave distort!
            long vol_val = 27;
            alsaMixerSetVal(ctl, type, vol_val);
            alogd("set playback vol_val to value: %ld", vol_val);
            aoVolume = 100*vol_val/AUDIO_VOLUME_MAX;
            if (aiDevEnable) {
                aioDebugUpdataFlag |= aoVolumeFlag;
            }
        }
        else if (!strcmp(name, AUDIO_LINEOUT_SWITCH))
        {
            alsaMixerSetVal(ctl, type, 1);
        }
        else if (!strcmp(name, AUDIO_LINEOUT_MUX))
        {
            alsaMixerSetVal(ctl, type, 0);    // increase play volume when amplifier differential input 0:diff 1 single
        }
        else if(!strcmp(name, AUDIO_PA_SWITCH)){
            alsaMixerSetVal(ctl, type, 1);
            aoPALevel = 0;
        }
    }

    if (card_num == 0) {
        /* set playback softvol */
        int stype = AUDIO_STREAM_SYSTEM;
        int volume_mode = 0;
        uint32_t volume_value = 0;

        // AW_MPI_AO_SetSoftVolume() scope is :[-52, 50].
        // lineout soft volume. [0,255] : -26dB~25dB, we set 130. (25-(-26))/255 = 0.2dB
        int vol_val = 130;
        volume_value = (uint32_t)(vol_val | vol_val << 16);
        volume_mode = 1;
        err = softvol_control_with_streamtype(stype, &volume_value, volume_mode);
        if (err != 0) {
            aloge("softvol(t:%d, m:%d), control failed:%d\n", stype, volume_mode, err);
        }
        aoSoftVolume = (AUDIO_SOFT_VOLUME_MPP_SCOPE_MAX-AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN)*(vol_val-AUDIO_SOFT_VOLUME_MIN)
            /(AUDIO_SOFT_VOLUME_MAX-AUDIO_SOFT_VOLUME_MIN) + AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN;
        alogd("set playback soft_vol val to value: %ld, mppValue:%d", vol_val, aoSoftVolume);
        if (aiDevEnable)
        {
            aioDebugUpdataFlag |= aoSoftVolumeFlag;
        }
    }
    return err;

ERROR:
    mixer_close(mixer->handle);
    mixer->handle = NULL;
    return err;
}

void alsaCloseMixer(AIO_MIXER_S *mixer)
{
    if (mixer->handle == NULL) {
        return;
    }
    alogd("close mixer[%p].card_id:%d", mixer, mixer->snd_card_id);

    mixer_close(mixer->handle);
    mixer->handle = NULL;
}

int alsaMixerSetMicXEnable(AIO_MIXER_S *mixer, int nMicId, int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    char strMicXSwitch[32] = {'\0'};
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    sprintf(strMicXSwitch, "MIC%d", nMicId); //query 'MIC1 Switch' get 'MIC1' here.
    ctl = mixer_get_ctl_by_name(mixer->handle, strMicXSwitch);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", strMicXSwitch);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);

    return err;
}

int alsaMixerSetLineInEnable(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_LINEIN_SWITCH);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_LINEIN_SWITCH);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);

    return err;
}

int alsaMixerSetCapPlaySyncMode(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_CAP_PLAY_SYNC_MODE);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_CAP_PLAY_SYNC_MODE);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

/* to set drc function of dac */
int alsaMixerSetAudioCodecDacDrc(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_DACDRC_EN);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_DACDRC_EN);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

/* to set drc function of adc */
int alsaMixerSetAudioCodecAdcDrc(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_ADCDRC_EN);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_ADCDRC_EN);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

/* to set hpf function of dac */
int alsaMixerSetAudioCodecDacHpf(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_DACHPF_EN);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_DACHPF_EN);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

/* to set hpf function of adc */
int alsaMixerSetAudioCodecAdcHpf(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_ADCHPF_EN);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_ADCHPF_EN);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

int alsaMixerSetAudioCodecHubMode(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_CODEC_HUB_MODE);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_CODEC_HUB_MODE);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

int alsaMixerSetDAudio0HubMode(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, DAUDIo0_HUB_MODE);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", DAUDIo0_HUB_MODE);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

int alsaMixerSetDAudio0LoopBackEn(AIO_MIXER_S *mixer,  int value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, DAUDIo0_LOOPBACK_EN);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", DAUDIo0_LOOPBACK_EN);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    alsaMixerSetVal(ctl, type, value);
    return err;
}

int alsaMixerSetVolume(AIO_MIXER_S *mixer, int playFlag, long value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;
    char *name[2] = { NULL };
    long realVol = 0;
    unsigned int i = 0;

    if (mixer->handle == NULL) {
        return -1;
    }
    if (value < 0 || value > 100) {
        aloge("want to setAIOVol[0,100], playFlag[%d], but usr value=%ld is invalid!", playFlag, value);
        return -1;
    }

    if (playFlag) {
        name[0] = AUDIO_LINEOUT_VOL;
    } else if (!playFlag) {
        name[0] = AUDIO_MIC1_MAIN_GAIN;
        name[1] = AUDIO_MIC2_MAIN_GAIN;
    }

    for (i = 0; i < 2; i++) {
        if (name[i] == NULL)
            continue;
        ctl = mixer_get_ctl_by_name(mixer->handle, name[i]);
        if (!ctl) {
            aloge("Invalid mixer control %s\n", name[i]);
            return -1;
        }

        type = mixer_ctl_get_type(ctl);
        realVol = value * AUDIO_VOLUME_MAX/100;

        err = alsaMixerSetVal(ctl, type, realVol);
        if (err != 0) {
            aloge("alsaMixer %s setVal err %d \n", name, err);
            continue;
        }
        alogd("snd_card:%d, elem_name:%s, setVolume:%d", mixer->snd_card_id, name[i], realVol);
    }

    if (!err && playFlag) {
        aoVolume = value;
        if (aoDevEnable) {
            aioDebugUpdataFlag |= aoVolumeFlag;
        }
    }
    return err;
}

int alsaMixerGetVolume(AIO_MIXER_S *mixer, int playFlag, long *value)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;
    char *name = NULL;
    int realVal = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    if (playFlag) {
        name = AUDIO_LINEOUT_VOL;
    } else if (!playFlag) {
        name = AUDIO_MIC1_MAIN_GAIN;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, name);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", name);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    err = alsaMixerGetVal(ctl, type, &realVal);
    if (err != 0) {
        aloge("alsaMixer %s GetVal err %d \n", name, err);
        return -1;
    }

    *value = realVal * 100 / AUDIO_VOLUME_MAX;

    if (playFlag) {
        aoVolume = *value;
        if (aoDevEnable) {
            aioDebugUpdataFlag |= aoVolumeFlag;
        }
    }

    alogd("snd_card:%d, elem_name:%s, setVolume:%d", mixer->snd_card_id, name, *value);

    return err;
}

int alsaMixerSetSoftVolume(AIO_MIXER_S *mixer, int playFlag, long value)
{
    int err = 0;

    if (mixer->handle == NULL)
    {
        aloge("fatal error! mixer handle is NULL");
        return -1;
    }
    if(!playFlag)
    {
        aloge("fatal error! softVolume do not support capture");
        return -1;
    }
    if (value < AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN || value > AUDIO_SOFT_VOLUME_MPP_SCOPE_MAX)
    {
        aloge("want to setAIOSoftVol[%d,%d], playFlag[%d], but usr value=%ld is invalid!",
            AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN, AUDIO_SOFT_VOLUME_MPP_SCOPE_MAX, playFlag, value);
        return -1;
    }

    int stype = AUDIO_STREAM_SYSTEM;
    int volume_mode = 0;
    uint32_t volume_value = 0;

    // AW_MPI_AO_SetSoftVolume() scope is :[-52, 50].
    // lineout soft volume. [0,255] : -26dB~25dB, we set 130. (25-(-26))/255 = 0.2dB
    int nSoftVolValue = value;
    double Vol = (double)(nSoftVolValue-AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN)/(AUDIO_SOFT_VOLUME_MPP_SCOPE_MAX-AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN)
        *(AUDIO_SOFT_VOLUME_MAX-AUDIO_SOFT_VOLUME_MIN) + AUDIO_SOFT_VOLUME_MIN;
    int realVol = floor(Vol);

    volume_value = (uint32_t)(realVol | realVol << 16);
    volume_mode = 1;
    err = softvol_control_with_streamtype(stype, &volume_value, volume_mode);
    if (err != 0) {
        aloge("softvol(t:%d, m:%d), val:%u, control failed:%d\n", stype, volume_mode, volume_value, err);
        return err;
    }

    alogd("playback setSoftVolume:%ld(%lf-%ld), err:%d", realVol, Vol, value, err);
    aoSoftVolume = value;
    if (aoDevEnable) {
        aioDebugUpdataFlag |= aoSoftVolumeFlag;
    }

    return err;
}

int alsaMixerGetSoftVolume(AIO_MIXER_S *mixer, int playFlag, long *value)
{
    int err = 0;
    long realVal = 0;

    if (mixer->handle == NULL)
    {
        aloge("fatal error! mixer handle is NULL");
        return -1;
    }
    if(!playFlag)
    {
        aloge("fatal error! softVolume do not support capture");
        return -1;
    }

    int stype = AUDIO_STREAM_SYSTEM;
    int volume_mode = 0;
    uint32_t volume_value = 0;

    volume_mode = 0;
    err = softvol_control_with_streamtype(stype, &volume_value, volume_mode);
    if (err != 0) {
        aloge("softvol(t:%d, m:%d), control failed:%d\n", stype, volume_mode, err);
        return err;
    }

    realVal = volume_value & 0xffff;

    int nSoftVolValue = (AUDIO_SOFT_VOLUME_MPP_SCOPE_MAX-AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN)*(realVal-AUDIO_SOFT_VOLUME_MIN)
        /(AUDIO_SOFT_VOLUME_MAX-AUDIO_SOFT_VOLUME_MIN) + AUDIO_SOFT_VOLUME_MPP_SCOPE_MIN;
    *value = nSoftVolValue;
    alogd("playback getSoftVolume:%ld(%ld), err:%d", realVal, *value, err);
    aoSoftVolume = *value;
    if (aoDevEnable)
    {
        aioDebugUpdataFlag |= aoSoftVolumeFlag;
    }

    return err;
}

int alsaMixerSetMute(AIO_MIXER_S *mixer, int playFlag, int bEnable)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;
    int val = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_PA_SWITCH);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_PA_SWITCH);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);
    if (bEnable) {
        val = 0;
    } else {
        val = 1;
    }

    err = alsaMixerSetVal(ctl, type, val);
    if (err != 0) {
        aloge("alsaMixer %s setVal err %d \n", AUDIO_PA_SWITCH, err);
        return -1;
    }

    aobMute = bEnable;
    if (aoDevEnable) {
        aioDebugUpdataFlag |= aobMuteFlag;
    }
    return err;
}

int alsaMixerGetMute(AIO_MIXER_S *mixer, int playFlag, int *pVolVal)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL) {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_PA_SWITCH);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_PA_SWITCH);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    err = alsaMixerGetVal(ctl, type, pVolVal);
    if (err != 0) {
        aloge("alsaMixer %s GetVal err %d \n", AUDIO_PA_SWITCH, err);
        return -1;
    }

    aobMute = (*pVolVal==0?1:0);
    if (aoDevEnable) {
        aioDebugUpdataFlag |= aobMuteFlag;
    }
    return err;
}

int alsaMixerSetPlayBackPA(AIO_MIXER_S *mixer, int bHighLevel)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL)
    {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_PA_SWITCH);
    if (!ctl) {
        aloge("fatal error! playback switch control %s is not present\n", AUDIO_PA_SWITCH);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    bHighLevel = bHighLevel?1:0;

    err = alsaMixerSetVal(ctl, type, bHighLevel);
    if (err != 0) {
        aloge("alsaMixer %s setVal err %d \n", AUDIO_PA_SWITCH, err);
        return -1;
    }

    return err;
}

int alsaMixerGetPlayBackPA(AIO_MIXER_S *mixer, int *pbHighLevel)
{
    struct mixer_ctl *ctl;
    enum mixer_ctl_type type;
    int err = 0;

    if (mixer->handle == NULL)
    {
        return -1;
    }

    ctl = mixer_get_ctl_by_name(mixer->handle, AUDIO_PA_SWITCH);
    if (!ctl) {
        aloge("Invalid mixer control %s\n", AUDIO_PA_SWITCH);
        return -1;
    }

    type = mixer_ctl_get_type(ctl);

    err = alsaMixerGetVal(ctl, type, pbHighLevel);
    if (err != 0) {
        aloge("alsaMixer %s GetVal err %d \n", AUDIO_PA_SWITCH, err);
        return -1;
    }
    return err;
}

