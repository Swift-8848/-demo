#define LOG_TAG "mpi_vdecsoft"
#include "mpi_vdecsoft.h"

#include <VdecSoftStream.h>
#include <errno.h>
#include <mm_component.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <utils/plat_log.h>

#include "cdx_list.h"
#include "mm_common.h"
#include "tsemaphore.h"

typedef struct VDECSOFT_CHN_MAP_S {
    VDECSOFT_CHN mVdstChn;
    MM_COMPONENTTYPE *mComp;
    cdx_sem_t mSemCompCmd;
    MPPCallbackInfo mCallbackInfo;
    struct list_head mList;
} VDECSOFT_CHN_MAP_S;

typedef struct VdecSoftChnManager {
    struct list_head mList;  // element type: VDECSOFT_CHN_MAP_S
    pthread_mutex_t mLock;
} VdecSoftChnManager;

static VdecSoftChnManager *gpVdecSoftChnManager = NULL;

static ERRORTYPE searchExistChannel_l(VDECSOFT_CHN VdstChn, VDECSOFT_CHN_MAP_S **ppstChn)
{
    if (!gpVdecSoftChnManager) {
        return FAILURE;
    }

    VDECSOFT_CHN_MAP_S *pEntry;
    list_for_each_entry(pEntry, &gpVdecSoftChnManager->mList, mList)
    {
        if (pEntry->mVdstChn == VdstChn) {
            if (ppstChn) {
                *ppstChn = pEntry;
            }
            return SUCCESS;
        }
    }
    return FAILURE;
}

static ERRORTYPE searchExistChannel(VDECSOFT_CHN VdstChn, VDECSOFT_CHN_MAP_S **ppstChn)
{
    if (!gpVdecSoftChnManager) {
        return FAILURE;
    }

    pthread_mutex_lock(&gpVdecSoftChnManager->mLock);
    ERRORTYPE ret = searchExistChannel_l(VdstChn, ppstChn);
    pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
    return ret;
}

static ERRORTYPE addChannel_l(VDECSOFT_CHN_MAP_S *pstChn)
{
    if (!gpVdecSoftChnManager || !pstChn) {
        return FAILURE;
    }

    list_add_tail(&pstChn->mList, &gpVdecSoftChnManager->mList);
    return SUCCESS;
}

static ERRORTYPE addChannel(VDECSOFT_CHN_MAP_S *pstChn)
{
    if (!gpVdecSoftChnManager || !pstChn) {
        return FAILURE;
    }

    pthread_mutex_lock(&gpVdecSoftChnManager->mLock);
    ERRORTYPE ret = addChannel_l(pstChn);
    pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
    return ret;
}

static ERRORTYPE removeChannel(VDECSOFT_CHN_MAP_S *pstChn)
{
    if (!gpVdecSoftChnManager || !pstChn) {
        return FAILURE;
    }

    pthread_mutex_lock(&gpVdecSoftChnManager->mLock);
    list_del(&pstChn->mList);
    pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
    return SUCCESS;
}

MM_COMPONENTTYPE *VDECSOFT_GetChnComp(MPP_CHN_S *pMppChn)
{
    if (!pMppChn) {
        return NULL;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(pMppChn->mChnId, &pstChn) != SUCCESS) {
        return NULL;
    }

    return pstChn->mComp;
}

static VDECSOFT_CHN_MAP_S *VDECSOFT_CHN_MAP_S_Construct()
{
    VDECSOFT_CHN_MAP_S *pstChannel = (VDECSOFT_CHN_MAP_S *)malloc(sizeof(VDECSOFT_CHN_MAP_S));
    if (!pstChannel) {
        aloge("fatal error! malloc pstChannel fail[%s]!", strerror(errno));
        return NULL;
    }
    memset(pstChannel, 0, sizeof(VDECSOFT_CHN_MAP_S));

    cdx_sem_init(&pstChannel->mSemCompCmd, 0);

    return pstChannel;
}

