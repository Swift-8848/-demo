#include "volcengine_audio.h"

#define FRAME_SIZE_BUFF 960 * 2

static Volcengine_AudioContext *_pContext = NULL;
static __volcengine_stream_cb audio_stream_cb = NULL;

static Volcengine_AudioContext *get_volcengine_audiocontext() { return _pContext; }

static AUDIO_FRAME_S *VolcengineAudioFrameManager_PrefetchFirstIdleFrame(void *pThiz)
{
    if (!pThiz) {
        RTCL_LOGE("Invalid frame manager handle\n");
        return NULL;
    }

    VolcengineAudioFrameManager *pFrameManager = (VolcengineAudioFrameManager *)pThiz;
    AUDIO_FRAME_S *pFrameInfo = NULL;

    pthread_mutex_lock(&pFrameManager->mLock);
    if (!list_empty(&pFrameManager->mIdleList)) {
        VolcengineAudioFrameNode *pFirstNode =
            list_first_entry(&pFrameManager->mIdleList, VolcengineAudioFrameNode, mList);
        pFrameInfo = &pFirstNode->mAFrame;
    }
    pthread_mutex_unlock(&pFrameManager->mLock);

    return pFrameInfo;
}

static int VolcengineAudioFrameManager_UseFrame(void *pThiz, AUDIO_FRAME_S *pFrame)
{
    if (!pThiz || !pFrame) {
        RTCL_LOGE("Invalid parameters\n");
        return -1;
    }

    VolcengineAudioFrameManager *pFrameManager = (VolcengineAudioFrameManager *)pThiz;
    int ret = -1;

    pthread_mutex_lock(&pFrameManager->mLock);
    VolcengineAudioFrameNode *pFirstNode =
        list_first_entry_or_null(&pFrameManager->mIdleList, VolcengineAudioFrameNode, mList);

    if (pFirstNode && &pFirstNode->mAFrame == pFrame) {
        list_move_tail(&pFirstNode->mList, &pFrameManager->mUsingList);
        ret = 0;
    }
    pthread_mutex_unlock(&pFrameManager->mLock);

    return ret;
}

static int VolcengineAudioFrameManager_ReleaseFrame(void *pThiz, unsigned int nFrameId)
{
    if (!pThiz) {
        RTCL_LOGE("Invalid frame manager handle\n");
        return -1;
    }

    VolcengineAudioFrameManager *pFrameManager = (VolcengineAudioFrameManager *)pThiz;
    int ret = -1;

    pthread_mutex_lock(&pFrameManager->mLock);
    VolcengineAudioFrameNode *pEntry, *pTmp;
    list_for_each_entry_safe(pEntry, pTmp, &pFrameManager->mUsingList, mList)
    {
        if (pEntry->mAFrame.mId == nFrameId) {
            pEntry->mAFrame.mLen = FRAME_SIZE_BUFF;
            list_move_tail(&pEntry->mList, &pFrameManager->mIdleList);
            ret = 0;
            break;
        }
    }
    pthread_mutex_unlock(&pFrameManager->mLock);

    return ret;
}

