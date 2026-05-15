#define LOG_TAG "VideoSoftDec_InputThread"
#include "VideoSoftDec_InputThread.h"

#include <DemuxCompStream.h>
#include <EncodedStream.h>
#include <cdx_list.h>
#include <errno.h>
#include <mm_component.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <time.h>
#include <utils/plat_log.h>

#include "VideoSoftDec_Component.h"
#include "VideoSoftDec_DataType.h"

#define ENCODED_STREAM_BUFFER_SIZE (1024 * 256)
#define INPUT_BUF_COUNT (4)

static void *InputThread(void *pThreadData)
{
    ERRORTYPE eError = SUCCESS;
    COMP_BUFFERHEADERTYPE omx_buffer_header;
    memset(&omx_buffer_header, 0, sizeof(COMP_BUFFERHEADERTYPE));
    EncodedStream dmxOutBuf;
    DMXPKT_NODE_T *pEntry, *pTmp;

    int cmddata;
    CompInternalMsgType cmd;
    message_t cmd_msg;

    // Get component private data
    VIDEOSOFTDEC_INPUT_DATA *pInputData = (VIDEOSOFTDEC_INPUT_DATA *)pThreadData;
    VIDEOSOFTDECDATATYPE *_pVideoDecData = (VIDEOSOFTDECDATATYPE *)pInputData->pVideoDecData;

    alogv("VideoSoftDecoder InputThread start run...");
    sprintf(pInputData->mThreadName, "SoftVDecInput%d", _pVideoDecData->mMppChnInfo.mChnId);
    prctl(PR_SET_NAME, (unsigned long)pInputData->mThreadName, 0, 0, 0);

    COMP_PARAM_PORTDEFINITIONTYPE *pPortDef =
        &_pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX];
    COMP_INTERNAL_TUNNELINFOTYPE *pPortTunnelInfo =
        &_pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX];
    COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufferSupplier =
        &_pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX];

    while (1) {
    PROCESS_MESSAGE:
        if (get_message(&pInputData->cmd_queue, &cmd_msg) == 0) {
            alogv("input thread got message: cmd=%d cmddata=%d (2-Idle 3-Execute 4-Pause)", cmd,
                  cmddata);
            cmd = cmd_msg.command;
            cmddata = cmd_msg.para0;

            // State transition command
            if (cmd == SetState) {
                pthread_mutex_lock(&pInputData->mStateLock);
                switch ((COMP_STATETYPE)(cmddata)) {
                case COMP_StateLoaded: {
                    if (pInputData->state != COMP_StateIdle) {
                        aloge("fatal error! inputThread state[0x%x] != Idle", pInputData->state);
                    }
                    if (_pVideoDecData->mInputPortTunnelFlag) {
                        if (pPortBufferSupplier->eBufferSupplier == COMP_BufferSupplyInput) {
                            pthread_mutex_lock(&pInputData->mVbsListLock);
                            struct list_head *pList;
                            pInputData->mbWaitVbsFullFlag = TRUE;
                            while (1) {
                                int cnt = 0;
                                list_for_each(pList, &pInputData->mIdleVbsList) { cnt++; }
                                if (cnt < pInputData->mNodeNum) {
                                    alogd("wait input thread [%d]nodes to idleList!",
                                          pInputData->mNodeNum - cnt);
                                    pthread_cond_wait(&pInputData->mVbsFullCond,
                                                      &pInputData->mVbsListLock);
                                } else {
                                    break;
                                }
                            }
                            pInputData->mbWaitVbsFullFlag = FALSE;
                            pthread_mutex_unlock(&pInputData->mVbsListLock);
                        } else {
                            alogd("tunnel_BufferSupplyOutput is not processed here.");
                        }
                    }
                    pInputData->state = COMP_StateLoaded;
                    pthread_cond_signal(&pInputData->mStateCond);
                    break;
                }
                case COMP_StateIdle: {
                    pInputData->state = COMP_StateIdle;
                    pthread_cond_signal(&pInputData->mStateCond);
                    break;
                }
                case COMP_StateExecuting: {
                    pInputData->state = COMP_StateExecuting;
                    pthread_cond_signal(&pInputData->mStateCond);
                    break;
                }
                case COMP_StatePause: {
                    pInputData->state = COMP_StatePause;
                    pthread_cond_signal(&pInputData->mStateCond);
                    break;
                }
                default:
                    break;
                }
                pthread_mutex_unlock(&pInputData->mStateLock);
            } else if (cmd == VDecComp_VbsAvailable) {
                alogv("input thread got VDecComp_VbsAvailable message");
            } else if (cmd == VDecComp_InputData_UsedVbsAvailable)  // for COMP_BufferSupplyOutput
            {
                alogv("input thread got VDecComp_InputData UsedVbsAvailable message");
            } else if (cmd == StopPort) {
            } else if (cmd == Flush) {
            } else if (cmd == Stop) {  // Kill thread
                goto EXIT;
            }

            // precede to process message
            goto PROCESS_MESSAGE;
        }

        // wait until executing state
        if (pInputData->state != COMP_StateExecuting) {
            TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 0);
            goto PROCESS_MESSAGE;
        }

        if (_pVideoDecData->mInputPortTunnelFlag == FALSE) {  // inport non-tunnel mode
            // Do nothing right now
            TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 0);
            goto PROCESS_MESSAGE;
        }

        // Check Video Soft Decoder
        if (NULL == _pVideoDecData->vdec_ctx.pCodecCtx) {
            aloge("decoder not initialized");
            goto EXIT;
        }

        // inport tunnel mode
        // Get A component
        // MM_COMPONENTTYPE *pInTunnelComp = (MM_COMPONENTTYPE *)(pPortTunnelInfo->hTunnel);

        if (COMP_BufferSupplyInput == pPortBufferSupplier->eBufferSupplier) {
            if (pInputData->mNodeNum != INPUT_BUF_COUNT) {
                aloge("fatal error! when dmx inPort use bufferSupplyInput, nodeNum[%d]!=[%d]",
                      pInputData->mNodeNum, INPUT_BUF_COUNT);
            }
            // check whether we should request buffer
            pthread_mutex_lock(&pInputData->mVbsListLock);
            if (list_empty(&pInputData->mIdleVbsList)) {
                if (pInputData->mWaitVbsValidFlag == TRUE) {
                    alogv("waiting message again when mWaitVbsValidFlag is set");
                }
                pInputData->mWaitVbsValidFlag = TRUE;
                pthread_mutex_unlock(&pInputData->mVbsListLock);
                TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 0);
                goto PROCESS_MESSAGE;
            } else {
                int bsEmptySize = ENCODED_STREAM_BUFFER_SIZE;
                if (bsEmptySize < pInputData->nRequestLen) {
                    aloge("low buffer (size = %d) from decode lib, nRequestLen = %d", bsEmptySize,
                          pInputData->nRequestLen);
                    pthread_mutex_unlock(&pInputData->mVbsListLock);
                    TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 200);
                    goto PROCESS_MESSAGE;
                } else {
                    pInputData->nRequestLen = 0;
                }

                // Request buffer from Decode lib
                pEntry = list_first_entry(&pInputData->mIdleVbsList, DMXPKT_NODE_T, mList);

                pEntry->stEncodedStream.media_type = CDX_PacketVideo;
                pEntry->stEncodedStream.nTobeFillLen = ENCODED_STREAM_BUFFER_SIZE;
                omx_buffer_header.pOutputPortPrivate = (void *)&pEntry->stEncodedStream;
                omx_buffer_header.nInputPortIndex = pPortDef->nPortIndex;
                omx_buffer_header.nOutputPortIndex = pPortTunnelInfo->nTunnelPortIndex;

                if (NULL == pEntry->stEncodedStream.pBuffer) {
                    aloge("fatal error! pEntry->stEncodedStream.pBuffer is NULL");
                    eError = ERR_VDECSOFT_NULL_PTR;
                }

                if (eError != SUCCESS) {
                    aloge(
                        "fatal error! request buffer (size = %d) from decode lib fail, eError = %d",
                        bsEmptySize, eError);
                    pthread_mutex_unlock(&pInputData->mVbsListLock);
                    TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 200);
                    goto PROCESS_MESSAGE;
                }

                list_move_tail(&pEntry->mList, &pInputData->mUsingVbsList);
                pthread_mutex_unlock(&pInputData->mVbsListLock);

                // 调用A component的FillThisBuffer
                eError = COMP_FillThisBuffer(pPortTunnelInfo->hTunnel, &omx_buffer_header);
                if (eError == SUCCESS) {
                    alogv("alloc buffer from decode lib success! len = %d",
                          pEntry->stEncodedStream.nTobeFillLen);
                } else {
                    pthread_mutex_lock(&pInputData->mVbsListLock);
                    list_move_tail(&pEntry->mList, &pInputData->mIdleVbsList);
                    pthread_mutex_unlock(&pInputData->mVbsListLock);
                    if ((eError & 0x1FFF) == EN_ERR_NOT_PERM) {
                        int nWaitMs = 50;
                        alogw("vdecChn[%d] wait %dms to call fillThisBuffer again",
                              _pVideoDecData->mMppChnInfo.mChnId, nWaitMs);
                        TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, nWaitMs);
                        goto PROCESS_MESSAGE;
                    } else {
                        aloge(
                            "fatal error! Low probability! Tunneled inport component "
                            "FillThisBuffer "
                            "fail(%d)",
                            eError);
                        TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 0);
                        goto PROCESS_MESSAGE;
                    }
                }
            }
        } else if (COMP_BufferSupplyOutput == pPortBufferSupplier->eBufferSupplier) {
            alogv("tunnel_BufferSupplyOutput is not processed here.");
            TMessage_WaitQueueNotEmpty(&pInputData->cmd_queue, 0);
            goto PROCESS_MESSAGE;
        } else {
            aloge("fatal error! unsupport demux inPort buffer supplier mode[0x%x]",
                  pPortBufferSupplier->eBufferSupplier);
        }
    }

