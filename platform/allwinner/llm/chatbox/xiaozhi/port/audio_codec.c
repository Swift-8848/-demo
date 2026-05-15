/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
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

#include "audio_codec.h"

#include <ClockCompPortIndex.h>
#include <cdx_list.h>
#include <errno.h>
#include <fcntl.h>
#include <mm_comm_aenc.h>
#include <mm_comm_aio.h>
#include <mm_common.h>
#include <mpi_adec.h>
#include <mpi_aenc.h>
#include <mpi_ai.h>
#include <mpi_ao.h>
#include <mpi_clock.h>
#include <mpi_sys.h>
#include <plat_type.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include "log.h"

/* Audio configuration constants */
#define DEFAULT_FRAME_COUNT 6       // Number of pre-allocated audio frames
#define DEFAULT_FRAME_SIZE_MS 60    // frame size (standard for VoIP)
#define MAX_RETRY_COUNT 3           // Max retries for hardware operations
#define THREAD_JOIN_TIMEOUT_MS 100  // Thread termination timeout

/**
 * @struct ChatboxAudioFrameNode
 * @brief Audio frame container with linked list support
 */
typedef struct ChatboxAudioFrameNode {
    AUDIO_FRAME_S mAFrame;  // Actual audio frame data
    int frame_size;
    struct list_head mList;  // Linked list pointers
} ChatboxAudioFrameNode;

/**
 * @struct ChatboxAudioFrameManager
 * @brief Manages audio frame allocation and recycling
 */
typedef struct ChatboxAudioFrameManager {
    struct list_head mIdleList;   // List of available frames
    struct list_head mUsingList;  // List of in-use frames
    int mNodeCnt;                 // Total frame count
    pthread_mutex_t mLock;        // Thread synchronization

    /* Frame management interface */
    AUDIO_FRAME_S *(*PrefetchFirstIdleFrame)(void *pThiz);
    int (*UseFrame)(void *pThiz, AUDIO_FRAME_S *pFrame);
    int (*ReleaseFrame)(void *pThiz, unsigned int nFrameId);
} ChatboxAudioFrameManager;

struct audio_codec {
    /* Playback Configuration */
    int _play_sample;    // Sample rate (e.g., 16000)
    int _play_channel;   // Channel count (1=mono, 2=stereo)
    int _play_bitwidth;  // Bit width (16/24/32 bits)

    /* Recording Configuration */
    int _record_sample;    // Sample rate
    int _record_channel;   // Channel count
    int _record_bitwidth;  // Bit width

    MPP_SYS_CONF_S mSysConf;

    /* Audio Output (Playback) Components */
    AUDIO_DEV mAoDev;                // AO device ID
    AO_CHN mAoChn;                   // AO channel ID
    AIO_ATTR_S mAoAttr;              // AO attributes
    CLOCK_CHN mAoClkChn;             // Clock channel
    CLOCK_CHN_ATTR_S mClockChnAttr;  // Clock attributes

    /* Audio Input (Recording) Components */
    AUDIO_DEV mAiDev;       // AI device ID
    AI_CHN mAiChn;          // AI channel ID
    AIO_ATTR_S mAiAttr;     // AI attributes
    pthread_t mThdId;       // Capture thread ID
    BOOL mOverFlag;         // Thread control flag
    pthread_mutex_t mutex;  // Thread safety lock

    /* Frame Management */
    ChatboxAudioFrameManager mFrameManager;

    /* Record Callback Function */
    int (*_record_cb)(uint8_t *data, int size, int is_vad);
};

/* Static function declarations */
static ERRORTYPE CreateAoChannel(struct audio_codec *pContext);
static ERRORTYPE CreateAoClockChannel(struct audio_codec *pContext);
static ERRORTYPE CreateAiChannel(struct audio_codec *pContext);
static void destroyAoChannel(struct audio_codec *pContext);
static void destroyAiChannel(struct audio_codec *pContext);
static void destroyClockChannel(struct audio_codec *pContext);
static void *ChatboxAudioCaptureThread(void *data);

static struct audio_codec *audio_handler = NULL;