static int InitVolcengineAudioFrameManager(VolcengineAudioFrameManager *pFrameManager,
                                           int nFrameNum, int sample_rate, int channels,
                                           int bitwidth)
{
    if (!pFrameManager || nFrameNum <= 0) {
        RTCL_LOGE("Invalid parameters\n");
        return -1;
    }

    RTCL_LOGD("Initializing frame manager with %d frames\n", nFrameNum);
    memset(pFrameManager, 0, sizeof(VolcengineAudioFrameManager));

    /* Initialize thread synchronization */
    if (pthread_mutex_init(&pFrameManager->mLock, NULL) != 0) {
        RTCL_LOGE("Mutex init failed: %s\n", strerror(errno));
        return -1;
    }

    INIT_LIST_HEAD(&pFrameManager->mIdleList);
    INIT_LIST_HEAD(&pFrameManager->mUsingList);

    /* Pre-allocate audio frames */
    for (int i = 0; i < nFrameNum; i++) {
        VolcengineAudioFrameNode *pNode = calloc(1, sizeof(VolcengineAudioFrameNode));
        if (!pNode) {
            RTCL_LOGE("Frame node allocation failed\n");
            continue;
        }

        /* Calculate buffer size of audio */
        int frame_size = FRAME_SIZE_BUFF;

        /* Initialize frame properties */
        pNode->mAFrame.mId = i;
        pNode->mAFrame.mBitwidth = (AUDIO_BIT_WIDTH_E)(bitwidth / 8 - 1);
        pNode->mAFrame.mSamplerate = sample_rate;
        pNode->mAFrame.mSoundmode =
            (channels == 1) ? AUDIO_SOUND_MODE_MONO : AUDIO_SOUND_MODE_STEREO;
        pNode->mAFrame.mLen = frame_size;

        /* Allocate frame buffer */
        pNode->mAFrame.mpAddr = malloc(pNode->mAFrame.mLen);
        if (!pNode->mAFrame.mpAddr) {
            RTCL_LOGE("Frame buffer allocation failed\n");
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
        RTCL_LOGE("No frames allocated\n");
        pthread_mutex_destroy(&pFrameManager->mLock);
        return -1;
    }

    /* Set method pointers */
    pFrameManager->PrefetchFirstIdleFrame = VolcengineAudioFrameManager_PrefetchFirstIdleFrame;
    pFrameManager->UseFrame = VolcengineAudioFrameManager_UseFrame;
    pFrameManager->ReleaseFrame = VolcengineAudioFrameManager_ReleaseFrame;

    return 0;
}

/**
 * @brief Destroys frame manager and releases all resources
 */
static int DestroyVolcengineAudioFrameManager(VolcengineAudioFrameManager *pFrameManager)
{
    if (!pFrameManager) {
        RTCL_LOGE("Invalid frame manager handle\n");
        return -1;
    }

    /* Clean up all frame nodes */
    VolcengineAudioFrameNode *pEntry, *pTmp;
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

static ERRORTYPE Volcengine_AOCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event,
                                              void *pEventData)
{
    ERRORTYPE ret = SUCCESS;
    Volcengine_AudioContext *pContext = (Volcengine_AudioContext *)cookie;

    if (MOD_ID_ADEC == pChn->mModId) {
        if (pChn->mChnId != pContext->mAdecChn) {
            RTCL_LOGE("fatal error! ADec chnId[%d]!=[%d]\n", pChn->mChnId, pContext->mAdecChn);
        }
        switch (event) {
        case MPP_EVENT_RELEASE_AUDIO_BUFFER: {
            AUDIO_STREAM_S *pAStream = (AUDIO_STREAM_S *)pEventData;
            pContext->mStreamManager.ReleaseStream(&pContext->mStreamManager, pAStream->mId);
            break;
        }
        case MPP_EVENT_NOTIFY_EOF: {
            RTCL_LOGE("ADec channel notify APP that decode complete!\n");
            break;
        }
        default: {
            RTCL_LOGE("fatal error! unknown event[0x%x] from channel[0x%x][0x%x][0x%x]!\n", event,
                      pChn->mModId, pChn->mDevId, pChn->mChnId);
            ret = ERR_ADEC_ILLEGAL_PARAM;
            break;
        }
        }
    } else if (MOD_ID_AO == pChn->mModId) {
        if (pChn->mChnId != pContext->mAoChn) {
            RTCL_LOGE("fatal error! AO chnId[%d]!=[%d]\n", pChn->mChnId, pContext->mAoChn);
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
            RTCL_LOGD("AO channel notify APP that play complete!\n");
            break;
        }
        default: {
            RTCL_LOGE("fatal error! unknown event[0x%x] from channel[0x%x][0x%x][0x%x]!\n", event,
                      pChn->mModId, pChn->mDevId, pChn->mChnId);
            ret = ERR_AO_ILLEGAL_PARAM;
            break;
        }
        }
    } else {
        RTCL_LOGE("fatal error! why modId[0x%x]?\n", pChn->mModId);
        ret = FAILURE;
    }
    return ret;
}

static AUDIO_STREAM_S *VolcengineAdecStreamManager_PrefetchFirstIdleStream(void *pThiz)
{
    AUDIO_STREAM_S *pStreamInfo = NULL;
    VolcengineAdecStreamManager *pStreamManager = (VolcengineAdecStreamManager *)pThiz;

    pthread_mutex_lock(&pStreamManager->mLock);
    if (!list_empty(&pStreamManager->mIdleList)) {
        volcengineAdecStreamNode *pFirstNode =
            list_first_entry(&pStreamManager->mIdleList, volcengineAdecStreamNode, mList);
        pStreamInfo = &pFirstNode->mAStream;
    }
    pthread_mutex_unlock(&pStreamManager->mLock);

    return pStreamInfo;
}

static int VolcengineAdecStreamManager_UseStream(void *pThiz, AUDIO_STREAM_S *pStream)
{
    int ret = 0;
    VolcengineAdecStreamManager *pStreamManager = (VolcengineAdecStreamManager *)pThiz;

    if (NULL == pStream) {
        RTCL_LOGE("fatal error! pNode == NULL!\n");
        return -1;
    }

    pthread_mutex_lock(&pStreamManager->mLock);
    volcengineAdecStreamNode *pFirstNode =
        list_first_entry_or_null(&pStreamManager->mIdleList, volcengineAdecStreamNode, mList);
    if (pFirstNode) {
        if (&pFirstNode->mAStream == pStream) {
            list_move_tail(&pFirstNode->mList, &pStreamManager->mUsingList);
        } else {
            RTCL_LOGE("fatal error! node is not match [%p]!=[%p]\n", pStream,
                      &pFirstNode->mAStream);
            ret = -1;
        }
    } else {
        RTCL_LOGE("fatal error! idle list is empty\n");
        ret = -1;
    }
    pthread_mutex_unlock(&pStreamManager->mLock);
    return ret;
}