static void VDECSOFT_CHN_MAP_S_Destruct(VDECSOFT_CHN_MAP_S *pstChannel)
{
    if (!pstChannel) {
        return;
    }

    cdx_sem_deinit(&pstChannel->mSemCompCmd);
    free(pstChannel);
}

ERRORTYPE VDECSOFT_Construct(void)
{
    if (gpVdecSoftChnManager != NULL) {
        return SUCCESS;
    }

    gpVdecSoftChnManager = (VdecSoftChnManager *)malloc(sizeof(VdecSoftChnManager));
    if (!gpVdecSoftChnManager) {
        aloge("alloc VdecSoftChnManager error(%s)!", strerror(errno));
        return FAILURE;
    }
    memset(gpVdecSoftChnManager, 0, sizeof(VdecSoftChnManager));

    int ret = pthread_mutex_init(&gpVdecSoftChnManager->mLock, NULL);
    if (ret != 0) {
        aloge("fatal error! mutex init fail");
        free(gpVdecSoftChnManager);
        gpVdecSoftChnManager = NULL;
        return FAILURE;
    }

    INIT_LIST_HEAD(&gpVdecSoftChnManager->mList);
    return SUCCESS;
}

ERRORTYPE VDECSOFT_Destruct(void)
{
    if (!gpVdecSoftChnManager) {
        return SUCCESS;
    }

    pthread_mutex_lock(&gpVdecSoftChnManager->mLock);
    if (!list_empty(&gpVdecSoftChnManager->mList)) {
        VDECSOFT_CHN_MAP_S *pEntry, *pTemp;
        list_for_each_entry_safe(pEntry, pTemp, &gpVdecSoftChnManager->mList, mList)
        {
            if (pEntry->mComp) {
                COMP_FreeHandle(pEntry->mComp);
                pEntry->mComp = NULL;
            }
            list_del(&pEntry->mList);
            VDECSOFT_CHN_MAP_S_Destruct(pEntry);
        }
    }
    pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);

    pthread_mutex_destroy(&gpVdecSoftChnManager->mLock);
    free(gpVdecSoftChnManager);
    gpVdecSoftChnManager = NULL;
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecEventHandler(PARAM_IN COMP_HANDLETYPE hComponent,
                                          PARAM_IN void *pAppData, PARAM_IN COMP_EVENTTYPE eEvent,
                                          PARAM_IN unsigned int nData1,
                                          PARAM_IN unsigned int nData2, PARAM_IN void *pEventData)
{
    ERRORTYPE ret;
    MPP_CHN_S VdecChnInfo;

    ret = COMP_GetConfig(hComponent, COMP_IndexVendorMPPChannelInfo, &VdecChnInfo);
    if (ret == SUCCESS) {
        alogv("video decoder event, MppChannel[%d][%d][%d]", VdecChnInfo.mModId, VdecChnInfo.mDevId,
              VdecChnInfo.mChnId);
    }

    VDECSOFT_CHN_MAP_S *pstChn = (VDECSOFT_CHN_MAP_S *)pAppData;
    if (!pstChn) {
        return FAILURE;
    }

    switch (eEvent) {
    case COMP_EventCmdComplete: {
        if (COMP_CommandStateSet == nData1) {
            alogv("video decoder EventCmdComplete, current StateSet[%d]", nData2);

            // Update decoder state
            switch (nData2) {
            case COMP_StateLoaded:
                alogd("--> COMP_StateLoaded\n");
                break;
            case COMP_StateIdle:
                alogd("--> COMP_StateIdle\n");
                break;
            case COMP_StateExecuting:
                alogd("--> COMP_StateExecuting\n");
                break;
            case COMP_StatePause:
                alogd("--> COMP_StatePause\n");
                break;
            default:
                aloge("--> error state");
                break;
            }

            cdx_sem_up(&pstChn->mSemCompCmd);
        } else {
            alogw("Low probability! what command[0x%x]?", nData1);
        }
        break;
    }

    case COMP_EventError: {
        break;
    }

    case COMP_EventMoreBuffer: {
        // alogd("soft vdec no frame buffer! notify user!");
        MPP_CHN_S ChannelInfo;
        ChannelInfo.mModId = MOD_ID_VDECSOFT;
        ChannelInfo.mDevId = 0;
        ChannelInfo.mChnId = pstChn->mVdstChn;
        if (pstChn->mCallbackInfo.callback) {
            pstChn->mCallbackInfo.callback(pstChn->mCallbackInfo.cookie, &ChannelInfo,
                                           MPP_EVENT_VDEC_NOTIFY_NO_FRAME_BUFFER, NULL);
        }
        break;
    }

    case COMP_EventBufferFlag: {
        MPP_CHN_S ChannelInfo;
        ChannelInfo.mModId = MOD_ID_VDECSOFT;
        ChannelInfo.mDevId = 0;
        ChannelInfo.mChnId = pstChn->mVdstChn;
        if (pstChn->mCallbackInfo.callback) {
            pstChn->mCallbackInfo.callback(pstChn->mCallbackInfo.cookie, &ChannelInfo,
                                           MPP_EVENT_NOTIFY_EOF, NULL);
        }
        break;
    }

    default:
        aloge("fatal error! unknown event[0x%x]", eEvent);
        break;
    }

    return ret;
}