/**
 * @brief Gets the first available idle frame (thread-safe)
 */
static AUDIO_FRAME_S *ChatboxAudioFrameManager_PrefetchFirstIdleFrame(void *pThiz)
{
    if (!pThiz) {
        CHATBOX_ERROR("Invalid frame manager handle\n");
        return NULL;
    }

    ChatboxAudioFrameManager *pFrameManager = (ChatboxAudioFrameManager *)pThiz;
    AUDIO_FRAME_S *pFrameInfo = NULL;

    pthread_mutex_lock(&pFrameManager->mLock);
    if (!list_empty(&pFrameManager->mIdleList)) {
        ChatboxAudioFrameNode *pFirstNode =
            list_first_entry(&pFrameManager->mIdleList, ChatboxAudioFrameNode, mList);
        pFrameInfo = &pFirstNode->mAFrame;
    }
    pthread_mutex_unlock(&pFrameManager->mLock);

    return pFrameInfo;
}

/**
 * @brief Moves a frame from idle to using list (thread-safe)
 */
static int ChatboxAudioFrameManager_UseFrame(void *pThiz, AUDIO_FRAME_S *pFrame)
{
    if (!pThiz || !pFrame) {
        CHATBOX_ERROR("Invalid parameters\n");
        return -1;
    }

    ChatboxAudioFrameManager *pFrameManager = (ChatboxAudioFrameManager *)pThiz;
    int ret = -1;

    pthread_mutex_lock(&pFrameManager->mLock);
    ChatboxAudioFrameNode *pFirstNode =
        list_first_entry_or_null(&pFrameManager->mIdleList, ChatboxAudioFrameNode, mList);

    if (pFirstNode && &pFirstNode->mAFrame == pFrame) {
        list_move_tail(&pFirstNode->mList, &pFrameManager->mUsingList);
        ret = 0;
    }
    pthread_mutex_unlock(&pFrameManager->mLock);

    return ret;
}

/**
 * @brief Releases a frame back to idle list (thread-safe)
 */
static int ChatboxAudioFrameManager_ReleaseFrame(void *pThiz, unsigned int nFrameId)
{
    if (!pThiz) {
        CHATBOX_ERROR("Invalid frame manager handle\n");
        return -1;
    }

    ChatboxAudioFrameManager *pFrameManager = (ChatboxAudioFrameManager *)pThiz;
    int ret = -1;

    pthread_mutex_lock(&pFrameManager->mLock);
    ChatboxAudioFrameNode *pEntry, *pTmp;
    list_for_each_entry_safe(pEntry, pTmp, &pFrameManager->mUsingList, mList)
    {
        if (pEntry->mAFrame.mId == nFrameId) {
            pEntry->mAFrame.mLen = pEntry->frame_size;
            list_move_tail(&pEntry->mList, &pFrameManager->mIdleList);
            ret = 0;
            break;
        }
    }
    pthread_mutex_unlock(&pFrameManager->mLock);

    return ret;
}

/**
 * @brief Initializes frame manager with pre-allocated audio frames
 */