static int VolcengineAdecStreamManager_ReleaseStream(void *pThiz, unsigned int nStreamId)
{
    int ret = 0;
    VolcengineAdecStreamManager *pStreamManager = (VolcengineAdecStreamManager *)pThiz;

    pthread_mutex_lock(&pStreamManager->mLock);
    int bFindFlag = 0;
    volcengineAdecStreamNode *pEntry, *pTmp;
    list_for_each_entry_safe(pEntry, pTmp, &pStreamManager->mUsingList, mList)
    {
        if (pEntry->mAStream.mId == nStreamId) {
            list_move_tail(&pEntry->mList, &pStreamManager->mIdleList);
            bFindFlag = 1;
            break;
        }
    }
    if (0 == bFindFlag) {
        RTCL_LOGE("fatal error! StreamId[%d] is not find\n", nStreamId);
        ret = -1;
    }
    pthread_mutex_unlock(&pStreamManager->mLock);
    return ret;
}

static int initVolcengineAdecStreamManager(VolcengineAdecStreamManager *pStreamManager,
                                           int nStreamNum)
{
    Volcengine_AudioContext *pContext = get_volcengine_audiocontext();

    if (!pContext) {
        RTCL_LOGE("Failed to get Volcengine_AudioContext\n");
        return -1;
    }

    memset(pStreamManager, 0, sizeof(VolcengineAdecStreamManager));

    int err = pthread_mutex_init(&pStreamManager->mLock, NULL);
    if (err != 0) {
        RTCL_LOGE("fatal error! pthread mutex init fail!\n");
        return err;
    }

    INIT_LIST_HEAD(&pStreamManager->mIdleList);
    INIT_LIST_HEAD(&pStreamManager->mUsingList);

    for (int i = 0; i < nStreamNum; i++) {
        volcengineAdecStreamNode *pNode = malloc(sizeof(volcengineAdecStreamNode));
        if (!pNode) {
            RTCL_LOGE("fatal error! malloc fail!\n");

            pthread_mutex_destroy(&pStreamManager->mLock);
            return -1;
        }
        memset(pNode, 0, sizeof(volcengineAdecStreamNode));
        pNode->mAStream.mId = i;

        if (pContext->mAiAttr.enSamplerate <= 0) {
            RTCL_LOGE("Invalid samplerate in AiAttr\n");
            free(pNode);
            pthread_mutex_destroy(&pStreamManager->mLock);
            return -1;
        }
        pNode->mAStream.mLen = (pContext->mAiAttr.enSamplerate / 1000) * 20;
        pNode->mAStream.pStream = malloc(pNode->mAStream.mLen);
        if (!pNode->mAStream.pStream) {
            RTCL_LOGE("fatal error! malloc fail!\n");
            free(pNode);

            pthread_mutex_destroy(&pStreamManager->mLock);
            return -1;
        }
        list_add_tail(&pNode->mList, &pStreamManager->mIdleList);
    }
    pStreamManager->mNodeCnt = nStreamNum;

    pStreamManager->PrefetchFirstIdleStream = VolcengineAdecStreamManager_PrefetchFirstIdleStream;
    pStreamManager->UseStream = VolcengineAdecStreamManager_UseStream;
    pStreamManager->ReleaseStream = VolcengineAdecStreamManager_ReleaseStream;

    return 0;
}

static int destroyVolcengineAdecStreamManager(VolcengineAdecStreamManager *pStreamManager)
{
    if (!list_empty(&pStreamManager->mUsingList)) {
        RTCL_LOGE("fatal error! why using list is not empty\n");
    }

    int cnt = 0;
    struct list_head *pList;
    list_for_each(pList, &pStreamManager->mIdleList) { cnt++; }
    if (cnt != pStreamManager->mNodeCnt) {
        RTCL_LOGE("fatal error! Stream count is not match [%d]!=[%d]\n", cnt,
                  pStreamManager->mNodeCnt);
    }

    volcengineAdecStreamNode *pEntry, *pTmp;
    list_for_each_entry_safe(pEntry, pTmp, &pStreamManager->mIdleList, mList)
    {
        free(pEntry->mAStream.pStream);
        list_del(&pEntry->mList);
        free(pEntry);
    }

    pthread_mutex_destroy(&pStreamManager->mLock);

    return 0;
}

static void configAiAttr(Volcengine_AudioContext *pContext)
{
    memset(&pContext->mAiAttr, 0, sizeof(AIO_ATTR_S));

    pContext->mAiAttr.mChnCnt = 1;
    pContext->mAiAttr.enSamplerate = (AUDIO_SAMPLE_RATE_E)AUDIO_SAMPLE_RATE_48000;
    pContext->mAiAttr.enBitwidth = (AUDIO_BIT_WIDTH_E)AUDIO_BIT_WIDTH_16;

    pContext->mAiAttr.ai_aec_en = ENABLE_AUDIO_AEC;
    pContext->mAiAttr.aec_delay_ms = 0;
    pContext->mAiAttr.mAecNlpMode = 2;
    pContext->mAiAttr.mbBypassAec = 0;

    pContext->mAiAttr.ai_ans_en = ENABLE_AUDIO_ANS;
    pContext->mAiAttr.ai_ans_mode = 3;
}