EXIT:
    alogv("VideoDecoder InputThread stopped");
    return (void *)SUCCESS;
}

ERRORTYPE VideoSoftDec_InputDataInit(VIDEOSOFTDEC_INPUT_DATA *pInputData, void *pVideoDecData)
{
    ERRORTYPE eError = SUCCESS;
    VIDEOSOFTDECDATATYPE *_pVideoDecData = (VIDEOSOFTDECDATATYPE *)pVideoDecData;
    int err;
    memset(pInputData, 0x0, sizeof(VIDEOSOFTDEC_INPUT_DATA));
    // Init input thread data
    pInputData->state = COMP_StateLoaded;
    pthread_mutex_init(&pInputData->mStateLock, NULL);

    pthread_condattr_t condAttr;
    pthread_condattr_init(&condAttr);
    pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);

    err = pthread_cond_init(&pInputData->mStateCond, &condAttr);
    if (err != 0) {
        aloge("fatal error! pthread cond init fail!");
    }
    err = pthread_cond_init(&pInputData->mVbsFullCond, &condAttr);
    if (err != 0) {
        aloge("fatal error! pthread cond init fail!");
    }

    pInputData->mWaitVbsValidFlag = FALSE;
    pInputData->nRequestLen = 0;

    INIT_LIST_HEAD(&pInputData->mIdleVbsList);
    INIT_LIST_HEAD(&pInputData->mReadyVbsList);
    INIT_LIST_HEAD(&pInputData->mUsingVbsList);
    INIT_LIST_HEAD(&pInputData->mUsedVbsList);
    pthread_mutex_init(&pInputData->mVbsListLock, NULL);

    DMXPKT_NODE_T *pNode;
    int i;
    pthread_mutex_lock(&pInputData->mVbsListLock);
    for (i = 0; i < INPUT_BUF_COUNT; i++) {
        pNode = (DMXPKT_NODE_T *)malloc(sizeof(DMXPKT_NODE_T));
        if (pNode == NULL) {
            aloge("fatal error! malloc fail!");
            eError = ERR_VDECSOFT_NOMEM;
            pthread_mutex_unlock(&pInputData->mVbsListLock);
            goto EXIT6;
        }
        memset(pNode, 0, sizeof(DMXPKT_NODE_T));
        if ((VIDEOSOFTDECDATATYPE *)_pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                .eBufferSupplier == COMP_BufferSupplyInput) {
            pNode->stEncodedStream.pBuffer = (unsigned char *)calloc(1, ENCODED_STREAM_BUFFER_SIZE);
            if (pNode->stEncodedStream.pBuffer == NULL) {
                aloge("fatal error! calloc for stEncodedStream.pBuffer fail!");
                eError = ERR_VDECSOFT_NOMEM;
                pthread_mutex_unlock(&pInputData->mVbsListLock);
                free(pNode);
                goto EXIT6;
            }
            pNode->stEncodedStream.nBufferLen = ENCODED_STREAM_BUFFER_SIZE;
        }

        list_add_tail(&pNode->mList, &pInputData->mIdleVbsList);
        pInputData->mNodeNum++;
    }
    pthread_mutex_unlock(&pInputData->mVbsListLock);

    pInputData->pVideoDecData = _pVideoDecData;

    if (message_create(&pInputData->cmd_queue) < 0) {
        aloge("create input cmd queue error!");
        eError = ERR_VDECSOFT_NOMEM;
        goto EXIT6;
    }

    err = pthread_create(&pInputData->thread_id, NULL, InputThread, pInputData);
    if (err || !pInputData->thread_id) {
        eError = ERR_VDECSOFT_NOMEM;
        goto EXIT7;
    }
    pthread_condattr_destroy(&condAttr);
    return SUCCESS;