static int InitChatboxAudioFrameManager(ChatboxAudioFrameManager *pFrameManager, int nFrameNum,
                                        int sample_rate, int channels, int bitwidth)
{
    if (!pFrameManager || nFrameNum <= 0) {
        CHATBOX_ERROR("Invalid parameters\n");
        return -1;
    }

    CHATBOX_DEBUG("Initializing frame manager with %d frames\n", nFrameNum);
    memset(pFrameManager, 0, sizeof(ChatboxAudioFrameManager));

    /* Initialize thread synchronization */
    if (pthread_mutex_init(&pFrameManager->mLock, NULL) != 0) {
        CHATBOX_ERROR("Mutex init failed: %s\n", strerror(errno));
        return -1;
    }

    INIT_LIST_HEAD(&pFrameManager->mIdleList);
    INIT_LIST_HEAD(&pFrameManager->mUsingList);

    /* Pre-allocate audio frames */
    for (int i = 0; i < nFrameNum; i++) {
        ChatboxAudioFrameNode *pNode = calloc(1, sizeof(ChatboxAudioFrameNode));
        if (!pNode) {
            CHATBOX_ERROR("Frame node allocation failed\n");
            continue;
        }

        /* Calculate buffer size of audio */
        pNode->frame_size =
            (sample_rate / 1000) * DEFAULT_FRAME_SIZE_MS * (bitwidth / 8) * channels;

        /* Initialize frame properties */
        pNode->mAFrame.mId = i;
        pNode->mAFrame.mBitwidth = (AUDIO_BIT_WIDTH_E)(bitwidth / 8 - 1);
        pNode->mAFrame.mSamplerate = sample_rate;
        pNode->mAFrame.mSoundmode =
            (channels == 1) ? AUDIO_SOUND_MODE_MONO : AUDIO_SOUND_MODE_STEREO;
        pNode->mAFrame.mLen = pNode->frame_size;

        /* Allocate frame buffer */
        pNode->mAFrame.mpAddr = malloc(pNode->mAFrame.mLen);
        if (!pNode->mAFrame.mpAddr) {
            CHATBOX_ERROR("Frame buffer allocation failed\n");
            free(pNode);
            continue;
        }

        /* Add to idle list */
        pthread_mutex_lock(&pFrameManager->mLock);
        list_add_tail(&pNode->mList, &pFrameManager->mIdleList);
        pFrameManager->mNodeCnt++;
        pthread_mutex_unlock(&pFrameManager->mLock);
    }

    if (pFrameManager->mNodeCnt == 0) {
        CHATBOX_ERROR("No frames allocated\n");
        pthread_mutex_destroy(&pFrameManager->mLock);
        return -1;
    }

    /* Set method pointers */
    pFrameManager->PrefetchFirstIdleFrame = ChatboxAudioFrameManager_PrefetchFirstIdleFrame;
    pFrameManager->UseFrame = ChatboxAudioFrameManager_UseFrame;
    pFrameManager->ReleaseFrame = ChatboxAudioFrameManager_ReleaseFrame;

    return 0;
}

/**
 * @brief Destroys frame manager and releases all resources
 */
static int DestroyChatboxAudioFrameManager(ChatboxAudioFrameManager *pFrameManager)
{
    if (!pFrameManager) {
        CHATBOX_ERROR("Invalid frame manager handle\n");
        return -1;
    }

    /* Clean up all frame nodes */
    ChatboxAudioFrameNode *pEntry, *pTmp;
    pthread_mutex_lock(&pFrameManager->mLock);

    /* Free all frames in both lists */
    list_for_each_entry_safe(pEntry, pTmp, &pFrameManager->mIdleList, mList)
    {
        if (pEntry->mAFrame.mpAddr) {
            free(pEntry->mAFrame.mpAddr);
        }
        list_del(&pEntry->mList);
        free(pEntry);
    }

    list_for_each_entry_safe(pEntry, pTmp, &pFrameManager->mUsingList, mList)
    {
        if (pEntry->mAFrame.mpAddr) {
            free(pEntry->mAFrame.mpAddr);
        }
        list_del(&pEntry->mList);
        free(pEntry);
    }

    pthread_mutex_unlock(&pFrameManager->mLock);
    pthread_mutex_destroy(&pFrameManager->mLock);

    return 0;
}

/**
 * @brief Configures audio output attributes based on context settings
 */
static void ConfigAoAttributes(struct audio_codec *pContext)
{
    if (!pContext) return;

    CHATBOX_DEBUG("Configuring AO: %dHz %dch %dbits\n", pContext->_play_sample,
                  pContext->_play_channel, pContext->_play_bitwidth);

    memset(&pContext->mAoAttr, 0, sizeof(AIO_ATTR_S));

    pContext->mAoAttr.mChnCnt = pContext->_play_channel;
    pContext->mAoAttr.enSamplerate = (AUDIO_SAMPLE_RATE_E)pContext->_play_sample;
    pContext->mAoAttr.enBitwidth = (AUDIO_BIT_WIDTH_E)(pContext->_play_bitwidth / 8 - 1);
}

/**
 * @brief Configures audio input attributes with AEC/ANS settings
 */