static void configAencAttr(Volcengine_AudioContext *pContext)
{
#if (AUDIO_USE_STDOPUS == 1)
    pContext->g_opus_encoder = opus_wraper_encoder_create(48000, 1, DEFAULT_OPUSFRAME_SIZE_MS);
    if (!pContext->g_opus_encoder) {
        RTCL_LOGE("Failed to create Opus encoder\n");
    }
#else
    memset(&pContext->mAencAttr, 0, sizeof(AENC_ATTR_S));
    pContext->mAencAttr.channels = 1;
    pContext->mAencAttr.sampleRate = 48000;
    pContext->mAencAttr.bitsPerSample = 16;
    pContext->mAencAttr.attachAACHeader = 1;
    pContext->mAencAttr.Type = PT_AAC;
#endif
}

static void configAoAttr(Volcengine_AudioContext *pContext)
{
    memset(&pContext->mAoAttr, 0, sizeof(AIO_ATTR_S));
    pContext->mAoAttr.mChnCnt = 1;
    pContext->mAoAttr.enSamplerate = (AUDIO_SAMPLE_RATE_E)AUDIO_SAMPLE_RATE_48000;
    pContext->mAoAttr.enBitwidth = (AUDIO_BIT_WIDTH_E)AUDIO_BIT_WIDTH_16;
}

static void configAdecAttr(Volcengine_AudioContext *pContext)
{
#if (AUDIO_USE_STDOPUS == 1)
    pContext->g_opus_decoder = opus_wraper_decoder_create(48000, 1, DEFAULT_OPUSFRAME_SIZE_MS);
    if (!pContext->g_opus_decoder) {
        RTCL_LOGE("Failed to create Opus decoder\n");
    }
#else
    memset(&pContext->mAdecAttr, 0, sizeof(ADEC_CHN_ATTR_S));
    pContext->mAdecAttr.channels = 1;
    pContext->mAdecAttr.sampleRate = 48000;
    pContext->mAdecAttr.bitsPerSample = 16;
    pContext->mAdecAttr.attachAACHeader = 1;
    pContext->mAdecAttr.mType = PT_AAC;
#endif
}

static ERRORTYPE createAdecChannel(Volcengine_AudioContext *pContext)
{
    ERRORTYPE ret;
    pContext->mAdecChn = 0;
    while (pContext->mAdecChn < ADEC_MAX_CHN_NUM) {
        ret = AW_MPI_ADEC_CreateChn(pContext->mAdecChn, &pContext->mAdecAttr);
        if (SUCCESS == ret) {
            RTCL_LOGD("create ADec channel[%d] success!\n", pContext->mAdecChn);
            break;
        } else if (ERR_ADEC_EXIST == ret) {
            RTCL_LOGD("ADec channel[%d] exist, find next!\n", pContext->mAdecChn);
            pContext->mAdecChn++;
        } else {
            RTCL_LOGE("create ADec channel[%d] fail! ret[0x%x]!\n", pContext->mAdecChn, ret);
            return ret;
        }
    }
    if (pContext->mAdecChn >= ADEC_MAX_CHN_NUM) {
        pContext->mAdecChn = MM_INVALID_CHN;
        RTCL_LOGE("fatal error! create ADec channel fail!\n");
        return FAILURE;
    }
    MPPCallbackInfo cbInfo = {pContext, (MPPCallbackFuncType)&Volcengine_AOCallbackWrapper};
    AW_MPI_ADEC_RegisterCallback(pContext->mAdecChn, &cbInfo);
    return SUCCESS;
}

static ERRORTYPE createAoChannel(Volcengine_AudioContext *pContext)
{
    ERRORTYPE ret;
    pContext->mAoChn = 0;
    while (pContext->mAoChn < AIO_MAX_CHN_NUM) {
        ret = AW_MPI_AO_CreateChn(pContext->mAoDev, pContext->mAoChn);
        if (SUCCESS == ret) {
            RTCL_LOGD("create ao channel[%d] success!\n", pContext->mAoChn);
            break;
        } else if (ERR_AO_EXIST == ret) {
            RTCL_LOGD("ao channel[%d] exist, find next!\n", pContext->mAoChn);
            pContext->mAoChn++;
        } else if (ERR_AO_NOT_ENABLED == ret) {
            RTCL_LOGE("audio_hw_ao not started!\n");
            return ret;
        } else {
            RTCL_LOGE("create ao channel[%d] fail! ret[0x%x]!\n", pContext->mAoChn, ret);
            return ret;
        }
    }
    if (pContext->mAoChn >= AIO_MAX_CHN_NUM) {
        pContext->mAoChn = MM_INVALID_CHN;
        RTCL_LOGE("fatal error! create ao channel fail!\n");
        return FAILURE;
    }
    MPPCallbackInfo cbInfo = {pContext, (MPPCallbackFuncType)&Volcengine_AOCallbackWrapper};
    AW_MPI_AO_RegisterCallback(pContext->mAoDev, pContext->mAoChn, &cbInfo);
    return SUCCESS;
}

static ERRORTYPE bindAdecToAo(Volcengine_AudioContext *pContext)
{
    MPP_CHN_S AdecChn = {MOD_ID_ADEC, pContext->mAoDev, pContext->mAdecChn};
    MPP_CHN_S AOChn = {MOD_ID_AO, pContext->mAoDev, pContext->mAoChn};
    AW_MPI_SYS_Bind(&AdecChn, &AOChn);
    return SUCCESS;
}