COMP_CALLBACKTYPE VideoSoftDecCallback = {
    .EventHandler = VideoSoftDecEventHandler,
    .EmptyBufferDone = NULL,
    .FillBufferDone = NULL,
};

ERRORTYPE AW_MPI_VDECSOFT_CreateChn(VDECSOFT_CHN VdstChn, const VDECSOFT_CHN_ATTR_S *pstAttr)
{
    if (!gpVdecSoftChnManager) {
        aloge("vdec soft manager not initialized!");
        return FAILURE;
    }

    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    if (!pstAttr) {
        aloge("illegal VencSoftAttr!");
        return ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    if (pstAttr->mType != PT_H264 && pstAttr->mType != PT_H265) {
        aloge("fatal error! VdstChn[%d] Type:%d not support!", VdstChn, pstAttr->mType);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    pthread_mutex_lock(&gpVdecSoftChnManager->mLock);

    if (searchExistChannel_l(VdstChn, NULL) == SUCCESS) {
        pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
        return ERR_VDECSOFT_EXIST;
    }

    VDECSOFT_CHN_MAP_S *pstNode = VDECSOFT_CHN_MAP_S_Construct();
    if (!pstNode) {
        pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
        return ERR_VDECSOFT_NOMEM;
    }

    pstNode->mVdstChn = VdstChn;
    memset(&pstNode->mCallbackInfo, 0, sizeof(MPPCallbackInfo));

    ERRORTYPE eRet =
        COMP_GetHandle((COMP_HANDLETYPE *)&pstNode->mComp, CDX_ComponentNameVideoDecoderSoft,
                       (void *)pstNode, &VideoSoftDecCallback);

    if (eRet != SUCCESS) {
        aloge("get comp handle fail!");
        VDECSOFT_CHN_MAP_S_Destruct(pstNode);
        pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
        return eRet;
    }

    MPP_CHN_S ChannelInfo = {.mModId = MOD_ID_VDECSOFT, .mDevId = 0, .mChnId = pstNode->mVdstChn};
    COMP_SetConfig(pstNode->mComp, COMP_IndexVendorMPPChannelInfo, (void *)&ChannelInfo);
    COMP_SetConfig(pstNode->mComp, COMP_IndexVendorVdecChnAttr, (void *)pstAttr);
    COMP_SendCommand(pstNode->mComp, COMP_CommandStateSet, COMP_StateIdle, NULL);
    cdx_sem_down(&pstNode->mSemCompCmd);

    addChannel_l(pstNode);
    pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);

    return SUCCESS;
}

ERRORTYPE AW_MPI_VDECSOFT_DestroyChn(VDECSOFT_CHN VdstChn)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    ERRORTYPE ret = searchExistChannel(VdstChn, &pstChn);
    if (ret != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    pthread_mutex_lock(&gpVdecSoftChnManager->mLock);

    if (pstChn->mComp) {
        COMP_STATETYPE nCompState;
        ret = pstChn->mComp->GetState(pstChn->mComp, &nCompState);
        if (ret != SUCCESS) {
            aloge("fatal error! GetState fail!");
            pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
            return ERR_VDECSOFT_BUSY;
        }

        if (nCompState != COMP_StateLoaded) {
            if (nCompState == COMP_StateIdle || nCompState == COMP_StateExecuting ||
                nCompState == COMP_StatePause) {
                ret = pstChn->mComp->SendCommand(pstChn->mComp, COMP_CommandStateSet,
                                                 COMP_StateLoaded, NULL);
                if (ret == SUCCESS) {
                    cdx_sem_down(&pstChn->mSemCompCmd);
                }
            } else {
                aloge("fatal error! invalid state[0x%x]!", nCompState);
                pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
                return ERR_VDECSOFT_BUSY;
            }
        }

        ret = COMP_FreeHandle(pstChn->mComp);
        if (ret != SUCCESS) {
            aloge("fatal error! free component handle fail!");
            pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
            return ERR_VDECSOFT_BUSY;
        }
        pstChn->mComp = NULL;
    }

    list_del(&pstChn->mList);
    VDECSOFT_CHN_MAP_S_Destruct(pstChn);

    pthread_mutex_unlock(&gpVdecSoftChnManager->mLock);
    return SUCCESS;
}

ERRORTYPE AW_MPI_VDECSOFT_StartRecvStream(VDECSOFT_CHN VdstChn)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    COMP_STATETYPE nCompState;
    ERRORTYPE ret = pstChn->mComp->GetState(pstChn->mComp, &nCompState);
    if (ret != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nCompState == COMP_StateIdle || nCompState == COMP_StatePause) {
        ret = pstChn->mComp->SendCommand(pstChn->mComp, COMP_CommandStateSet, COMP_StateExecuting,
                                         NULL);
        if (ret != SUCCESS) {
            aloge("fatal error! send command stateExecuting fail");
            return ret;
        }
        cdx_sem_down(&pstChn->mSemCompCmd);

        COMP_STATETYPE nCompState_new;
        pstChn->mComp->GetState(pstChn->mComp, &nCompState_new);
        if (nCompState_new == nCompState) {
            aloge("fatal_error_change_state_fail:%d-%d", nCompState, nCompState_new);
            return FAILURE;
        }
    } else {
        alogd("SoftVdecChannel[%d] State[0x%x], do nothing!", VdstChn, nCompState);
    }

    return SUCCESS;
}