static void ConfigAiAttributes(struct audio_codec *pContext)
{
    if (!pContext) return;

    CHATBOX_DEBUG("Configuring AI: %dHz %dch %dbits\n", pContext->_record_sample,
                  pContext->_record_channel, pContext->_record_bitwidth);

    memset(&pContext->mAiAttr, 0, sizeof(AIO_ATTR_S));

    /* Basic audio format */
    pContext->mAiAttr.mChnCnt = pContext->_record_channel;
    pContext->mAiAttr.enSamplerate = (AUDIO_SAMPLE_RATE_E)pContext->_record_sample;
    pContext->mAiAttr.enBitwidth = (AUDIO_BIT_WIDTH_E)(pContext->_record_bitwidth / 8 - 1);

    /* Acoustic Echo Cancellation (AEC) */
    pContext->mAiAttr.ai_aec_en = 1;     // Enable hardware AEC
    pContext->mAiAttr.aec_delay_ms = 0;  // No additional delay
    pContext->mAiAttr.mAecNlpMode = 2;   // Aggressive NLP
    pContext->mAiAttr.mbBypassAec = 0;   // Process in hardware

    /* Automatic Noise Suppression (ANS) */
    pContext->mAiAttr.ai_ans_en = 1;    // Enable ANS
    pContext->mAiAttr.ai_ans_mode = 3;  // Maximum noise reduction
}

/**
 * @brief AO callback handler for buffer release notifications
 */
static ERRORTYPE ChatboxAOCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event,
                                          void *pEventData)
{
    if (!cookie || !pChn) {
        CHATBOX_ERROR("Invalid callback parameters\n");
        return ERR_AO_ILLEGAL_PARAM;
    }

    struct audio_codec *pContext = (struct audio_codec *)cookie;

    if (MOD_ID_AO == pChn->mModId) {
        if (pChn->mChnId != pContext->mAoChn) {
            CHATBOX_ERROR("AO channel ID mismatch\n");
            return ERR_AO_ILLEGAL_PARAM;
        }

        switch (event) {
        case MPP_EVENT_RELEASE_AUDIO_BUFFER: {
            AUDIO_FRAME_S *pAFrame = (AUDIO_FRAME_S *)pEventData;
            if (pAFrame) {
                pContext->mFrameManager.ReleaseFrame(&pContext->mFrameManager, pAFrame->mId);
            }
            break;
        }
        case MPP_EVENT_NOTIFY_EOF: {
            CHATBOX_DEBUG("Playback complete\n");
            break;
        }
        default: {
            CHATBOX_DEBUG("Unhandled AO event: 0x%x\n", event);
            break;
        }
        }
    }

    return SUCCESS;
}

/**
 * @brief Creates and initializes AO channel
 */
static ERRORTYPE CreateAoChannel(struct audio_codec *pContext)
{
    if (!pContext) {
        CHATBOX_ERROR("Invalid context\n");
        return ERR_AO_ILLEGAL_PARAM;
    }

    CHATBOX_DEBUG("Creating AO channel\n");
    ERRORTYPE ret = SUCCESS;
    pContext->mAoChn = 0;

    /* Try to create AO channel */
    for (; pContext->mAoChn < AIO_MAX_CHN_NUM; pContext->mAoChn++) {
        ret = AW_MPI_AO_CreateChn(pContext->mAoDev, pContext->mAoChn);
        if (SUCCESS == ret) {
            CHATBOX_DEBUG("AO channel[%d] created\n", pContext->mAoChn);
            break;
        } else if (ERR_AO_EXIST == ret) {
            continue;  // Try next channel
        } else {
            CHATBOX_ERROR("AO channel creation failed: 0x%x\n", ret);
            break;
        }
    }

    if (pContext->mAoChn >= AIO_MAX_CHN_NUM || ret != SUCCESS) {
        pContext->mAoChn = MM_INVALID_CHN;
        return FAILURE;
    }

    /* Register callback for buffer release events */
    MPPCallbackInfo cbInfo = {pContext, (MPPCallbackFuncType)&ChatboxAOCallbackWrapper};
    AW_MPI_AO_RegisterCallback(pContext->mAoDev, pContext->mAoChn, &cbInfo);

    return SUCCESS;
}