static ERRORTYPE createAiChannel(Volcengine_AudioContext *pContext)
{
    AW_MPI_AI_SetPubAttr(pContext->mAiDev, &pContext->mAiAttr);
    AW_MPI_AI_Enable(pContext->mAiDev);

    AI_CHN_ATTR_S ai_chn_attr;
    memset(&ai_chn_attr, 0, sizeof(ai_chn_attr));
    ai_chn_attr.nFrameSize = (pContext->mAiAttr.enSamplerate / 1000) * 20;

    ERRORTYPE ret;
    pContext->mAiChn = 0;
    while (pContext->mAiChn < AIO_MAX_CHN_NUM) {
        ret = AW_MPI_AI_CreateChn(pContext->mAiDev, pContext->mAiChn, &ai_chn_attr);
        if (SUCCESS == ret) {
            RTCL_LOGD("create ai channel[%d] success!\n", pContext->mAiChn);
            break;
        } else if (ERR_AI_EXIST == ret) {
            RTCL_LOGD("ai channel[%d] exist, find next!\n", pContext->mAiChn);
            pContext->mAiChn++;
        } else {
            RTCL_LOGD("create ai channel[%d] ret[0x%x], find next!\n", pContext->mAiChn, ret);
            pContext->mAiChn++;
        }
    }
    if (pContext->mAiChn >= AIO_MAX_CHN_NUM) {
        pContext->mAiChn = MM_INVALID_CHN;
        RTCL_LOGE("fatal error! create ai channel fail!\n");
        return FAILURE;
    }
    MPPCallbackInfo cbInfo = {pContext, NULL};
    AW_MPI_AI_RegisterCallback(pContext->mAiDev, pContext->mAiChn, &cbInfo);
    return SUCCESS;
}

static ERRORTYPE createAencChannel(Volcengine_AudioContext *pContext)
{
    ERRORTYPE ret;
    pContext->mAencChn = 0;
    while (pContext->mAencChn < AENC_MAX_CHN_NUM) {
        ret = AW_MPI_AENC_CreateChn(pContext->mAencChn, (AENC_CHN_ATTR_S *)&pContext->mAencAttr);
        if (SUCCESS == ret) {
            RTCL_LOGD("create aenc channel[%d] success!\n", pContext->mAencChn);
            break;
        } else if (ERR_AENC_EXIST == ret) {
            RTCL_LOGD("aenc channel[%d] exist, find next!\n", pContext->mAencChn);
            pContext->mAencChn++;
        } else {
            RTCL_LOGD("create aenc channel[%d] ret[0x%x], find next!\n", pContext->mAencChn, ret);
            pContext->mAencChn++;
        }
    }
    if (pContext->mAencChn >= AENC_MAX_CHN_NUM) {
        pContext->mAencChn = MM_INVALID_CHN;
        RTCL_LOGE("fatal error! create aenc channel fail!\n");
        return FAILURE;
    }
    MPPCallbackInfo cbInfo = {pContext, NULL};
    AW_MPI_AENC_RegisterCallback(pContext->mAencChn, &cbInfo);
    return SUCCESS;
}

static ERRORTYPE bindAiToAenc(Volcengine_AudioContext *pContext)
{
    MPP_CHN_S AiChn = {MOD_ID_AI, 0, pContext->mAiChn};
    MPP_CHN_S AencChn = {MOD_ID_AENC, 0, pContext->mAencChn};
    AW_MPI_SYS_Bind(&AiChn, &AencChn);
    return SUCCESS;
}

static ERRORTYPE createAoClockChannel(Volcengine_AudioContext *pContext)
{
    ERRORTYPE ret;
    pContext->mClockChnAttr.nWaitMask = 0;
    pContext->mClockChnAttr.nWaitMask |= 1 << CLOCK_PORT_INDEX_AUDIO;
    pContext->mAoClkChn = 0;
    while (pContext->mAoClkChn < CLOCK_MAX_CHN_NUM) {
        ret = AW_MPI_CLOCK_CreateChn(pContext->mAoClkChn, &pContext->mClockChnAttr);
        if (SUCCESS == ret) {
            RTCL_LOGD("create clock channel[%d] success!\n", pContext->mAoClkChn);
            break;
        } else if (ERR_CLOCK_EXIST == ret) {
            RTCL_LOGE("clock channel[%d] is exist, find next!\n", pContext->mAoClkChn);
            pContext->mAoClkChn++;
        } else {
            RTCL_LOGE("create clock channel[%d] ret[0x%x]!\n", pContext->mAoClkChn, ret);
            return ret;
        }
    }
    if (pContext->mAoClkChn >= CLOCK_MAX_CHN_NUM) {
        pContext->mAoClkChn = MM_INVALID_CHN;
        RTCL_LOGE("fatal error! create ao clock channel fail!\n");
        return FAILURE;
    }

    return SUCCESS;
}

static void destroyAdecChannel(Volcengine_AudioContext *pContext)
{
    if (pContext->mAdecChn != MM_INVALID_CHN) {
        AW_MPI_ADEC_ResetChn(pContext->mAdecChn);
        AW_MPI_ADEC_DestroyChn(pContext->mAdecChn);
        pContext->mAdecChn = MM_INVALID_CHN;
    }
}