ERRORTYPE AW_MPI_VDECSOFT_StopRecvStream(VDECSOFT_CHN VdstChn)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    COMP_STATETYPE nCompState;
    ERRORTYPE ret = pstChn->mComp->GetState(pstChn->mComp, &nCompState);
    if (ret != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nCompState == COMP_StateExecuting || nCompState == COMP_StatePause) {
        ret = pstChn->mComp->SendCommand(pstChn->mComp, COMP_CommandStateSet, COMP_StateIdle, NULL);
        if (ret != SUCCESS) {
            aloge("fatal error! send command stateIdle fail");
            return ret;
        }
        cdx_sem_down(&pstChn->mSemCompCmd);
    } else if (nCompState == COMP_StateIdle) {
        alogv("SoftVdecChannel[%d] State[0x%x], do nothing!", VdstChn, nCompState);
    } else {
        aloge("fatal error! check SoftVdecChannelState[0x%x]!", nCompState);
    }

    return SUCCESS;
}

ERRORTYPE AW_MPI_VDECSOFT_SendStream(VDECSOFT_CHN VdstChn, const VDECSOFT_STREAM_S *pStream,
                                     int nMilliSec)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    if (!pStream) {
        aloge("fatal error! pStream is NULL!");
        return ERR_VDECSOFT_NULL_PTR;
    }

    COMP_STATETYPE nState;
    ERRORTYPE ret = pstChn->mComp->GetState(pstChn->mComp, &nState);
    if (ret != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nState != COMP_StateExecuting && nState != COMP_StatePause && nState != COMP_StateIdle) {
        aloge("wrong state[0x%x], return!", nState);
        return ERR_VDECSOFT_NOT_PERM;
    }

    VdecSoftInputStream StinputStream = {.pStream = (VDECSOFT_STREAM_S *)pStream,
                                         .nMilliSec = nMilliSec};

    COMP_BUFFERHEADERTYPE bufferHeader = {.pAppPrivate = (void *)&StinputStream};

    ret = pstChn->mComp->EmptyThisBuffer(pstChn->mComp, &bufferHeader);

    return ret;
}