/**
 * @brief Creates clock channel for audio synchronization
 */
static ERRORTYPE CreateAoClockChannel(struct audio_codec *pContext)
{
    if (!pContext) {
        CHATBOX_ERROR("Invalid context\n");
        return ERR_CLOCK_ILLEGAL_PARAM;
    }

    CHATBOX_DEBUG("Creating clock channel\n");
    ERRORTYPE ret = SUCCESS;

    /* Configure clock attributes */
    memset(&pContext->mClockChnAttr, 0, sizeof(CLOCK_CHN_ATTR_S));
    pContext->mClockChnAttr.nWaitMask = 0;
    pContext->mClockChnAttr.nWaitMask |= 1 << CLOCK_PORT_INDEX_AUDIO;
    pContext->mAoClkChn = 0;

    /* Try to create clock channel */
    for (; pContext->mAoClkChn < CLOCK_MAX_CHN_NUM; pContext->mAoClkChn++) {
        ret = AW_MPI_CLOCK_CreateChn(pContext->mAoClkChn, &pContext->mClockChnAttr);
        if (SUCCESS == ret) {
            CHATBOX_DEBUG("Clock channel[%d] created\n", pContext->mAoClkChn);
            break;
        } else if (ERR_CLOCK_EXIST == ret) {
            continue;  // Try next channel
        } else {
            CHATBOX_ERROR("Clock channel creation failed: 0x%x\n", ret);
            break;
        }
    }

    if (pContext->mAoClkChn >= CLOCK_MAX_CHN_NUM || ret != SUCCESS) {
        pContext->mAoClkChn = MM_INVALID_CHN;
        return FAILURE;
    }

    return SUCCESS;
}

/**
 * @brief Creates and initializes AI channel
 */
static ERRORTYPE CreateAiChannel(struct audio_codec *pContext)
{
    if (!pContext) {
        CHATBOX_ERROR("Invalid context\n");
        return ERR_AI_ILLEGAL_PARAM;
    }

    CHATBOX_DEBUG("Creating AI channel\n");

    /* Set AI attributes */
    ERRORTYPE ret = AW_MPI_AI_SetPubAttr(pContext->mAiDev, &pContext->mAiAttr);
    if (ret != SUCCESS) {
        CHATBOX_ERROR("Failed to set AI attributes: 0x%x\n", ret);
        return ret;
    }

    /* Configure channel attributes */
    AI_CHN_ATTR_S ai_chn_attr;
    memset(&ai_chn_attr, 0, sizeof(ai_chn_attr));
    ai_chn_attr.nFrameSize = (pContext->_record_sample / 1000) * DEFAULT_FRAME_SIZE_MS;

    pContext->mAiChn = 0;

    /* Try to create AI channel */
    for (; pContext->mAiChn < AIO_MAX_CHN_NUM; pContext->mAiChn++) {
        ret = AW_MPI_AI_CreateChn(pContext->mAiDev, pContext->mAiChn, &ai_chn_attr);
        if (SUCCESS == ret) {
            CHATBOX_DEBUG("AI channel[%d] created\n", pContext->mAiChn);
            break;
        } else if (ERR_AI_EXIST == ret) {
            continue;  // Try next channel
        } else {
            CHATBOX_DEBUG("AI channel creation failed: 0x%x\n", ret);
            continue;
        }
    }

    if (pContext->mAiChn >= AIO_MAX_CHN_NUM) {
        pContext->mAiChn = MM_INVALID_CHN;
        return FAILURE;
    }

    return SUCCESS;
}

/**
 * @brief Destroys AO channel
 */
static void destroyAoChannel(struct audio_codec *pContext)
{
    if (!pContext) return;

    if (pContext->mAoChn != MM_INVALID_CHN) {
        AW_MPI_AO_DestroyChn(pContext->mAoDev, pContext->mAoChn);
        pContext->mAoChn = MM_INVALID_CHN;
        CHATBOX_DEBUG("AO channel destroyed\n");
    }
}