static void destroyAoChannel(Volcengine_AudioContext *pContext)
{
    if (pContext->mAoChn != MM_INVALID_CHN) {
        AW_MPI_AO_DestroyChn(pContext->mAoDev, pContext->mAoChn);
        pContext->mAoChn = MM_INVALID_CHN;
    }
}

static void destroyAencChannel(Volcengine_AudioContext *pContext)
{
    if (pContext->mAencChn != MM_INVALID_CHN) {
        AW_MPI_AENC_ResetChn(pContext->mAencChn);
        AW_MPI_AENC_DestroyChn(pContext->mAencChn);
        pContext->mAencChn = MM_INVALID_CHN;
    }
}

static void destroyAiChannel(Volcengine_AudioContext *pContext)
{
    if (pContext->mAiChn != MM_INVALID_CHN) {
        AW_MPI_AI_ResetChn(pContext->mAiDev, pContext->mAiChn);
        AW_MPI_AI_DestroyChn(pContext->mAiDev, pContext->mAiChn);
        AW_MPI_AI_Disable(pContext->mAiDev);
        pContext->mAiChn = MM_INVALID_CHN;
    }
}

static void destroyClockChannel(Volcengine_AudioContext *pContext)
{
    if (pContext->mAoClkChn != MM_INVALID_CHN) {
        AW_MPI_CLOCK_DestroyChn(pContext->mAoClkChn);
        pContext->mAoClkChn = MM_INVALID_CHN;
    }
}

void volcengine_audio_set_stream_cb(__volcengine_stream_cb cb) { audio_stream_cb = cb; }

void volcengine_audio_callback(int codec, uint8_t *data, size_t size)
{
#if (AUDIO_USE_STDOPUS == 1)
    if (!_pContext || !data || size <= 0) {
        RTCL_LOGE("Invalid parameters\n");
        return;
    }

    /* Get available frame */
    AUDIO_FRAME_S *pFrameInfo =
        _pContext->mFrameManager.PrefetchFirstIdleFrame(&_pContext->mFrameManager);
    if (!pFrameInfo) {
        RTCL_LOGW("No frames available\n");
        return;
    }

    if (_pContext->mFrameManager.UseFrame(&_pContext->mFrameManager, pFrameInfo) == 0) {
        opus_wraper_decoder_decode(_pContext->g_opus_decoder, data, size, pFrameInfo->mpAddr,
                                   pFrameInfo->mLen, &pFrameInfo->mLen);
        ERRORTYPE ret = AW_MPI_AO_SendFrame(_pContext->mAoDev, _pContext->mAoChn, pFrameInfo, 0);
        if (ret != SUCCESS) {
            RTCL_LOGE("Frame send failed: 0x%x\n", ret);
            _pContext->mFrameManager.ReleaseFrame(&_pContext->mFrameManager, pFrameInfo->mId);
            return;
        }
    }

#else
    if (!_pContext) {
        RTCL_LOGE("Invalid audio context\n");
        return;
    }
    AUDIO_STREAM_S stream_info = {.pStream = (void *)data, .mLen = size, .mId = 0, .mTimeStamp = 0};

    AW_MPI_ADEC_SendStream(_pContext->audioContext->mAdecChn, &stream_info, 10000);
#endif
}

static void *volcengine_audio_stream_cb(void *data)
{
    RTCL_LOGD("run\n");

    Volcengine_AudioContext *pContext = (Volcengine_AudioContext *)data;

#if (AUDIO_USE_STDOPUS == 1)
    ERRORTYPE ret;
    AUDIO_FRAME_S audioFrame;
    AEC_FRAME_S aecFrame;

    while (!pContext->mOverFlag) {
        memset(&audioFrame, 0, sizeof(AUDIO_FRAME_S));
        memset(&aecFrame, 0, sizeof(AEC_FRAME_S));

        /* Get audio frame from hardware */
        ret = AW_MPI_AI_GetFrame(pContext->mAiDev, pContext->mAiChn, &audioFrame, &aecFrame, -1);
        if (SUCCESS == ret) {
            /* Deliver to application callback */
            if (audioFrame.mpAddr && audioFrame.mLen > 0) {
                opus_wraper_encoder_encode(pContext->g_opus_encoder, (uint8_t *)audioFrame.mpAddr,
                                           audioFrame.mLen, opus_encode_callback);
            }
            /* Release frame back to hardware */
            ret =
                AW_MPI_AI_ReleaseFrame(pContext->mAiDev, pContext->mAiChn, &audioFrame, &aecFrame);
            if (SUCCESS != ret) {
                RTCL_LOGE("Frame release failed: 0x%x\n", ret);
                break;
            }
        } else if (ret != ERR_AI_BUF_EMPTY) {
            RTCL_LOGE("Frame capture failed: 0x%x\n", ret);
            usleep(10 * 1000);
        } else {
            RTCL_LOGD("Frame capture: buffer is empty\n");
        }
    }
#else
    while (!pContext->mOverFlag) {
        AUDIO_STREAM_S stream = {0};

        if (SUCCESS == AW_MPI_AENC_GetStream(pContext->mAencChn, &stream, 100)) {
            if (audio_stream_cb) {
                audio_stream_cb(stream.pStream, stream.mLen);
            }
            AW_MPI_AENC_ReleaseStream(pContext->mAencChn, &stream);
        }
    }

#endif

    RTCL_LOGD("quit\n");
    return NULL;
}