EXIT7:
    message_destroy(&pInputData->cmd_queue);
EXIT6: {
    DMXPKT_NODE_T *pEntry, *pTmp;
    list_for_each_entry_safe(pEntry, pTmp, &pInputData->mIdleVbsList, mList)
    {
        list_del(&pEntry->mList);
        free(pEntry);
    }
}
    pthread_mutex_destroy(&pInputData->mStateLock);
    pthread_condattr_destroy(&condAttr);
    pthread_cond_destroy(&pInputData->mStateCond);
    pthread_cond_destroy(&pInputData->mVbsFullCond);
    pthread_mutex_destroy(&pInputData->mVbsListLock);
    return eError;
}

ERRORTYPE VideoSoftDec_InputDataDestroy(VIDEOSOFTDEC_INPUT_DATA *pInputData)
{
    ERRORTYPE eError = SUCCESS;
    VIDEOSOFTDECDATATYPE *_pVideoDecData = (VIDEOSOFTDECDATATYPE *)pInputData->pVideoDecData;

    message_t msg;
    msg.command = Stop;
    put_message(&pInputData->cmd_queue, &msg);
    // Wait for thread to exit so we can get the status into "error"
    pthread_join(pInputData->thread_id, (void *)&eError);
    message_destroy(&pInputData->cmd_queue);

    DMXPKT_NODE_T *pEntry, *pTmp;
    pthread_mutex_lock(&pInputData->mVbsListLock);
    if (!list_empty(&pInputData->mIdleVbsList)) {
        list_for_each_entry_safe(pEntry, pTmp, &pInputData->mIdleVbsList, mList)
        {
            if ((VIDEOSOFTDECDATATYPE *)_pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                    .eBufferSupplier == COMP_BufferSupplyInput) {
                if (pEntry->stEncodedStream.pBuffer) free(pEntry->stEncodedStream.pBuffer);
            }
            list_del(&pEntry->mList);
            free(pEntry);
        }
    }
    if (!list_empty(&pInputData->mReadyVbsList)) {
        aloge("fatal error! ready vbs list is not empty!");
        list_for_each_entry_safe(pEntry, pTmp, &pInputData->mReadyVbsList, mList)
        {
            if ((VIDEOSOFTDECDATATYPE *)_pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                    .eBufferSupplier == COMP_BufferSupplyInput) {
                if (pEntry->stEncodedStream.pBuffer) free(pEntry->stEncodedStream.pBuffer);
            }
            list_del(&pEntry->mList);
            free(pEntry);
        }
    }
    if (!list_empty(&pInputData->mUsingVbsList)) {
        aloge("fatal error! using vbs list is not empty!");
        list_for_each_entry_safe(pEntry, pTmp, &pInputData->mUsingVbsList, mList)
        {
            if ((VIDEOSOFTDECDATATYPE *)_pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                    .eBufferSupplier == COMP_BufferSupplyInput) {
                if (pEntry->stEncodedStream.pBuffer) free(pEntry->stEncodedStream.pBuffer);
            }
            list_del(&pEntry->mList);
            free(pEntry);
        }
    }
    if (!list_empty(&pInputData->mUsedVbsList)) {
        aloge("fatal error! used vbs list is not empty!");
        list_for_each_entry_safe(pEntry, pTmp, &pInputData->mUsedVbsList, mList)
        {
            if ((VIDEOSOFTDECDATATYPE *)_pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                    .eBufferSupplier == COMP_BufferSupplyInput) {
                if (pEntry->stEncodedStream.pBuffer) free(pEntry->stEncodedStream.pBuffer);
            }
            list_del(&pEntry->mList);
            free(pEntry);
        }
    }
    pthread_mutex_unlock(&pInputData->mVbsListLock);
    pthread_mutex_destroy(&pInputData->mVbsListLock);

    pthread_mutex_destroy(&pInputData->mStateLock);
    pthread_cond_destroy(&pInputData->mStateCond);
    pthread_cond_destroy(&pInputData->mVbsFullCond);

    return SUCCESS;
}