/**
 * @brief Destroys AI channel
 */
static void destroyAiChannel(struct audio_codec *pContext)
{
    if (!pContext) return;

    if (pContext->mAiChn != MM_INVALID_CHN) {
        AW_MPI_AI_DisableChn(pContext->mAiDev, pContext->mAiChn);
        AW_MPI_AI_DestroyChn(pContext->mAiDev, pContext->mAiChn);
        pContext->mAiChn = MM_INVALID_CHN;
        CHATBOX_DEBUG("AI channel destroyed\n");
    }
}

/**
 * @brief Destroys clock channel
 */
static void destroyClockChannel(struct audio_codec *pContext)
{
    if (!pContext) return;

    if (pContext->mAoClkChn != MM_INVALID_CHN) {
        AW_MPI_CLOCK_Stop(pContext->mAoClkChn);
        AW_MPI_CLOCK_DestroyChn(pContext->mAoClkChn);
        pContext->mAoClkChn = MM_INVALID_CHN;
        CHATBOX_DEBUG("Clock channel destroyed\n");
    }
}

/**
 * @brief Audio capture thread function
 */
static void *ChatboxAudioCaptureThread(void *data)
{
    if (!data) {
        CHATBOX_ERROR("Invalid thread parameter\n");
        return NULL;
    }

    struct audio_codec *pContext = (struct audio_codec *)data;
    CHATBOX_DEBUG("Capture thread started\n");

    ERRORTYPE ret;
    AUDIO_FRAME_S audioFrame;
    AEC_FRAME_S aecFrame;
    pContext->mOverFlag = 0;

    /* Main capture loop */
    while (!pContext->mOverFlag) {
        memset(&audioFrame, 0, sizeof(AUDIO_FRAME_S));
        memset(&aecFrame, 0, sizeof(AEC_FRAME_S));

        /* Get audio frame from hardware */
        ret = AW_MPI_AI_GetFrame(pContext->mAiDev, pContext->mAiChn, &audioFrame, &aecFrame, -1);
        if (SUCCESS == ret) {
            /* Deliver to application callback */
            if (pContext->_record_cb && audioFrame.mpAddr && audioFrame.mLen > 0) {
                pContext->_record_cb((uint8_t *)audioFrame.mpAddr, audioFrame.mLen, 1);
            }

            /* Release frame back to hardware */
            ret =
                AW_MPI_AI_ReleaseFrame(pContext->mAiDev, pContext->mAiChn, &audioFrame, &aecFrame);
            if (SUCCESS != ret) {
                CHATBOX_ERROR("Frame release failed: 0x%x\n", ret);
                break;
            }
        } else if (ret != ERR_AI_BUF_EMPTY) {
            CHATBOX_ERROR("Frame capture failed: 0x%x\n", ret);
            usleep(10 * 1000);  // Prevent tight loop
        }
    }

    CHATBOX_DEBUG("Capture thread exiting\n");
    return NULL;
}

/**
 * @brief Initializes audio codec with specified parameters
 */