int volcengine_audio_init(Volcengine_AudioContext *pContext)
{
    RTCL_LOGD("initing...\n");

    ERRORTYPE ret;

    _pContext = pContext;

    pContext->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->mSysConf);
    AW_MPI_SYS_Init();

    configAoAttr(pContext);
    configAiAttr(pContext);

    configAdecAttr(pContext);
    configAencAttr(pContext);

#if (AUDIO_USE_STDOPUS == 1)
    InitVolcengineAudioFrameManager(&pContext->mFrameManager, 20, 48000, 1, 16);
#else
    initVolcengineAdecStreamManager(&pContext->mStreamManager, 10);
#endif

    createAoChannel(pContext);
#if (AUDIO_USE_STDOPUS == 0)
    createAdecChannel(pContext);
    bindAdecToAo(pContext);
#endif
    createAoClockChannel(pContext);

    createAiChannel(pContext);
#if (AUDIO_USE_STDOPUS == 0)
    createAencChannel(pContext);
    bindAiToAenc(pContext);
#endif
    AW_MPI_AO_SetDevVolume(pContext->mAoDev, 85);
    AW_MPI_AI_SetDevVolume(pContext->mAiDev, 100);

    RTCL_LOGD("complete\n");
    return 0;
}

int volcengine_audio_start(Volcengine_AudioContext *pContext)
{
    RTCL_LOGD("starting...\n");

    AW_MPI_CLOCK_Start(pContext->mAoClkChn);
#if (AUDIO_USE_STDOPUS == 0)
    AW_MPI_ADEC_StartRecvStream(pContext->mAdecChn);
#endif
    AW_MPI_AO_StartChn(pContext->mAoDev, pContext->mAoChn);

#if (AUDIO_USE_STDOPUS == 0)
    AW_MPI_AENC_StartRecvPcm(pContext->mAencChn);
#endif
    AW_MPI_AI_EnableChn(pContext->mAiDev, pContext->mAiChn);

    if (pContext->mAiAttr.ai_aec_en) AW_MPI_AI_ResumeAec(pContext->mAiDev);
    if (pContext->mAiAttr.ai_ans_en) AW_MPI_AI_ResumeAns(pContext->mAiDev);

    pthread_create(&pContext->mThdId, NULL, volcengine_audio_stream_cb, pContext);

    RTCL_LOGD("start\n");
    return 0;
}
int volcengine_audio_stop(Volcengine_AudioContext *pContext)
{
    RTCL_LOGD("stoping...\n");

    pContext->mOverFlag = TRUE;
    usleep(100 * 1000);
    pthread_join(pContext->mThdId, NULL);

    AW_MPI_AI_DisableChn(pContext->mAiDev, pContext->mAiChn);
    if (pContext->mAiAttr.ai_aec_en) AW_MPI_AI_SuspendAec(pContext->mAiDev);
    if (pContext->mAiAttr.ai_ans_en) AW_MPI_AI_SuspendAns(pContext->mAiDev);
#if (AUDIO_USE_STDOPUS == 0)
    AW_MPI_AENC_StopRecvPcm(pContext->mAencChn);
#endif
    AW_MPI_CLOCK_Stop(pContext->mAoClkChn);

#if (AUDIO_USE_STDOPUS == 0)
    AW_MPI_ADEC_StopRecvStream(pContext->mAdecChn);
#endif

    AW_MPI_AO_StopChn(pContext->mAoDev, pContext->mAoChn);

    RTCL_LOGD("stop\n");
    return 0;
}
int volcengine_audio_deinit(Volcengine_AudioContext *pContext)
{
    RTCL_LOGD("deiniting...\n");

#if (AUDIO_USE_STDOPUS == 1)
    opus_wraper_decoder_destroy(pContext->g_opus_decoder);
    opus_wraper_encoder_destroy(pContext->g_opus_encoder);
#else
    destroyAencChannel(pContext);
    destroyAdecChannel(pContext);
#endif

    destroyAiChannel(pContext);
    destroyAoChannel(pContext);

    destroyClockChannel(pContext);

#if (AUDIO_USE_STDOPUS == 1)
    DestroyVolcengineAudioFrameManager(&pContext->mFrameManager);
#else
    destroyVolcengineAdecStreamManager(&pContext->mStreamManager);
#endif
    AW_MPI_SYS_Exit();

    _pContext = NULL;

    RTCL_LOGD("exit\n");
    return 0;
}

#if (AUDIO_USE_STDOPUS == 1)

static void opus_encode_callback(uint8_t *opus_data, size_t opus_size)
{
    if (audio_stream_cb) {
        audio_stream_cb(opus_data, opus_size);
    }
}