ERRORTYPE AW_MPI_VDECSOFT_GetImage(VDECSOFT_CHN VdstChn, VDECSOFT_FRAME_INFO_S *pFrameInfo)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }
    if (!pFrameInfo) {
        aloge("pFrame == NULL!");
        return ERR_VDECSOFT_NULL_PTR;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    ERRORTYPE ret = searchExistChannel(VdstChn, &pstChn);
    if (ret != SUCCESS) {
        aloge("can not find VdecChn[%d]", VdstChn);
        return ERR_VDECSOFT_UNEXIST;
    }

    COMP_STATETYPE nState;
    ret = pstChn->mComp->GetState(pstChn->mComp, &nState);
    if (ret != SUCCESS) {
        aloge("GetState fail!");
        return FAILURE;
    }
    if (nState != COMP_StateExecuting && nState != COMP_StatePause && nState != COMP_StateIdle) {
        aloge("wrong state[0x%x]!", nState);
        return ERR_VDECSOFT_NOT_PERM;
    }

    VdecSoftOutFrame pFrame = {.pFrameInfo = pFrameInfo, .nMilliSec = 0};
    ret = pstChn->mComp->GetConfig(pstChn->mComp, COMP_IndexVendorVdecGetFrame, &pFrame);

    return ret;
}

ERRORTYPE AW_MPI_VDECSOFT_ReleaseImage(VDECSOFT_CHN VdstChn, VDECSOFT_FRAME_INFO_S *pFrameInfo)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        alogw("Be careful! vdecChn[%d] is not exist!", VdstChn);
        return ERR_VDECSOFT_UNEXIST;
    }

    if (!pFrameInfo) {
        aloge("fatal error! pFrame == NULL!");
        return ERR_VDECSOFT_NULL_PTR;
    }

    COMP_STATETYPE nState;
    ERRORTYPE ret = pstChn->mComp->GetState(pstChn->mComp, &nState);
    if (ret != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nState != COMP_StateExecuting && nState != COMP_StatePause && nState != COMP_StateIdle) {
        aloge("wrong state[0x%x], return!", nState);
        return ERR_VDECSOFT_NOT_PERM;
    }

    VdecSoftOutFrame pFrame = {.pFrameInfo = pFrameInfo, .nMilliSec = 0};

    ret =
        pstChn->mComp->SetConfig(pstChn->mComp, COMP_IndexVendorVdecReleaseFrame, (void *)&pFrame);
    return ret;
}

ERRORTYPE AW_MPI_VDECSOFT_ResetChn(VDECSOFT_CHN VdstChn)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    COMP_STATETYPE nCompState;
    ERRORTYPE eRet = pstChn->mComp->GetState(pstChn->mComp, &nCompState);
    if (eRet != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nCompState == COMP_StateIdle) {
        eRet = pstChn->mComp->SetConfig(pstChn->mComp, COMP_IndexVendorVdecResetChannel, NULL);
        if (eRet != SUCCESS) {
            aloge("fatal error! reset channel fail[0x%x]!", eRet);
        }
        return eRet;
    } else {
        aloge("wrong status[0x%x], can't reset soft vdec channel!", nCompState);
        return ERR_VDECSOFT_NOT_PERM;
    }
}