struct audio_codec *audio_codec_init(int play_sample, int play_channel, int record_sample,
                                     int record_channel,
                                     int (*rx_cb)(uint8_t *data, int size, int is_vad))
{
    CHATBOX_DEBUG("Initializing audio codec\n");

    /* Allocate context */
    struct audio_codec *pContext = calloc(1, sizeof(struct audio_codec));
    if (!pContext) {
        CHATBOX_ERROR("Memory allocation failed\n");
        return NULL;
    }

    /* Initialize basic parameters */
    pContext->_play_sample = play_sample;
    pContext->_play_channel = play_channel;
    pContext->_play_bitwidth = 16;
    pContext->_record_sample = record_sample;
    pContext->_record_channel = record_channel;
    pContext->_record_bitwidth = 16;
    pContext->_record_cb = rx_cb;
    pContext->mAoDev = 0;
    pContext->mAiDev = 0;
    pContext->mAoChn = MM_INVALID_CHN;
    pContext->mAiChn = MM_INVALID_CHN;
    pContext->mAoClkChn = MM_INVALID_CHN;
    pContext->mOverFlag = 1;

    /* Initialize mutex */
    if (pthread_mutex_init(&pContext->mutex, NULL) != 0) {
        CHATBOX_ERROR("Mutex initialization failed\n");
        free(pContext);
        return NULL;
    }

    /* Configure MPP system */
    pContext->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->mSysConf);

    /* Initialize MPP */
    ERRORTYPE ret = AW_MPI_SYS_Init();
    if (ret != SUCCESS) {
        CHATBOX_ERROR("MPI system init failed: 0x%x\n", ret);
        goto init_fail;
    }

    /* Initialize frame manager */
    if (InitChatboxAudioFrameManager(&pContext->mFrameManager, DEFAULT_FRAME_COUNT,
                                     pContext->_play_sample, pContext->_play_channel,
                                     pContext->_play_bitwidth) != 0) {
        CHATBOX_ERROR("Frame manager init failed\n");
        goto init_fail;
    }

    /* Configure hardware attributes */
    ConfigAoAttributes(pContext);
    ConfigAiAttributes(pContext);

    /* Create hardware channels */
    if (CreateAoChannel(pContext) != SUCCESS || CreateAoClockChannel(pContext) != SUCCESS ||
        CreateAiChannel(pContext) != SUCCESS) {
        CHATBOX_ERROR("Channel creation failed\n");
        goto init_fail;
    }

    /* Set default volumes */
    AW_MPI_AO_SetDevVolume(pContext->mAoDev, 75);
    AW_MPI_AI_SetDevVolume(pContext->mAiDev, 100);

    CHATBOX_DEBUG("Audio codec initialized\n");

    audio_handler = pContext;

    return pContext;

init_fail:
    audio_codec_deinit(pContext);
    return NULL;
}

/**
 * @brief Deinitializes audio codec and releases all resources
 */
void audio_codec_deinit(struct audio_codec *codec)
{
    if (!codec) {
        CHATBOX_ERROR("Invalid codec handle\n");
        return;
    }

    CHATBOX_DEBUG("Deinitializing audio codec\n");

    /* Stop all operations */
    audio_codec_stop_input(codec);
    audio_codec_stop_output(codec);

    /* Destroy hardware channels */
    destroyAiChannel(codec);
    destroyAoChannel(codec);
    destroyClockChannel(codec);

    /* Clean up resources */
    DestroyChatboxAudioFrameManager(&codec->mFrameManager);
    AW_MPI_SYS_Exit();

    pthread_mutex_destroy(&codec->mutex);
    free(codec);
    audio_handler = NULL;
}

void *audio_codec_get_handle(void) { return (void *)audio_handler; }
/**
 * @brief Sets audio output volume (0-100)
 */
void audio_codec_set_output_volume(struct audio_codec *codec, int volume)
{
    if (!codec) {
        CHATBOX_ERROR("Invalid codec handle\n");
        return;
    }

    /* Clamp volume to valid range */
    volume = (volume < 0) ? 0 : ((volume > 100) ? 100 : volume);

    CHATBOX_DEBUG("Setting output volume to %d\n", volume);
    pthread_mutex_lock(&codec->mutex);
    AW_MPI_AO_SetDevVolume(codec->mAoDev, volume);
    pthread_mutex_unlock(&codec->mutex);
}

/**
 * @brief Stops audio playback
 */
void audio_codec_stop_output(struct audio_codec *codec)
{
    if (!codec) {
        CHATBOX_ERROR("Invalid codec handle\n");
        return;
    }

    CHATBOX_DEBUG("Stopping audio output\n");
    pthread_mutex_lock(&codec->mutex);
    AW_MPI_AO_StopChn(codec->mAoDev, codec->mAoChn);
    AW_MPI_CLOCK_Stop(codec->mAoClkChn);
    pthread_mutex_unlock(&codec->mutex);
}

/**
 * @brief Starts audio playback
 */
void audio_codec_start_output(struct audio_codec *codec)
{
    if (!codec) {
        CHATBOX_ERROR("Invalid codec handle\n");
        return;
    }

    CHATBOX_DEBUG("Starting audio output\n");
    pthread_mutex_lock(&codec->mutex);
    AW_MPI_CLOCK_Start(codec->mAoClkChn);
    AW_MPI_AO_StartChn(codec->mAoDev, codec->mAoChn);
    pthread_mutex_unlock(&codec->mutex);
}