struct opus_wraper_decoder *opus_wraper_decoder_create(int sample_rate, int channels,
                                                       int duration_ms)
{
    struct opus_wraper_decoder *dec = NULL;
    OpusDecoder *opusdec = NULL;
    uint8_t *opus_data = NULL;
    int duration_bytes = 0;
    int duration_frame = 0;
    int err;

    dec = malloc(sizeof(struct opus_wraper_decoder));
    if (dec == NULL) return NULL;

    opusdec = opus_decoder_create(sample_rate, 1, &err);
    if (opusdec == NULL) goto opus_dec_exit;

    duration_frame = (sample_rate * duration_ms / 1000);
    duration_bytes = (duration_frame * channels * 2);
    if (duration_bytes <= 0) goto opus_dec_exit;

    opus_data = malloc(duration_bytes);
    if (opus_data == NULL) goto opus_dec_exit;

    dec->opusdec = opusdec;
    dec->duration_frame = duration_frame;
    dec->duration_bytes = duration_bytes;
    dec->opus_data = opus_data;
    dec->sample_rate = sample_rate;
    dec->channels = channels;

    return dec;

opus_dec_exit:
    if (dec) {
        free(dec);
    }
    return NULL;
}

void opus_wraper_decoder_destroy(struct opus_wraper_decoder *dec)
{
    if (dec) {
        opus_decoder_destroy(dec->opusdec);
        free(dec->opus_data);
        free(dec);
    }
}

int opus_wraper_decoder_decode(struct opus_wraper_decoder *dec, const uint8_t *opus,
                               size_t opus_size, uint8_t *pcm, size_t pcm_size, size_t *dec_size)
{
    int ret = 0;

    if (!dec || !opus || !pcm || !dec_size) {
        RTCL_LOGE("Invalid parameters in opus_wraper_decoder_decode\n");
        *dec_size = 0;
        return -1;
    }

    ret =
        opus_decode(dec->opusdec, opus, opus_size, (short *)dec->opus_data, dec->duration_frame, 0);
    if (ret <= 0) {
        *dec_size = 0;
        return -1;
    }

    ret = (ret * dec->channels * 2);

    if (ret > pcm_size) {
        RTCL_LOGW("buff is not big enough\n");
        ret = pcm_size;
    }

    memcpy(pcm, dec->opus_data, ret);
    *dec_size = ret;

    return ret;
}

void opus_wraper_decoder_reset_state(struct opus_wraper_decoder *dec)
{
    // nothing
}

struct opus_wraper_encoder *opus_wraper_encoder_create(int sample_rate, int channels,
                                                       int duration_ms)
{
    struct opus_wraper_encoder *enc = NULL;
    OpusEncoder *opusenc = NULL;
    uint8_t *opus_data = NULL;
    int duration_bytes = 0;
    int err;

    enc = malloc(sizeof(struct opus_wraper_encoder));
    if (enc == NULL) return NULL;

    duration_bytes = (sample_rate * duration_ms / 1000 * channels * 2);
    if (duration_bytes <= 0) goto opus_enc_exit;

    opus_data = malloc(duration_bytes);
    if (opus_data == NULL) goto opus_enc_exit;

    RTCL_LOGI("opus version:%s\n", opus_get_version_string());
    opusenc = opus_encoder_create(sample_rate, channels, OPUS_APPLICATION, &err);
    if (err != OPUS_OK) goto opus_enc_exit;

    opus_encoder_ctl(opusenc, OPUS_SET_BITRATE(OPUS_AUTO));
    opus_encoder_ctl(opusenc, OPUS_SET_COMPLEXITY(OPUS_COMPLEXITY));
    opus_encoder_ctl(opusenc, OPUS_SET_SIGNAL(OPUS_SIGNAL_TYPE));

    enc->opusenc = opusenc;
    enc->opus_data = opus_data;
    enc->duration_bytes = duration_bytes;
    enc->sample_rate = sample_rate;
    enc->channels = channels;

    return enc;
opus_enc_exit:
    if (enc) {
        if (opus_data) {
            free(opus_data);
        }
        free(enc);
    }
    return NULL;
}

void opus_wraper_encoder_destroy(struct opus_wraper_encoder *enc)
{
    if (enc) {
        opus_encoder_destroy(enc->opusenc);
        free(enc->opus_data);
        free(enc);
    }
}

int opus_wraper_encoder_encode(struct opus_wraper_encoder *enc, uint8_t *pcm, size_t pcm_size,
                               void (*handler)(uint8_t *opus, size_t opus_size))
{
    int ret = 0;
    int pcm_frame = 0;

    if (!enc || !pcm || !handler) {
        RTCL_LOGE("Invalid parameters in opus_wraper_encoder_encode\n");
        return -1;
    }

    pcm_frame = (pcm_size / enc->channels / 2);

    ret = opus_encode(enc->opusenc, (short *)pcm, pcm_frame, enc->opus_data, enc->duration_bytes);
    if (ret <= 0) {
        return -1;
    }

    if (handler != NULL) {
        handler(enc->opus_data, ret);
    }

    return ret;
}

int opus_wraper_encoder_is_buffer_empty(const struct opus_wraper_encoder *enc) { return 0; }

void opus_wraper_encoder_reset_state(struct opus_wraper_encoder *enc) { ; }

#endif