ERRORTYPE AW_MPI_VDECSOFT_GetChnAttr(VDECSOFT_CHN VdstChn, VDECSOFT_CHN_ATTR_S *pstAttr)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    if (!pstAttr) {
        return ERR_VDECSOFT_NULL_PTR;
    }

    COMP_STATETYPE nState;
    ERRORTYPE ret = pstChn->mComp->GetState(pstChn->mComp, &nState);
    if (ret != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nState != COMP_StateExecuting && nState != COMP_StatePause && nState != COMP_StateIdle) {
        aloge("wrong state[0x%x], return!", nState);
        return ERR_VDECSOFT_NOT_PERM;
    }

    ret = pstChn->mComp->GetConfig(pstChn->mComp, COMP_IndexVendorVdecChnAttr, (void *)pstAttr);
    return ret;
}

ERRORTYPE AW_MPI_VDECSOFT_RegisterCallback(VDECSOFT_CHN VdstChn, MPPCallbackInfo *pCallback)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    if (!pCallback) {
        return ERR_VDECSOFT_NULL_PTR;
    }

    pstChn->mCallbackInfo.callback = pCallback->callback;
    pstChn->mCallbackInfo.cookie = pCallback->cookie;

    return SUCCESS;
}

ERRORTYPE AW_MPI_VDECSOFT_SetStreamEof(VDECSOFT_CHN VdstChn, BOOL bEofFlag)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    ERRORTYPE ret;
    COMP_STATETYPE nState;
    ret = pstChn->mComp->GetState(pstChn->mComp, &nState);
    if (COMP_StateExecuting != nState && COMP_StatePause != nState && COMP_StateIdle != nState) {
        aloge("wrong state[0x%x], return!", nState);
        return ERR_VDECSOFT_NOT_PERM;
    }
    if (bEofFlag) {
        ret = pstChn->mComp->SetConfig(pstChn->mComp, COMP_IndexVendorSetStreamEof, NULL);
    } else {
        ret = pstChn->mComp->SetConfig(pstChn->mComp, COMP_IndexVendorClearStreamEof, NULL);
    }
    return ret;
}

ERRORTYPE AW_MPI_VDECSOFT_Seek(VDECSOFT_CHN VdstChn)
{
    if (VdstChn < 0 || VdstChn >= VDECSOFT_MAX_CHN_NUM) {
        aloge("fatal error! invalid VdstChn[%d]!", VdstChn);
        return ERR_VDECSOFT_INVALID_CHNID;
    }

    VDECSOFT_CHN_MAP_S *pstChn;
    if (searchExistChannel(VdstChn, &pstChn) != SUCCESS) {
        return ERR_VDECSOFT_UNEXIST;
    }

    ERRORTYPE ret;
    COMP_STATETYPE nCompState;
    ret = pstChn->mComp->GetState(pstChn->mComp, &nCompState);
    if (ret != SUCCESS) {
        aloge("fatal error! GetState fail!");
        return FAILURE;
    }

    if (nCompState == COMP_StateIdle || nCompState == COMP_StateExecuting ||
        nCompState == COMP_StatePause) {
        ret = pstChn->mComp->SetConfig(pstChn->mComp, COMP_IndexVendorSeekToPosition, NULL);
        if (ret != SUCCESS) {
            aloge("fatal error! seek channel fail[0x%x]!", ret);
        }
    } else {
        aloge("fatal error! can't seek in VdecChannel[%d]State[0x%x]!", VdstChn, nCompState);
        ret = ERR_VDECSOFT_NOT_PERM;
    }
    return ret;
}