/**
 * @brief Stops audio capture
 */
void audio_codec_stop_input(struct audio_codec *codec)
{
    if (!codec) {
        CHATBOX_ERROR("Invalid codec handle\n");
        return;
    }

    CHATBOX_DEBUG("Stopping audio input\n");
    pthread_mutex_lock(&codec->mutex);

    if (!codec->mOverFlag) {
        codec->mOverFlag = 1;

        /* Wait for capture thread to exit */
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_nsec += THREAD_JOIN_TIMEOUT_MS * 1000000;
        if (ts.tv_nsec >= 1000000000) {
            ts.tv_sec += 1;
            ts.tv_nsec -= 1000000000;
        }

        int join_result = pthread_timedjoin_np(codec->mThdId, NULL, &ts);
        if (join_result != 0) {
            CHATBOX_ERROR("Thread join failed: %s\n", strerror(join_result));
        }

        /* Disable hardware */
        AW_MPI_AI_DisableChn(codec->mAiDev, codec->mAiChn);
        AW_MPI_AI_SuspendAec(codec->mAiDev);
        AW_MPI_AI_SuspendAns(codec->mAiDev);
    }

    pthread_mutex_unlock(&codec->mutex);
}

/**
 * @brief Starts audio capture
 */
void audio_codec_start_input(struct audio_codec *codec)
{
    if (!codec) {
        CHATBOX_ERROR("Invalid codec handle\n");
        return;
    }

    CHATBOX_DEBUG("Starting audio input\n");
    pthread_mutex_lock(&codec->mutex);

    if (codec->mOverFlag) {
        /* Enable hardware */
        AW_MPI_AI_Enable(codec->mAiDev);
        AW_MPI_AI_EnableChn(codec->mAiDev, codec->mAiChn);
        AW_MPI_AI_ResumeAec(codec->mAiDev);
        AW_MPI_AI_ResumeAns(codec->mAiDev);

        /* Start capture thread */
        codec->mOverFlag = 0;
        if (pthread_create(&codec->mThdId, NULL, ChatboxAudioCaptureThread, codec) != 0) {
            CHATBOX_ERROR("Thread creation failed\n");
            codec->mOverFlag = 1;
        }
    }

    pthread_mutex_unlock(&codec->mutex);
}

/**
 * @brief Outputs audio data to playback
 */
void audio_codec_output_data(struct audio_codec *codec, uint8_t *data, int size)
{
    if (!codec || !data || size <= 0) {
        CHATBOX_ERROR("Invalid parameters\n");
        return;
    }

    int remaining_size = size;
    uint8_t *current_data = data;

    while (remaining_size > 0) {
        /* Get available frame */
        AUDIO_FRAME_S *pFrameInfo =
            codec->mFrameManager.PrefetchFirstIdleFrame(&codec->mFrameManager);
        if (!pFrameInfo) {
            CHATBOX_WARNG("No frames available\n");
            return;
        }

        /* Determine how much data we can copy in this iteration */
        int copy_size = (remaining_size > pFrameInfo->mLen) ? pFrameInfo->mLen : remaining_size;
        memcpy(pFrameInfo->mpAddr, current_data, copy_size);
        pFrameInfo->mLen = copy_size;

        /* Send to hardware */
        if (codec->mFrameManager.UseFrame(&codec->mFrameManager, pFrameInfo) == 0) {
            ERRORTYPE ret = AW_MPI_AO_SendFrame(codec->mAoDev, codec->mAoChn, pFrameInfo, 0);
            if (ret != SUCCESS) {
                CHATBOX_ERROR("Frame send failed: 0x%x\n", ret);
                codec->mFrameManager.ReleaseFrame(&codec->mFrameManager, pFrameInfo->mId);
                return;
            }
        }

        /* Update pointers and remaining size */
        current_data += copy_size;
        remaining_size -= copy_size;
    }
}
