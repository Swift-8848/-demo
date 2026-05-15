#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define LOG_TAG "VideoSoftDec"

#include "VideoSoftDec_Component.h"

#include <DemuxCompStream.h>
#include <cdx_list.h>
#include <fcntl.h>
#include <mm_component.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <unistd.h>
#include <utils/plat_log.h>

#include "VdecSoftCompStream.h"
#include "VdecSoftStream.h"
#include "VideoSoftDec_DataType.h"
#include "VideoSoftDec_InputThread.h"
#include "vdecoder.h"

#define VDECSOFT_FRAME_COUNT (32)
#define VDECSOFT_COMP_FRAME_COUNT (4)

static ERRORTYPE GetVencLib_Tunnel_BufferSupplyOutput(COMP_HANDLETYPE hComponent);
static ERRORTYPE VideoSoftDecSetStreamEof(COMP_HANDLETYPE hComponent);

typedef struct {
    unsigned int physical_addr;
    uint8_t *virtual_addr;
    int size;
    BOOL is_used;
    BOOL is_locked;
    void *frame_buffer;
    void *pool_handle;
} FrameBufferMetaInfo;

typedef struct {
    enum AVPixelFormat format;
    int width;
    int height;
    unsigned int physical_addr;
    uint8_t *virtual_addr;
    uint8_t *plane_data[AV_NUM_DATA_POINTERS];
    int line_size[AV_NUM_DATA_POINTERS];
    AVBufferRef *buffer_ref[AV_NUM_DATA_POINTERS];
    BOOL is_allocated;
    FrameBufferMetaInfo *meta_info;
} DecodedFrame;

typedef struct {
    BOOL use_pool;
    BOOL pool_initialized;
    int current_index;
    DecodedFrame frames[MAX_VDECSOFT_BUFFERPOLL_FRAME_SUM];
    pthread_mutex_t lock;
} FrameBufferPool;

static void frame_buffer_free_callback(void *opaque, uint8_t *data)
{
    if (!opaque) return;

    FrameBufferMetaInfo *meta = (FrameBufferMetaInfo *)opaque;
    FrameBufferPool *pool = (FrameBufferPool *)meta->pool_handle;
    DecodedFrame *frame = (DecodedFrame *)meta->frame_buffer;

    pthread_mutex_lock(&pool->lock);
    meta->is_used = FALSE;
    frame->is_allocated = FALSE;

    if (!meta->is_locked && data) {
        AW_MPI_SYS_MmzFree(meta->physical_addr, data);
        free(meta);
    }

    pthread_mutex_unlock(&pool->lock);
}

static int allocate_frame_buffer(AVCodecContext *codec_ctx, AVFrame *frame, int flags)
{
    FrameBufferPool *pool = (FrameBufferPool *)codec_ctx->opaque;
    int frame_idx = pool->current_index;
    DecodedFrame *decoded_frame = &pool->frames[frame_idx];

    if (pool->pool_initialized) {
        frame_idx = 0;
        decoded_frame = NULL;

        pthread_mutex_lock(&pool->lock);
        while (frame_idx < MAX_VDECSOFT_BUFFERPOLL_FRAME_SUM) {
            decoded_frame = &pool->frames[frame_idx];
            FrameBufferMetaInfo *meta = decoded_frame->meta_info;

            if (meta && !decoded_frame->is_allocated) {
                decoded_frame->is_allocated = TRUE;
                break;
            } else {
                decoded_frame = NULL;
            }
            frame_idx++;
        }

        if (decoded_frame) {
            frame->opaque = decoded_frame->meta_info;
            for (int i = 0; i < AV_NUM_DATA_POINTERS; i++) {
                FrameBufferMetaInfo *meta = (i == 0) ? frame->opaque : NULL;
                if (meta) alogv("Physical address: 0x%x", meta->physical_addr);
                frame->data[i] = decoded_frame->plane_data[i];
                frame->linesize[i] = decoded_frame->line_size[i];
                frame->buf[i] = av_buffer_create(frame->data[i], frame->linesize[i] * frame->height,
                                                 frame_buffer_free_callback, meta, 0);
            }
        } else {
            aloge("Failed to get frame from pool");
            pthread_mutex_unlock(&pool->lock);
            return AVERROR(ENOMEM);
        }
        pthread_mutex_unlock(&pool->lock);
    } else {
        int buffer_size = av_image_get_buffer_size(frame->format, frame->width, frame->height, 1);
        if (buffer_size <= 0) {
            aloge("Invalid buffer size");
            return AVERROR(EINVAL);
        }

        uint8_t *virtual_addr;
        unsigned int physical_addr;

        ERRORTYPE ret = AW_MPI_SYS_MmzAlloc_Cached(&physical_addr, &virtual_addr, buffer_size);
        if (ret != SUCCESS) {
            aloge("Memory allocation failed");
            return AVERROR(ENOMEM);
        }

        alogv("Allocated frame: %dx%d, size: %d, phys: 0x%x, chroma: 0x%x, end: 0x%x", frame->width,
              frame->height, buffer_size, physical_addr,
              physical_addr + (frame->width * frame->height) + (frame->width * frame->height / 2),
              physical_addr + buffer_size);

        uint8_t *plane_data[AV_NUM_DATA_POINTERS] = {0};
        int line_size[AV_NUM_DATA_POINTERS] = {0};

        int fill_result = av_image_fill_arrays(plane_data, line_size, virtual_addr, frame->format,
                                               frame->width, frame->height, 1);

        if (fill_result < 0) {
            aloge("Image fill failed: %d", fill_result);
            AW_MPI_SYS_MmzFree(physical_addr, virtual_addr);
            return fill_result;
        }

        for (int i = 0; i < AV_NUM_DATA_POINTERS; i++) {
            FrameBufferMetaInfo *meta = NULL;
            if (i == 0) {
                meta = malloc(sizeof(FrameBufferMetaInfo));
                meta->physical_addr = physical_addr;
                meta->size = buffer_size;
                meta->virtual_addr = virtual_addr;
                meta->pool_handle = pool;
                meta->frame_buffer = decoded_frame;
                meta->is_used = FALSE;
                frame->opaque = meta;
            }

            frame->data[i] = plane_data[i];
            frame->linesize[i] = line_size[i];
            frame->buf[i] = av_buffer_create(frame->data[i], frame->linesize[i] * frame->height,
                                             frame_buffer_free_callback, meta, 0);
        }

        decoded_frame->is_allocated = TRUE;
        decoded_frame->format = frame->format;
        decoded_frame->width = frame->width;
        decoded_frame->height = frame->height;
        decoded_frame->physical_addr = physical_addr;
        decoded_frame->virtual_addr = virtual_addr;

        for (int i = 0; i < AV_NUM_DATA_POINTERS; i++) {
            decoded_frame->plane_data[i] = frame->data[i];
            decoded_frame->line_size[i] = frame->linesize[i];
            decoded_frame->buffer_ref[i] = frame->buf[i];
        }

        decoded_frame->meta_info = frame->opaque;
        decoded_frame->meta_info->is_locked = pool->use_pool;
    }

    pool->current_index++;
    if (pool->current_index >= MAX_VDECSOFT_BUFFERPOLL_FRAME_SUM) {
        if (pool->use_pool) {
            pool->pool_initialized = TRUE;
        }
        pool->current_index = 0;
    }
    return 0;
}

static COMP_STATETYPE get_Component_currentState(VIDEOSOFTDECDATATYPE *pVideoDecData)
{
    COMP_STATETYPE currentState;
    pthread_mutex_lock(&pVideoDecData->mStateLock);
    currentState = pVideoDecData->state;
    pthread_mutex_unlock(&pVideoDecData->mStateLock);
    return currentState;
}

// Not used yet
static ERRORTYPE VideoSoftDecTunnel_EmptyThisBuffer_BufferSupplyInput(
    COMP_HANDLETYPE hComponent, COMP_BUFFERHEADERTYPE *pBuffer)
{
    ERRORTYPE eError = SUCCESS;

    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    VIDEOSOFTDEC_INPUT_DATA *pInputData = pVideoDecData->pInputData;

    // Get buffer pointer from demux component
    EncodedStream *pDmxOutBuf = (EncodedStream *)pBuffer->pOutputPortPrivate;
    DMXPKT_NODE_T *pEntry = NULL;

    // Check it is the same buffer in mUsingAbsList
    pthread_mutex_lock(&pInputData->mVbsListLock);
    if (list_empty(&pInputData->mUsingVbsList)) {
        aloge("fatal error! Calling EmptyThisBuffer while mUsingVbsList is empty!");
        pthread_mutex_unlock(&pInputData->mVbsListLock);
        return ERR_VDECSOFT_BUF_EMPTY;
    }

    pEntry = list_first_entry(&pInputData->mUsingVbsList, DMXPKT_NODE_T, mList);
    pthread_mutex_unlock(&pInputData->mVbsListLock);

    if ((pEntry->stEncodedStream.pBuffer != pDmxOutBuf->pBuffer) ||
        (pEntry->stEncodedStream.pBufferExtra != pDmxOutBuf->pBufferExtra)) {
        aloge("fatal error! the buffer in EmptyThisBuffer param is not same as in mUsingVbsList");
        return ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    //...
    return eError;
}

static ERRORTYPE VideoSoftDecTunnel_EmptyThisBuffer_BufferSupplyOutput(
    COMP_HANDLETYPE hComponent, COMP_BUFFERHEADERTYPE *pBuffer)
{
    ERRORTYPE eError = SUCCESS;

    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    VIDEOSOFTDEC_INPUT_DATA *pInputData = pVideoDecData->pInputData;

    // Get buffer pointer from demux component
    EncodedStream *pStream = (EncodedStream *)pBuffer->pOutputPortPrivate;
    DMXPKT_NODE_T *pEntry = NULL;

    if (pStream->pBufferExtra != NULL || pStream->nBufferExtraLen != 0) {
        aloge("fatal error! we only process pBuffer! BufferExtra[%p][%d] will be ignore!",
              pStream->pBufferExtra, pStream->nBufferExtraLen);
    }

    // Check it is the same buffer in mUsingAbsList
    pthread_mutex_lock(&pInputData->mVbsListLock);

    // make sure there is an idle node.
    if (list_empty(&pInputData->mIdleVbsList)) {
        alogw("Be careful! not enough idle node, malloc more!");
        DMXPKT_NODE_T *pNode = (DMXPKT_NODE_T *)malloc(sizeof(DMXPKT_NODE_T));
        if (pNode != NULL) {
            memset(pNode, 0, sizeof(DMXPKT_NODE_T));
            list_add_tail(&pNode->mList, &pInputData->mIdleVbsList);
            pInputData->mNodeNum++;
        } else {
            aloge("fatal error! malloc fail!");
            pthread_mutex_unlock(&pInputData->mVbsListLock);
            return ERR_VDECSOFT_NOMEM;
        }
    }

    // put to readylist
    pEntry = list_first_entry(&pInputData->mIdleVbsList, DMXPKT_NODE_T, mList);
    pEntry->stEncodedStream = *pStream;
    list_move_tail(&pEntry->mList, &pInputData->mReadyVbsList);
    pthread_mutex_lock(&pVideoDecData->mVbsInputMutex);
    if (pVideoDecData->mWaitVbsInputFlag) {
        pVideoDecData->mWaitVbsInputFlag = FALSE;
        message_t msg;
        msg.command = VDecComp_VbsAvailable;
        put_message(&pVideoDecData->cmd_queue, &msg);
    }
    pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);
    pthread_mutex_unlock(&pInputData->mVbsListLock);
    return eError;
}

static ERRORTYPE VideoSoftDecNonTunnel_EmptyThisBuffer(COMP_HANDLETYPE hComponent,
                                                       COMP_BUFFERHEADERTYPE *pBuffer)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;
    /*---------- Non-tunnel mode ----------*/
    // Get Vbs Data

    VdecSoftInputStream *pInputStream = (VdecSoftInputStream *)pBuffer->pAppPrivate;
    VDECSOFT_STREAM_S *pStream = pInputStream->pStream;
    int nMilliSec = pInputStream->nMilliSec;

    if (0 == pStream->mLen && pStream->mbEndOfStream) {
        alogd("indicate EndOfStream");
        VideoSoftDecSetStreamEof(hComponent);
        return ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    if (!pVideoDecData->vdec_ctx.pCodecCtx) {
        aloge("decoder context is not valid");
        return ERR_VDECSOFT_NULL_PTR;
    }

    AVPacket *pPacket = pVideoDecData->vdec_ctx.pPacket;

    pthread_mutex_lock(&pVideoDecData->mVbsInputMutex);

    unsigned char *AnnexBHead = pStream->pAddr;
    int AnnexBLen = pStream->mLen;

_TryToRequestVbs:;
    int sendPacketRet = 0;
    int64_t RealTimeStamp = pStream->mPTS;
    if (pVideoDecData->vdec_ctx.parser->pts != AV_NOPTS_VALUE) {
        RealTimeStamp = pVideoDecData->vdec_ctx.parser->pts;
    }
    int parse_len = av_parser_parse2(
        pVideoDecData->vdec_ctx.parser, pVideoDecData->vdec_ctx.pCodecCtx, &pPacket->data,
        &pPacket->size, AnnexBHead, AnnexBLen, pStream->mPTS, AV_NOPTS_VALUE, 0);

    if (parse_len < 0) {
        aloge("Error parsing ret: %s", av_err2str(parse_len));
        goto NoTunnel_ToVencLib_ERR;
    } else if (pPacket->size > 0) {
    _TryToSendPacket:
        pPacket->pts = RealTimeStamp;
        pthread_mutex_lock(&pVideoDecData->vdecCtxLock);
        sendPacketRet = avcodec_send_packet(pVideoDecData->vdec_ctx.pCodecCtx, pPacket);
        av_packet_unref(pPacket);
        pthread_mutex_unlock(&pVideoDecData->vdecCtxLock);
        if (sendPacketRet < 0) {
            if (sendPacketRet != AVERROR_EOF)
                eError =
                    (sendPacketRet == AVERROR(EAGAIN)) ? ERR_VDECSOFT_NOBUF : ERR_VDECSOFT_BUSY;
        }
    }

    if (sendPacketRet >= 0 && AnnexBLen - parse_len > 0) {
        AnnexBHead = AnnexBHead + parse_len;
        AnnexBLen = AnnexBLen - parse_len;
        goto _TryToRequestVbs;
    }

    if (pVideoDecData->mWaitVbsInputFlag) {
        pVideoDecData->mWaitVbsInputFlag = FALSE;
        alogv("send vbs available");
        message_t msg;
        msg.command = VDecComp_VbsAvailable;
        put_message(&pVideoDecData->cmd_queue, &msg);
    }

    if (pStream->mbEndOfStream) {
        alogd("indicate EndOfStream");
        VideoSoftDecSetStreamEof(hComponent);
    }

    if (sendPacketRet < 0) {
        aloge("Error parsing data: %s", av_err2str(sendPacketRet));

        message_t msg;
        msg.command = VDecComp_VbsAvailable;
        put_message(&pVideoDecData->cmd_queue, &msg);

        if (0 == nMilliSec) {
            eError = ERR_VDECSOFT_BUF_FULL;
        } else if (nMilliSec < 0) {
            pVideoDecData->mWaitEmptyVbsFlag = TRUE;
            pthread_cond_wait(&pVideoDecData->mEmptyVbsCondition, &pVideoDecData->mVbsInputMutex);
            pVideoDecData->mWaitEmptyVbsFlag = FALSE;
            goto _TryToSendPacket;
        } else {
            pVideoDecData->mWaitEmptyVbsFlag = TRUE;
            int waitRet = pthread_cond_wait_timeout(&pVideoDecData->mEmptyVbsCondition,
                                                    &pVideoDecData->mVbsInputMutex, nMilliSec);
            if (ETIMEDOUT == waitRet) {
                alogv("wait empty vbs buffer timeout[%d]ms, ret[%d]", nMilliSec, waitRet);
                eError = ERR_VDECSOFT_BUF_FULL;
                pVideoDecData->mWaitEmptyVbsFlag = FALSE;
            } else if (0 == waitRet) {
                pVideoDecData->mWaitEmptyVbsFlag = FALSE;
                goto _TryToSendPacket;
            } else {
                aloge("fatal error! pthread cond wait timeout ret[%d]", waitRet);
                eError = ERR_VDECSOFT_BUF_FULL;
                pVideoDecData->mWaitEmptyVbsFlag = FALSE;
            }
        }
    }

NoTunnel_ToVencLib_ERR:;
    pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);
    return eError;
}

static ERRORTYPE VideoSoftDecNonTunnel_GetVDecCompOutputFrame(COMP_HANDLETYPE hComponent,
                                                              VdecSoftOutFrame *pFrame,
                                                              PARAM_IN int nMilliSec)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError;

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
_TryToGetOutFrame:
    if (!list_empty(&pVideoDecData->mReadyOutFrameList)) {
        VDecSoftCompOutputFrame *pOutFrame =
            list_first_entry(&pVideoDecData->mReadyOutFrameList, VDecSoftCompOutputFrame, mList);

        VDECSOFT_FRAME_INFO_S *dst_frame = pFrame->pFrameInfo;
        VDECSOFT_FRAME_INFO_S *src_frame = pOutFrame->pFrame;

        dst_frame->mId = src_frame->mId;
        dst_frame->pVdecSoftAVFrame = src_frame->pVdecSoftAVFrame;
        memcpy(&dst_frame->VFrame, &src_frame->VFrame, sizeof(VDEVSOFT_FRAME_S));
        list_move_tail(&pOutFrame->mList, &pVideoDecData->mUsedOutFrameList);
        eError = SUCCESS;

    } else {
        if (0 == nMilliSec) {
            eError = ERR_VDECSOFT_NOBUF;
        } else if (nMilliSec < 0) {
            pVideoDecData->mWaitReadyFrameFlag = TRUE;
            while (list_empty(&pVideoDecData->mReadyOutFrameList)) {
                pthread_cond_wait(&pVideoDecData->mReadyFrameCondition,
                                  &pVideoDecData->mOutFrameListMutex);
            }
            pVideoDecData->mWaitReadyFrameFlag = FALSE;
            goto _TryToGetOutFrame;
        } else {
            pVideoDecData->mWaitReadyFrameFlag = TRUE;
            int ret = pthread_cond_wait_timeout(&pVideoDecData->mReadyFrameCondition,
                                                &pVideoDecData->mOutFrameListMutex, nMilliSec);
            if (ETIMEDOUT == ret) {
                alogv("wait output frame timeout[%d]ms, ret[%d]", nMilliSec, ret);
                eError = ERR_VDECSOFT_NOBUF;
                pVideoDecData->mWaitReadyFrameFlag = FALSE;
            } else if (0 == ret) {
                pVideoDecData->mWaitReadyFrameFlag = FALSE;
                goto _TryToGetOutFrame;
            } else {
                aloge("fatal error! pthread cond wait timeout ret[%d]", ret);
                eError = ERR_VDECSOFT_NOBUF;
                pVideoDecData->mWaitReadyFrameFlag = FALSE;
            }
        }
    }
    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
    return eError;
}

static ERRORTYPE VideoSoftDecReturnVDecCompOutputFrameToIdleList(COMP_HANDLETYPE hComponent,
                                                                 int nFrameId)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    VDecSoftCompOutputFrame *pOutFrame = NULL;

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
    VDecSoftCompOutputFrame *pEntry;
    BOOL bFindFlag = FALSE;

    list_for_each_entry(pEntry, &pVideoDecData->mUsedOutFrameList, mList)
    {
        if (pEntry->pFrame->mId == nFrameId) {
            if (!bFindFlag) {
                bFindFlag = TRUE;
                pOutFrame = pEntry;
            } else {
                aloge("fatal error! find frameId[0x%x] again!", pEntry->pFrame->mId);
            }
        }
    }

    if (!bFindFlag) {
        aloge("fatal error! can't find frameId[%d], check code!", nFrameId);
        pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
        return ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    AVFrame *pVdecSoftAVFrame = (AVFrame *)pOutFrame->pFrame->pVdecSoftAVFrame;
    if (pVdecSoftAVFrame) {
        FrameBufferMetaInfo *meta = (FrameBufferMetaInfo *)pVdecSoftAVFrame->opaque;
        meta->is_used = FALSE;
        av_frame_unref(pVdecSoftAVFrame);
        av_frame_free(&pVdecSoftAVFrame);
        pOutFrame->pFrame->pVdecSoftAVFrame = NULL;
    }

    alogv("free id=%d, phy:0x%x, voUseFrame[%d->%d],  BufferPoolUseFrame[%d->%d]", nFrameId,
          pOutFrame->pFrame->VFrame.mPhyAddr[0], pVideoDecData->vdec_ctx.rendered_frames,
          pVideoDecData->vdec_ctx.rendered_frames - 1, pVideoDecData->vdec_ctx.decoded_frames,
          pVideoDecData->vdec_ctx.decoded_frames - 1);

    memset(&pOutFrame->pFrame->VFrame, 0, sizeof(VDEVSOFT_FRAME_S));
    pOutFrame->pFrame->mId = 0;
    pVideoDecData->vdec_ctx.rendered_frames--;
    pVideoDecData->vdec_ctx.decoded_frames--;
    list_move_tail(&pOutFrame->mList, &pVideoDecData->mIdleOutFrameList);

    if (pVideoDecData->mWaitOutFrameFlag) {
        pVideoDecData->mWaitOutFrameFlag = FALSE;
        message_t msg;
        msg.command = VDecComp_OutFrameAvailable;
        put_message(&pVideoDecData->cmd_queue, &msg);
    }
    if (pVideoDecData->mWaitOutFrameFullFlag) {
        int cnt = 0;
        struct list_head *pList;
        list_for_each(pList, &pVideoDecData->mIdleOutFrameList) { cnt++; }
        if (cnt >= pVideoDecData->mFrameNodeNum) {
            pthread_cond_signal(&pVideoDecData->mOutFrameFullCondition);
        }
    }
    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecTunnel_ReturnVDecCompOutputFrame(COMP_HANDLETYPE hComponent,
                                                              int nFrameId)
{
    return VideoSoftDecReturnVDecCompOutputFrameToIdleList(hComponent, nFrameId);
}

ERRORTYPE config_VIDEO_FRAME_INFO_S_by_Vdecsoftframe(VIDEO_FRAME_INFO_S *pFrameInfo,
                                                     VDECSOFT_FRAME_INFO_S *pFrame,
                                                     VIDEOSOFTDECDATATYPE *pVideoDecData)
{
    memset(pFrameInfo, 0, sizeof(VIDEO_FRAME_INFO_S));
    pFrameInfo->mId = pFrame->mId;
    pFrameInfo->VFrame.mWidth = pFrame->VFrame.mWidth;
    pFrameInfo->VFrame.mHeight = pFrame->VFrame.mHeight;
    pFrameInfo->VFrame.mField = VIDEO_FIELD_FRAME;
    pFrameInfo->VFrame.mPixelFormat = pFrame->VFrame.mPixelFormat;
    pFrameInfo->VFrame.mVideoFormat = VIDEO_FORMAT_LINEAR;
    pFrameInfo->VFrame.mCompressMode = COMPRESS_MODE_NONE;

    pFrameInfo->VFrame.mPhyAddr[0] = pFrame->VFrame.mPhyAddr[0];
    pFrameInfo->VFrame.mPhyAddr[1] = pFrame->VFrame.mPhyAddr[1];
    pFrameInfo->VFrame.mPhyAddr[2] = pFrame->VFrame.mPhyAddr[2];
    pFrameInfo->VFrame.mpVirAddr[0] = (unsigned int *)(uintptr_t)pFrame->VFrame.mpVirAddr[0];
    pFrameInfo->VFrame.mpVirAddr[1] = (unsigned int *)(uintptr_t)pFrame->VFrame.mpVirAddr[1];
    pFrameInfo->VFrame.mpVirAddr[2] = (unsigned int *)(uintptr_t)pFrame->VFrame.mpVirAddr[2];
    pFrameInfo->VFrame.mStride[0] = pFrame->VFrame.mStride[0];
    pFrameInfo->VFrame.mStride[1] = pFrame->VFrame.mStride[1];
    pFrameInfo->VFrame.mStride[2] = pFrame->VFrame.mStride[2];
    pFrameInfo->VFrame.dma_fd[0] = pFrame->VFrame.dma_fd;
    pFrameInfo->VFrame.mOffsetTop = pFrame->VFrame.crop_top;
    pFrameInfo->VFrame.mOffsetBottom = pFrame->VFrame.crop_bottom;
    pFrameInfo->VFrame.mOffsetLeft = pFrame->VFrame.crop_left;
    pFrameInfo->VFrame.mOffsetRight = pFrame->VFrame.crop_right;
    pFrameInfo->VFrame.mpts = pFrame->VFrame.pts;
}

static ERRORTYPE VideoSoftDecTunnel_SendVDecCompOutputFrame(COMP_HANDLETYPE hComponent,
                                                            VDecSoftCompOutputFrame *pOutFrame)
{
    ERRORTYPE eError;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    ERRORTYPE omxRet;
    int releaseRet;
    COMP_BUFFERHEADERTYPE obh;
    obh.nOutputPortIndex = pVideoDecData->sOutPortTunnelInfo.nPortIndex;
    obh.nInputPortIndex = pVideoDecData->sOutPortTunnelInfo.nTunnelPortIndex;
    VIDEO_FRAME_INFO_S stFrameInfo;
    config_VIDEO_FRAME_INFO_S_by_Vdecsoftframe(&stFrameInfo, pOutFrame->pFrame, pVideoDecData);
    alogv(
        "picId:%d, pixFmt:%d, [%dx%d,%d-%d-%d-%d][0x%x-0x%x-0x%x,%p-%p-%p,%d-%d-%d], "
        "pts: %" PRIu64,
        stFrameInfo.mId, stFrameInfo.VFrame.mPixelFormat, stFrameInfo.VFrame.mWidth,
        stFrameInfo.VFrame.mHeight, stFrameInfo.VFrame.mOffsetTop, stFrameInfo.VFrame.mOffsetBottom,
        stFrameInfo.VFrame.mOffsetLeft, stFrameInfo.VFrame.mOffsetRight,
        stFrameInfo.VFrame.mPhyAddr[0], stFrameInfo.VFrame.mPhyAddr[1],
        stFrameInfo.VFrame.mPhyAddr[2], stFrameInfo.VFrame.mpVirAddr[0],
        stFrameInfo.VFrame.mpVirAddr[1], stFrameInfo.VFrame.mpVirAddr[2],
        stFrameInfo.VFrame.mStride[0], stFrameInfo.VFrame.mStride[1], stFrameInfo.VFrame.mStride[2],
        stFrameInfo.VFrame.mpts);
    alogv("VoUseFrameSum[%d->%d]", pVideoDecData->vdec_ctx.rendered_frames,
          pVideoDecData->vdec_ctx.rendered_frames + 1);

    obh.pOutputPortPrivate = (void *)&stFrameInfo;

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
    list_move_tail(&pOutFrame->mList, &pVideoDecData->mUsedOutFrameList);
    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);

    omxRet = COMP_EmptyThisBuffer(pVideoDecData->sOutPortTunnelInfo.hTunnel, &obh);
    if (SUCCESS == omxRet) {
        pVideoDecData->vdec_ctx.rendered_frames++;
        eError = SUCCESS;
    } else {
        int commonErrCode = omxRet & 0x1FFF;
        if (EN_ERR_INCORRECT_STATE_OPERATION == commonErrCode) {
            alogd(
                "Be careful! Soft VDec output frame fail[0x%x], maybe next component status is "
                "Loaded, "
                "return frame!",
                omxRet);
        } else if (EN_ERR_SYS_NOTREADY == commonErrCode) {
            alogv("frame is ignored.");
        } else {
            aloge("fatal error! errCode[0x%x]", omxRet);
        }

        AVFrame *pVdecSoftAVFrame = (AVFrame *)pOutFrame->pFrame->pVdecSoftAVFrame;
        if (pVdecSoftAVFrame) {
            FrameBufferMetaInfo *meta = (FrameBufferMetaInfo *)pVdecSoftAVFrame->opaque;
            meta->is_used = FALSE;
            av_frame_unref(pVdecSoftAVFrame);
            av_frame_free(&pVdecSoftAVFrame);
        }
        memset(&pOutFrame->pFrame->VFrame, 0, sizeof(VDEVSOFT_FRAME_S));
        pOutFrame->pFrame->mId = 0;
        pVideoDecData->vdec_ctx.rendered_frames--;
        pVideoDecData->vdec_ctx.decoded_frames--;
        pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
        list_move_tail(&pOutFrame->mList, &pVideoDecData->mIdleOutFrameList);
        pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
        eError = ERR_VDECSOFT_INCORRECT_STATE_OPERATION;
    }
    return eError;
}

// Not used yet
static ERRORTYPE VideoSoftDecNonTunnel_ReadyVDecCompOutputFrame(COMP_HANDLETYPE hComponent,
                                                                VDecSoftCompOutputFrame *pOutFrame)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
    list_add_tail(&pOutFrame->mList, &pVideoDecData->mReadyOutFrameList);
    if (pVideoDecData->mWaitReadyFrameFlag) {
        pthread_cond_signal(&pVideoDecData->mReadyFrameCondition);
    }
    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);

    return SUCCESS;
}

static ERRORTYPE VideoSoftDecNonTunnel_ReleaseVDecCompOutputFrame(COMP_HANDLETYPE hComponent,
                                                                  VdecSoftOutFrame *pFrame)
{
    ERRORTYPE eError = SUCCESS;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);

    if (!list_empty(&pVideoDecData->mUsedOutFrameList)) {
        int ret;
        int nFindFlag = 0;
        VDecSoftCompOutputFrame *pEntry, *pTmp;

        list_for_each_entry_safe(pEntry, pTmp, &pVideoDecData->mUsedOutFrameList, mList)
        {
            if (pEntry->pFrame->mId == pFrame->pFrameInfo->mId) {
                AVFrame *pVdecSoftAVFrame = (AVFrame *)pFrame->pFrameInfo->pVdecSoftAVFrame;
                if (pVdecSoftAVFrame) {
                    FrameBufferMetaInfo *meta = (FrameBufferMetaInfo *)pVdecSoftAVFrame->opaque;
                    meta->is_used = FALSE;
                    av_frame_unref(pVdecSoftAVFrame);
                    av_frame_free(&pVdecSoftAVFrame);
                    pEntry->pFrame->pVdecSoftAVFrame = NULL;
                }
                memset(&pEntry->pFrame->VFrame, 0, sizeof(VDEVSOFT_FRAME_S));
                pEntry->pFrame->mId = 0;
                pVideoDecData->vdec_ctx.decoded_frames--;
                list_move_tail(&pEntry->mList, &pVideoDecData->mIdleOutFrameList);

                if (pVideoDecData->mWaitOutFrameFlag) {
                    pVideoDecData->mWaitOutFrameFlag = FALSE;
                    message_t msg;
                    msg.command = VDecComp_OutFrameAvailable;
                    put_message(&pVideoDecData->cmd_queue, &msg);
                }
                if (pVideoDecData->mWaitOutFrameFullFlag) {
                    int cnt = 0;
                    struct list_head *pList;
                    list_for_each(pList, &pVideoDecData->mIdleOutFrameList) { cnt++; }
                    if (cnt >= pVideoDecData->mFrameNodeNum) {
                        pthread_cond_signal(&pVideoDecData->mOutFrameFullCondition);
                    }
                }
                nFindFlag = 1;
                eError = SUCCESS;
                break;
            }
        }
        if (0 == nFindFlag) {
            aloge("fatal error! soft vdec frameId[0x%x] is not match UsedOutFrameList",
                  pFrame->pFrameInfo->mId);
            eError = ERR_VDECSOFT_ILLEGAL_PARAM;
        }
    } else {
        aloge("fatal error! soft vdec frameId[0x%x] is not find in UsedOutFrameList",
              pFrame->pFrameInfo->mId);
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
    return eError;
}

static ERRORTYPE ReturnAllSoftVideoStreams_Tunnel_BufferSupplyOutput(COMP_HANDLETYPE hComponent)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    VIDEOSOFTDEC_INPUT_DATA *pInputData = pVideoDecData->pInputData;

    COMP_PARAM_PORTDEFINITIONTYPE *pPortDef =
        &pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX];
    COMP_INTERNAL_TUNNELINFOTYPE *pPortTunnelInfo =
        &pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX];
    COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufferSupplier =
        &pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX];

    int num = 0;
    pthread_mutex_lock(&pInputData->mVbsListLock);
    if (!list_empty(&pInputData->mReadyVbsList)) {
        ERRORTYPE eError;
        COMP_BUFFERHEADERTYPE obh;
        memset(&obh, 0, sizeof(COMP_BUFFERHEADERTYPE));
        DMXPKT_NODE_T *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &pInputData->mReadyVbsList, mList)
        {
            obh.pOutputPortPrivate = (void *)&pEntry->stEncodedStream;
            obh.nInputPortIndex = pPortDef->nPortIndex;
            obh.nOutputPortIndex = pPortTunnelInfo->nTunnelPortIndex;
            eError = COMP_FillThisBuffer(pPortTunnelInfo->hTunnel, &obh);
            if (SUCCESS == eError) {
                list_move_tail(&pEntry->mList, &pInputData->mIdleVbsList);
                num++;
            } else {
                aloge("fatal error! why return encoded stream fail[0x%x]?", eError);
            }
        }
    }
    if (num > 0) {
        alogd(
            "VideSoftDec input thread, Tunnel_BufferSupplyOutput: return [%d]frames when state[%d] "
            "turning to idle!",
            num, pInputData->state);
    }
    pthread_mutex_unlock(&pInputData->mVbsListLock);
    return SUCCESS;
}

static int InitAnnexBConverter(const CodecSpecificInfo *codecInfo, StartCodeType startCodeType,
                               AnnexBConverter *converter)
{
    if (!codecInfo || !converter) return -1;

    uint8_t *pCodecSpecificData = codecInfo->pCodecSpecificData;
    int nCodecSpecificDataLen = codecInfo->nCodecSpecificDataLen;

    // AVCC头验证
    if (nCodecSpecificDataLen < 8 || pCodecSpecificData[0] != 0x01) {
        return -2;
    }

    // 解析AVCC头获取SPS/PPS
    int pos = 0;
    converter->naluLengthSize = (pCodecSpecificData[pos + 4] & 0x03) + 1;
    pos += 5;
    converter->startCodeType = startCodeType;

    // 提取SPS
    uint8_t numSPS = pCodecSpecificData[pos++] & 0x1F;
    if (numSPS == 0) return -3;
    uint16_t spsLength = (pCodecSpecificData[pos] << 8) | pCodecSpecificData[pos + 1];
    pos += 2;
    uint8_t *spsData = pCodecSpecificData + pos;
    pos += spsLength;

    // 提取PPS
    uint8_t numPPS = pCodecSpecificData[pos++];
    if (numPPS == 0) return -4;
    uint16_t ppsLength = (pCodecSpecificData[pos] << 8) | pCodecSpecificData[pos + 1];
    pos += 2;
    uint8_t *ppsData = pCodecSpecificData + pos;
    pos += ppsLength;

    // 准备SPS/PPS数据块
    converter->annexBHeaderLen = (startCodeType == START_CODE_3_BYTE ? 3 : 4) + spsLength +
                                 (startCodeType == START_CODE_3_BYTE ? 3 : 4) + ppsLength;
    converter->annexBHeader = (uint8_t *)malloc(converter->annexBHeaderLen);
    if (!converter->annexBHeader) return -5;

    // 初始化缓冲区
    converter->bufferSize = 1024 * 20; //min
    converter->buffer = (uint8_t *)malloc(converter->bufferSize);
    if (!converter->buffer) {
        free(converter->annexBHeader);
        converter->annexBHeader = NULL;
        return -6;
    }
    converter->bufferInitialized = TRUE;

    int offset = 0;
    // SPS起始码
    if (startCodeType == START_CODE_3_BYTE) {
        memcpy(converter->annexBHeader + offset, "\x00\x00\x01", 3);
        offset += 3;
    } else {
        memcpy(converter->annexBHeader + offset, "\x00\x00\x00\x01", 4);
        offset += 4;
    }
    // SPS数据
    memcpy(converter->annexBHeader + offset, spsData, spsLength);
    offset += spsLength;
    // PPS起始码
    if (startCodeType == START_CODE_3_BYTE) {
        memcpy(converter->annexBHeader + offset, "\x00\x00\x01", 3);
        offset += 3;
    } else {
        memcpy(converter->annexBHeader + offset, "\x00\x00\x00\x01", 4);
        offset += 4;
    }
    // PPS数据
    memcpy(converter->annexBHeader + offset, ppsData, ppsLength);

    return 0;
}

static uint8_t *AllocateFromBuffer(AnnexBConverter *converter, int size);

static int ConvertAvccToAnnexB(const AnnexBConverter *converter, const StreamData *streamData,
                               uint8_t **combinedAnnexB, int *totalAnnexBLen,
                               BOOL bInsertSpsPpsBeforeKeyFrame)
{
    if (!converter || !streamData || !combinedAnnexB || !totalAnnexBLen) {
        return -1;
    }

    uint8_t *videoData = streamData->pBuffer;
    int videoLen = streamData->nFilledLen;
    int videoPos = 0;

    int maxAnnexBLen = videoLen * 2;  // 预估最大长度

    uint8_t *annexBData = AllocateFromBuffer((AnnexBConverter *)converter, maxAnnexBLen);
    if (!annexBData) {
        aloge("Failed to allocate %d bytes from buffer", maxAnnexBLen);
        return -2;
    }

    int annexBPos = 0;

    // 遍历所有NALU
    while (videoPos + converter->naluLengthSize <= videoLen) {
        // 读取NALU长度
        uint32_t naluLen = 0;
        if (converter->naluLengthSize == 4) {
            naluLen = (videoData[videoPos] << 24) | (videoData[videoPos + 1] << 16) |
                      (videoData[videoPos + 2] << 8) | videoData[videoPos + 3];
        } else if (converter->naluLengthSize == 2) {
            naluLen = (videoData[videoPos] << 8) | videoData[videoPos + 1];
        } else {
            naluLen = videoData[videoPos];
        }
        videoPos += converter->naluLengthSize;

        // 验证NALU长度
        if (naluLen == 0 || videoPos + naluLen > videoLen) {
            return -3;
        }

        // 获取NALU类型
        uint8_t nalType = videoData[videoPos] & 0x1F;
        BOOL isIDR = (nalType == NALU_TYPE_IDR);

        // 检查是否需要插入SPS/PPS
        if (bInsertSpsPpsBeforeKeyFrame && isIDR) {
            if (annexBPos + converter->annexBHeaderLen > maxAnnexBLen) {
                return -4;
            }
            memcpy(annexBData + annexBPos, converter->annexBHeader, converter->annexBHeaderLen);
            annexBPos += converter->annexBHeaderLen;
        }

        // 添加起始码和NALU数据
        int startCodeLen = (converter->startCodeType == START_CODE_3_BYTE) ? 3 : 4;
        if (annexBPos + startCodeLen + naluLen > maxAnnexBLen) {
            return -5;
        }

        // 写入起始码
        if (converter->startCodeType == START_CODE_3_BYTE) {
            memcpy(annexBData + annexBPos, "\x00\x00\x01", 3);
        } else {
            memcpy(annexBData + annexBPos, "\x00\x00\x00\x01", 4);
        }

        // 写入NALU数据
        memcpy(annexBData + annexBPos + startCodeLen, videoData + videoPos, naluLen);
        annexBPos += startCodeLen + naluLen;
        videoPos += naluLen;
    }

    *combinedAnnexB = annexBData;
    *totalAnnexBLen = annexBPos;
    return 0;
}

static int ExpandBuffer(AnnexBConverter *converter, int requiredSize)
{
    if (!converter || !converter->bufferInitialized) {
        return -1;
    }

    uint8_t *newBuffer = (uint8_t *)malloc(requiredSize);
    if (!newBuffer) {
        return -2;
    }

    if (converter->buffer) {
        free(converter->buffer);
    }

    converter->buffer = newBuffer;
    converter->bufferSize = requiredSize;

    alogv("Buffer expanded to %d bytes", requiredSize);
    return 0;
}

static uint8_t *AllocateFromBuffer(AnnexBConverter *converter, int size)
{
    if (!converter || !converter->bufferInitialized || !converter->buffer) {
        return NULL;
    }

    if (size > converter->bufferSize) {
        if (ExpandBuffer(converter, size) != 0) {
            return NULL;
        }
    }

    return converter->buffer;
}

void FreeAnnexBConverter(AnnexBConverter *converter)
{
    if (converter) {
        if (converter->annexBHeader) {
            free(converter->annexBHeader);
            converter->annexBHeader = NULL;
        }

        // 释放缓冲区
        if (converter->buffer) {
            free(converter->buffer);
            converter->buffer = NULL;
        }

        converter->annexBHeaderLen = 0;
        converter->naluLengthSize = 0;
        converter->bufferSize = 0;
        converter->bufferInitialized = FALSE;
    }
}

static ERRORTYPE SendAllVideoStreamsToVencLib_Tunnel_BufferSupplyOutput(COMP_HANDLETYPE hComponent)
{
    ERRORTYPE eError;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    VIDEOSOFTDEC_INPUT_DATA *pInputData = pVideoDecData->pInputData;

    COMP_PARAM_PORTDEFINITIONTYPE *pPortDef =
        &pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX];
    COMP_INTERNAL_TUNNELINFOTYPE *pPortTunnelInfo =
        &pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX];
    COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufferSupplier =
        &pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX];

    pthread_mutex_lock(&pInputData->mVbsListLock);
    if (!list_empty(&pInputData->mReadyVbsList)) {
        int ret;
        COMP_BUFFERHEADERTYPE obh;
        memset(&obh, 0, sizeof(obh));
        DMXPKT_NODE_T *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &pInputData->mReadyVbsList, mList)
        {
            if (pVideoDecData->vdec_ctx.decoded_frames >= MAX_CANUSE_VDECSOFT_FRAME_SUM) {
                alogv("BUFFERPOLL FULL");
                eError = ERR_VDECSOFT_BUF_FULL;
                goto ToVencLib_END;
            }
            pthread_mutex_lock(&pVideoDecData->mVbsInputMutex);
            EncodedStream *pStream = &pEntry->stEncodedStream;
            AVPacket *pPacket = pVideoDecData->vdec_ctx.pPacket;
            StreamData streamData = {.pBuffer = pStream->pBuffer,
                                     .nFilledLen = pStream->nFilledLen};

            uint8_t *combinedAnnexBHead = NULL, *combinedAnnexB = NULL;
            int totalAnnexBLen = 0;

            int need_changed_annexb = 0;
            if (memcmp(pStream->pBuffer, "\x00\x00\x00\x01", 4) == 0 ||
                memcmp(pStream->pBuffer, "\x00\x00\x01", 3) == 0) {
                need_changed_annexb = 0;
            } else {
                need_changed_annexb = 1;
            }

            if (need_changed_annexb) {
                if (ConvertAvccToAnnexB(&pVideoDecData->converter, &streamData, &combinedAnnexB,
                                        &totalAnnexBLen, TRUE) != 0) {
                    aloge("ConvertAvccToAnnexB fail");
                }
                combinedAnnexBHead = combinedAnnexB;
            } else {
                combinedAnnexBHead = combinedAnnexB = pStream->pBuffer;
                totalAnnexBLen = pStream->nFilledLen;
            }

        TRY_PARSE2:;
            int64_t RealTimeStamp = 0;
            if (pVideoDecData->vdec_ctx.parser->pts != AV_NOPTS_VALUE) {
                RealTimeStamp = pVideoDecData->vdec_ctx.parser->pts;
            }
            int parse_len =
                av_parser_parse2(pVideoDecData->vdec_ctx.parser, pVideoDecData->vdec_ctx.pCodecCtx,
                                 &pPacket->data, &pPacket->size, combinedAnnexB, totalAnnexBLen,
                                 pStream->nTimeStamp, AV_NOPTS_VALUE, 0);

            if (parse_len < 0) {
                aloge("Error parsing ret: %s", av_err2str(parse_len));
                pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);
                eError = FAILURE;
                goto ToVencLib_END;
            } else if (pPacket->size > 0) {
                pPacket->pts = RealTimeStamp;
                pthread_mutex_lock(&pVideoDecData->vdecCtxLock);
                ret = avcodec_send_packet(pVideoDecData->vdec_ctx.pCodecCtx, pPacket);
                av_packet_unref(pPacket);
                pthread_mutex_unlock(&pVideoDecData->vdecCtxLock);
                if (ret < 0) {
                    aloge("Error send packet data: %s", av_err2str(ret));
                    eError = FAILURE;
                }
                if (pVideoDecData->vdec_ctx.decoded_frames >= MAX_CANUSE_VDECSOFT_FRAME_SUM) {
                    aloge("decoded_frames pool full!");
                } else {
                    eError = GetVencLib_Tunnel_BufferSupplyOutput(hComponent);
                }
            } else {
                eError = ERR_VDECSOFT_BUF_EMPTY;
            }

            if (totalAnnexBLen - parse_len > 0) {
                combinedAnnexB = combinedAnnexB + parse_len;
                totalAnnexBLen = totalAnnexBLen - parse_len;
                goto TRY_PARSE2;
            }

            pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);

            // return video stream
            obh.pOutputPortPrivate = (void *)&pEntry->stEncodedStream;
            obh.nInputPortIndex = pPortDef->nPortIndex;
            obh.nOutputPortIndex = pPortTunnelInfo->nTunnelPortIndex;
            eError = COMP_FillThisBuffer(pPortTunnelInfo->hTunnel, &obh);
            if (eError != SUCCESS) {
                aloge("fatal error! why return video stream fail[0x%x]?", eError);
            }
            list_move_tail(&pEntry->mList, &pInputData->mIdleVbsList);
        }
        eError = SUCCESS;
    }

ToVencLib_END:
    pthread_mutex_unlock(&pInputData->mVbsListLock);

    return eError;
}

static ERRORTYPE vdecSoft_get_frame(COMP_HANDLETYPE hComponent, VDecSoftCompOutputFrame *pOutFrame)
{
    ERRORTYPE eError = SUCCESS;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    if (!pVideoDecData->vdec_ctx.pCodecCtx) {
        aloge("decoder not initialized");
        return ERR_VDECSOFT_SYS_NOTREADY;
    }

    if (pVideoDecData->vdec_ctx.decoded_frames >= MAX_CANUSE_VDECSOFT_FRAME_SUM) {
        return ERR_VDECSOFT_BUSY;
    }

    AVFrame *pVdecSoftAVFrame = av_frame_alloc();
    if (!pVdecSoftAVFrame) {
        aloge("Frame allocation failed");
        return ERR_VDECSOFT_NOMEM;
    }

    pthread_mutex_lock(&pVideoDecData->vdecCtxLock);
    int ret = avcodec_receive_frame(pVideoDecData->vdec_ctx.pCodecCtx, pVdecSoftAVFrame);
    pthread_mutex_unlock(&pVideoDecData->vdecCtxLock);

    if (ret < 0) {
        eError = ERR_VDECSOFT_BUF_EMPTY;
        if (ret == AVERROR(EAGAIN)) {
            alogv("Decoder needs more data (EAGAIN)");
        } else if (ret == AVERROR_EOF) {
            alogv("End of stream (EOF)");
        } else {
            aloge("Decoding error: %s", av_err2str(ret));
            eError = ERR_VDECSOFT_BUSY;
        }
        av_frame_unref(pVdecSoftAVFrame);
        av_frame_free(&pVdecSoftAVFrame);
        return eError;
    }

    enum AVPixelFormat swsFormat = AV_PIX_FMT_YUV420P;
    if (pVideoDecData->mChnAttr.mOutputPixelFormat == MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
        swsFormat = AV_PIX_FMT_NV21;
    } else if (pVideoDecData->mChnAttr.mOutputPixelFormat == MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420) {
        swsFormat = AV_PIX_FMT_NV12;
    } else if (pVideoDecData->mChnAttr.mOutputPixelFormat == MM_PIXEL_FORMAT_YUV_PLANAR_420) {
        swsFormat = AV_PIX_FMT_YUV420P;
    }

    if (pVdecSoftAVFrame->format != AV_PIX_FMT_YUVJ420P && pVdecSoftAVFrame->format != swsFormat) {
        struct SwsContext *sws_ctx =
            sws_getContext(pVdecSoftAVFrame->width, pVdecSoftAVFrame->height,
                           pVdecSoftAVFrame->format, pVdecSoftAVFrame->width,
                           pVdecSoftAVFrame->height, swsFormat, SWS_BILINEAR, NULL, NULL, NULL);
        if (!sws_ctx) {
            aloge("sws_ctx  get fail!");
            av_frame_unref(pVdecSoftAVFrame);
            av_frame_free(&pVdecSoftAVFrame);
            return ERR_VDECSOFT_UNEXIST;
        }

        AVFrame *convert_frame = av_frame_alloc();
        if (!convert_frame) {
            aloge("convert_frame malloc fail!");
            sws_freeContext(sws_ctx);
            av_frame_unref(pVdecSoftAVFrame);
            av_frame_free(&pVdecSoftAVFrame);
            return ERR_VDECSOFT_NOMEM;
        }

        convert_frame->format = swsFormat;
        convert_frame->width = pVdecSoftAVFrame->width;
        convert_frame->height = pVdecSoftAVFrame->height;
        convert_frame->coded_picture_number = pVdecSoftAVFrame->coded_picture_number;
        convert_frame->pts = pVdecSoftAVFrame->pts;
        convert_frame->pkt_dts = pVdecSoftAVFrame->pkt_dts;
        convert_frame->crop_top = pVdecSoftAVFrame->crop_top;
        convert_frame->crop_bottom = pVdecSoftAVFrame->crop_bottom;
        convert_frame->crop_left = pVdecSoftAVFrame->crop_left;
        convert_frame->crop_right = pVdecSoftAVFrame->crop_right;
        convert_frame->coded_picture_number = pVdecSoftAVFrame->coded_picture_number;
        if (allocate_frame_buffer(pVideoDecData->vdec_ctx.pCodecCtx, convert_frame, 0) < 0) {
            aloge("custom convert_frame get buffer fail!");
            sws_freeContext(sws_ctx);
            av_frame_unref(pVdecSoftAVFrame);
            av_frame_free(&pVdecSoftAVFrame);
            av_frame_free(&convert_frame);
            return ERR_VDECSOFT_NOMEM;
        }

        if (sws_scale(sws_ctx, (const uint8_t *const *)pVdecSoftAVFrame->data,
                      pVdecSoftAVFrame->linesize, 0, pVdecSoftAVFrame->height, convert_frame->data,
                      convert_frame->linesize) <= 0) {
            aloge("sws scale fail");
            sws_freeContext(sws_ctx);
            av_frame_unref(pVdecSoftAVFrame);
            av_frame_free(&pVdecSoftAVFrame);
            av_frame_free(&convert_frame);
            return ERR_VDECSOFT_NOMEM;
        }

        sws_freeContext(sws_ctx);
        av_frame_unref(pVdecSoftAVFrame);
        av_frame_free(&pVdecSoftAVFrame);
        pVdecSoftAVFrame = convert_frame;
    }

    VDECSOFT_FRAME_INFO_S *pFrameInfo = pOutFrame->pFrame;
    FrameBufferMetaInfo *meta = (FrameBufferMetaInfo *)pVdecSoftAVFrame->opaque;
    DecodedFrame *frame = (DecodedFrame *)meta->frame_buffer;

    switch (pVdecSoftAVFrame->format) {
    case AV_PIX_FMT_YUV420P:
        pFrameInfo->VFrame.mPixelFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
        break;

    case AV_PIX_FMT_YUVJ420P:
        pFrameInfo->VFrame.mPixelFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
        break;

    case AV_PIX_FMT_NV12:
        pFrameInfo->VFrame.mPixelFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
        break;

    case AV_PIX_FMT_NV21:
        pFrameInfo->VFrame.mPixelFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        break;

    default:
        aloge("Unsupported pixel format: %d (%s)", pVdecSoftAVFrame->format,
              av_get_pix_fmt_name(pVdecSoftAVFrame->format));
        av_frame_free(&pVdecSoftAVFrame);
        return ERR_VDECSOFT_NOT_SUPPORT;
    }

    for (int i = 0; i < 3; i++) {
        pFrameInfo->VFrame.mStride[i] = pVdecSoftAVFrame->linesize[i];
    }

    if (pVdecSoftAVFrame->format == AV_PIX_FMT_YUV420P ||
        pVdecSoftAVFrame->format == AV_PIX_FMT_YUVJ420P) {
        pFrameInfo->VFrame.mPhyAddr[0] = meta->physical_addr;
        pFrameInfo->VFrame.mPhyAddr[1] = meta->physical_addr + frame->width * frame->height;
        pFrameInfo->VFrame.mPhyAddr[2] =
            pFrameInfo->VFrame.mPhyAddr[1] + (frame->width * frame->height / 4);
    } else if (pVdecSoftAVFrame->format == AV_PIX_FMT_NV12 ||
               pVdecSoftAVFrame->format == AV_PIX_FMT_NV21) {
        pFrameInfo->VFrame.mPhyAddr[0] = meta->physical_addr;
        pFrameInfo->VFrame.mPhyAddr[1] = meta->physical_addr + frame->width * frame->height;
        pFrameInfo->VFrame.mPhyAddr[2] = 0;
    }

    pFrameInfo->VFrame.mpVirAddr[0] = (unsigned int *)(uintptr_t)pVdecSoftAVFrame->data[0];
    pFrameInfo->VFrame.mpVirAddr[1] = (unsigned int *)(uintptr_t)pVdecSoftAVFrame->data[1];
    pFrameInfo->VFrame.mpVirAddr[2] = (unsigned int *)(uintptr_t)pVdecSoftAVFrame->data[2];

    pFrameInfo->VFrame.crop_top = pVdecSoftAVFrame->crop_top;
    // pFrameInfo->VFrame.crop_bottom = pVdecSoftAVFrame->crop_bottom;
    pFrameInfo->VFrame.crop_bottom = pVdecSoftAVFrame->height;
    pFrameInfo->VFrame.crop_left = pVdecSoftAVFrame->crop_left;
    // pFrameInfo->VFrame.crop_right = pVdecSoftAVFrame->crop_right;
    pFrameInfo->VFrame.crop_right = pVdecSoftAVFrame->width;
    pFrameInfo->VFrame.pts = pVdecSoftAVFrame->pts;

    pFrameInfo->VFrame.mWidth = frame->width;
    pFrameInfo->VFrame.mHeight = frame->height;
    pFrameInfo->VFrame.mField = VIDEO_FIELD_FRAME;
    pFrameInfo->pVdecSoftAVFrame = pVdecSoftAVFrame;
    // pFrameInfo->mId = pVdecSoftAVFrame->coded_picture_number;
    pFrameInfo->mId = pVideoDecData->vdec_ctx.activeFrameIndex;
    pFrameInfo->VFrame.dma_fd = AW_MPI_SYS_MmzGetBufferFd(pFrameInfo->VFrame.mpVirAddr[0]);

    if (pVideoDecData->vdec_ctx.activeFrameIndex >= MAX_VDECSOFT_BUFFERPOLL_FRAME_SUM - 1) {
        pVideoDecData->vdec_ctx.activeFrameIndex = 0;
    } else {
        pVideoDecData->vdec_ctx.activeFrameIndex++;
    }

    alogv("Decoded frame width:%d, height:%d, stride: Y=%d, U=%d, V=%d", pFrameInfo->VFrame.mWidth,
          pFrameInfo->VFrame.mHeight, pFrameInfo->VFrame.mStride[0], pFrameInfo->VFrame.mStride[1],
          pFrameInfo->VFrame.mStride[2]);

    alogv(
        "decoded frame id:%d, buff mId:%d, phy:0x%x, VoFrameUseSum:%d, "
        "BufferPoolUseFrame:[%d->%d], "
        "pts: %" PRIu64,
        pVdecSoftAVFrame->coded_picture_number, pFrameInfo->mId, meta->physical_addr,
        pVideoDecData->vdec_ctx.rendered_frames, pVideoDecData->vdec_ctx.decoded_frames,
        pVideoDecData->vdec_ctx.decoded_frames + 1, pFrameInfo->VFrame.pts);

    AW_MPI_SYS_MmzFlushCache(meta->physical_addr, meta->virtual_addr, meta->size);
    pVideoDecData->vdec_ctx.decoded_frames++;

    FrameBufferPool *pool = (FrameBufferPool *)meta->pool_handle;
    pthread_mutex_lock(&pool->lock);
    meta->is_used = TRUE;
    pthread_mutex_unlock(&pool->lock);

    return eError;
}

static ERRORTYPE GetVencLib_Tunnel_BufferSupplyOutput(COMP_HANDLETYPE hComponent)
{
    ERRORTYPE eError = SUCCESS;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);

    if (list_empty(&pVideoDecData->mIdleOutFrameList)) {
        aloge("fatal error! idle out frame list is empty, wait");
        VDecSoftCompOutputFrame *pNewNode = malloc(sizeof(VDecSoftCompOutputFrame));
        if (NULL == pNewNode) {
            aloge("fatal error! malloc fail! turn to stateInvalid!");
            pVideoDecData->pCallbacks->EventHandler(pVideoDecData->hSelf, pVideoDecData->pAppData,
                                                    COMP_EventError, ERR_VDECSOFT_NOMEM, 0, NULL);
            pVideoDecData->state = COMP_StateInvalid;
            pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
            return ERR_VDECSOFT_NOMEM;
        }
        list_add_tail(&pNewNode->mList, &pVideoDecData->mIdleOutFrameList);
        pVideoDecData->mFrameNodeNum++;
    }

    VDecSoftCompOutputFrame *pOutFrame =
        list_first_entry(&pVideoDecData->mIdleOutFrameList, VDecSoftCompOutputFrame, mList);

    eError = vdecSoft_get_frame(pVideoDecData->hSelf, pOutFrame);
    if (SUCCESS == eError) {
        list_move_tail(&pOutFrame->mList, &pVideoDecData->mReadyOutFrameList);
    }

    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
    return eError;
}

static ERRORTYPE VideoSoftDecSetMPPChannelInfo(COMP_HANDLETYPE hComponent, MPP_CHN_S *pChn)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    copy_MPP_CHN_S(&pVideoDecData->mMppChnInfo, pChn);
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecGetMPPChannelInfo(COMP_HANDLETYPE hComponent, MPP_CHN_S *pChn)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    copy_MPP_CHN_S(pChn, &pVideoDecData->mMppChnInfo);
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecSetPortDefinition(PARAM_IN COMP_HANDLETYPE hComponent,
                                               PARAM_IN COMP_PARAM_PORTDEFINITIONTYPE *pPortDef)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    if (pPortDef->nPortIndex == pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex)
        memcpy(&pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX], pPortDef,
               sizeof(COMP_PARAM_PORTDEFINITIONTYPE));
    else if (pPortDef->nPortIndex ==
             pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK].nPortIndex)
        memcpy(&pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK], pPortDef,
               sizeof(COMP_PARAM_PORTDEFINITIONTYPE));
    else if (pPortDef->nPortIndex == pVideoDecData->sOutPortDef.nPortIndex)
        memcpy(&pVideoDecData->sOutPortDef, pPortDef, sizeof(COMP_PARAM_PORTDEFINITIONTYPE));
    else
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;

    return eError;
}

static ERRORTYPE VideoSoftDecGetPortDefinition(PARAM_IN COMP_HANDLETYPE hComponent,
                                               PARAM_INOUT COMP_PARAM_PORTDEFINITIONTYPE *pPortDef)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    if (pPortDef->nPortIndex == pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex)
        memcpy(pPortDef, &pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX],
               sizeof(COMP_PARAM_PORTDEFINITIONTYPE));
    else if (pPortDef->nPortIndex == pVideoDecData->sOutPortDef.nPortIndex)
        memcpy(pPortDef, &pVideoDecData->sOutPortDef, sizeof(COMP_PARAM_PORTDEFINITIONTYPE));
    else if (pPortDef->nPortIndex ==
             pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK].nPortIndex)
        memcpy(pPortDef, &pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK],
               sizeof(COMP_PARAM_PORTDEFINITIONTYPE));
    else
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;

    return eError;
}

static ERRORTYPE VideoSoftDecSetCompBufferSupplier(
    PARAM_IN COMP_HANDLETYPE hComponent, PARAM_IN COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufSupplier)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    // find nPortIndex
    BOOL bFindFlag = FALSE;
    for (int i = 0; i < MAX_VDECSOFTODER_PORTS; i++) {
        if (pVideoDecData->sPortBufSupplier[i].nPortIndex == pPortBufSupplier->nPortIndex) {
            bFindFlag = TRUE;
            memcpy(&pVideoDecData->sPortBufSupplier[i], pPortBufSupplier,
                   sizeof(COMP_PARAM_BUFFERSUPPLIERTYPE));
            break;
        }
    }

    if (bFindFlag) {
        eError = SUCCESS;
    } else {
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    return eError;
}

static ERRORTYPE VideoSoftDecGetCompBufferSupplier(
    PARAM_IN COMP_HANDLETYPE hComponent,
    PARAM_INOUT COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufSupplier)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    // find nPortIndex
    BOOL bFindFlag = FALSE;
    for (int i = 0; i < MAX_VDECSOFTODER_PORTS; i++) {
        if (pVideoDecData->sPortBufSupplier[i].nPortIndex == pPortBufSupplier->nPortIndex) {
            bFindFlag = TRUE;
            memcpy(pPortBufSupplier, &pVideoDecData->sPortBufSupplier[i],
                   sizeof(COMP_PARAM_BUFFERSUPPLIERTYPE));
            break;
        }
    }

    if (bFindFlag) {
        eError = SUCCESS;
    } else {
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    return eError;
}

static ERRORTYPE VideoSoftDecSetChnAttr(COMP_HANDLETYPE hComponent, VDECSOFT_CHN_ATTR_S *pChnAttr)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    if (pChnAttr->mType != PT_H264 && pChnAttr->mType != PT_H265) {
        aloge("Unsupported codec type: %d", pChnAttr->mType);
        return ERR_VDECSOFT_NOT_SUPPORT;
    }

    memcpy(&pVideoDecData->mChnAttr, pChnAttr, sizeof(VDECSOFT_CHN_ATTR_S));
    if (pVideoDecData->vdec_ctx.pCodecCtx != NULL &&
        pVideoDecData->vdec_ctx.pCodecCtx->opaque != NULL) {
        FrameBufferPool *pool = (FrameBufferPool *)pVideoDecData->vdec_ctx.pCodecCtx->opaque;
        pool->use_pool = pVideoDecData->mChnAttr.useBufferPoll;
    }
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecGetChnAttr(COMP_HANDLETYPE hComponent, VDECSOFT_CHN_ATTR_S *pChnAttr)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    memcpy(pChnAttr, &pVideoDecData->mChnAttr, sizeof(VDECSOFT_CHN_ATTR_S));
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecResetChannel(COMP_HANDLETYPE hComponent)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);

    if (currentState != COMP_StateIdle) {
        aloge("fatal error! must reset channel in stateIdle!");
        return ERR_VDECSOFT_NOT_PERM;
    }

    int cnt;
    struct list_head *pList;
    alogd("wait Soft VDec idleOutFrameList full");
    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
    pVideoDecData->mWaitOutFrameFullFlag = TRUE;
    // wait all outFrame return.
    while (1) {
        cnt = 0;
        list_for_each(pList, &pVideoDecData->mIdleOutFrameList) { cnt++; }
        if (cnt < pVideoDecData->mFrameNodeNum) {
            alogd("wait idleOutFrameList [%d]nodes to home", pVideoDecData->mFrameNodeNum - cnt);
            pthread_cond_wait(&pVideoDecData->mOutFrameFullCondition,
                              &pVideoDecData->mOutFrameListMutex);
        } else {
            break;
        }
    }
    pVideoDecData->mWaitOutFrameFullFlag = FALSE;

    if (pVideoDecData->vdec_ctx.pCodecCtx) {
        avcodec_flush_buffers(pVideoDecData->vdec_ctx.pCodecCtx);
        pVideoDecData->vdec_ctx.decoded_frames = 0;
    }

    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);

    alogd("wait Soft VDec idleOutFrameList full done");
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecReleaseFrame(COMP_HANDLETYPE hComponent, VdecSoftOutFrame *pFrame)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    if (!hComponent || !pFrame || !pFrame->pFrameInfo) {
        aloge("Illegal parameters");
        return ERR_VDECSOFT_NULL_PTR;
    }

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);

    if (currentState != COMP_StateIdle && currentState != COMP_StateExecuting &&
        currentState != COMP_StatePause) {
        alogw("call getStream in wrong state[0x%x]", currentState);
        return ERR_VDECSOFT_NOT_PERM;
    }

    if (pVideoDecData->mOutputPortTunnelFlag) {
        aloge("fatal error! can't call releaseFrame() in tunnel mode!");
        return ERR_VDECSOFT_NOT_PERM;
    }

    eError = VideoSoftDecNonTunnel_ReleaseVDecCompOutputFrame(hComponent, pFrame);
    return eError;
}

static ERRORTYPE VideoSoftDecSeek(COMP_HANDLETYPE hComponent)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
    if (pVideoDecData->vdec_ctx.pCodecCtx) {
        avcodec_flush_buffers(pVideoDecData->vdec_ctx.pCodecCtx);
        alogd("VideoSoftDecSeek: flushed FFmpeg decoder buffers");
    }
    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);

    pVideoDecData->mbEof = FALSE;

    return SUCCESS;
}

static ERRORTYPE VideoSoftDecSetStreamEof(PARAM_IN COMP_HANDLETYPE hComponent)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    pVideoDecData->priv_flag |= CDX_comp_PRIV_FLAGS_STREAMEOF;
    message_t msg;
    msg.command = VDecComp_VbsAvailable;
    put_message(&pVideoDecData->cmd_queue, &msg);
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecClearStreamEof(PARAM_IN COMP_HANDLETYPE hComponent)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    pVideoDecData->priv_flag &= ~(CDX_comp_PRIV_FLAGS_STREAMEOF);
    pVideoDecData->mbEof = FALSE;
    return SUCCESS;
}

static ERRORTYPE VideoSoftDecGetFrame(COMP_HANDLETYPE hComponent, VdecSoftOutFrame *pFrame,
                                      PARAM_IN int nMilliSec)
{
    ERRORTYPE eError;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    if (!hComponent || !pFrame || !pFrame->pFrameInfo) {
        aloge("Invalid parameters: hComponent[%p], pFrame[%p]", hComponent, pFrame);
        return ERR_VDECSOFT_NULL_PTR;
    }

    if (!pVideoDecData) {
        aloge("Invalid component private data");
        return ERR_VDECSOFT_NULL_PTR;
    }

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);

    if (currentState != COMP_StateIdle && currentState != COMP_StateExecuting &&
        currentState != COMP_StatePause) {
        alogw("call getStream in wrong state[0x%x]", currentState);
        return ERR_VDECSOFT_NOT_PERM;
    }
    if (pVideoDecData->mOutputPortTunnelFlag) {
        aloge("fatal error! can't call getStream() in tunnel mode!");
        return ERR_VDECSOFT_NOT_PERM;
    }

    eError = VideoSoftDecNonTunnel_GetVDecCompOutputFrame(hComponent, pFrame, nMilliSec);

    return eError;
}

ERRORTYPE VideoSoftDecSetCallbacks(COMP_HANDLETYPE hComponent, COMP_CALLBACKTYPE *pCallbacks,
                                   void *pAppData)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    if (!pVideoDecData) {
        aloge("Invalid component private data");
        return ERR_VDECSOFT_NULL_PTR;
    }

    pVideoDecData->pCallbacks = pCallbacks;
    pVideoDecData->pAppData = pAppData;

    return SUCCESS;
}

ERRORTYPE VideoSoftDecSendCommand(COMP_HANDLETYPE hComponent, COMP_COMMANDTYPE Cmd,
                                  unsigned int nParam1, void *pCmdData)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);

    if (currentState == COMP_StateInvalid) {
        aloge("call getStream in wrong state[0x%x]", currentState);
        return ERR_VDECSOFT_INVALIDSTATE;
    }

    message_t msg;
    CompInternalMsgType eCmd;

    switch (Cmd) {
    case COMP_CommandStateSet:
        eCmd = SetState;
        break;

    default:
        return ERR_VDECSOFT_NOT_SUPPORT;
    }

    msg.command = eCmd;
    msg.para0 = nParam1;
    put_message(&pVideoDecData->cmd_queue, &msg);

    return SUCCESS;
}

ERRORTYPE VideoSoftDecGetConfig(COMP_HANDLETYPE hComponent, COMP_INDEXTYPE nIndex,
                                void *pComponentConfigStructure)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate;
    ERRORTYPE eError = SUCCESS;

    switch (nIndex) {
    case COMP_IndexVendorMPPChannelInfo: {
        eError = VideoSoftDecGetMPPChannelInfo(hComponent, (MPP_CHN_S *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexParamPortDefinition: {
        eError = VideoSoftDecGetPortDefinition(
            hComponent, (COMP_PARAM_PORTDEFINITIONTYPE *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexParamCompBufferSupplier: {
        eError = VideoSoftDecGetCompBufferSupplier(
            hComponent, (COMP_PARAM_BUFFERSUPPLIERTYPE *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexVendorVdecChnAttr: {
        eError =
            VideoSoftDecGetChnAttr(hComponent, (VDECSOFT_CHN_ATTR_S *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexVendorVdecGetFrame: {
        VdecSoftOutFrame *pFrame = (VdecSoftOutFrame *)pComponentConfigStructure;
        eError = VideoSoftDecGetFrame(hComponent, pFrame, pFrame->nMilliSec);
        break;
    }
    default: {
        aloge("fatal error! unknown nIndex[0x%x] in state[%d]", nIndex,
              get_Component_currentState(pVideoDecData));
        eError = ERR_VDECSOFT_NOT_SUPPORT;
        break;
    }
    }

    return eError;
}

ERRORTYPE VideoSoftDecSetConfig(COMP_HANDLETYPE hComponent, COMP_INDEXTYPE nIndex,
                                void *pComponentConfigStructure)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate;
    ERRORTYPE eError = SUCCESS;

    switch (nIndex) {
    case COMP_IndexParamPortDefinition: {
        eError = VideoSoftDecSetPortDefinition(
            hComponent, (COMP_PARAM_PORTDEFINITIONTYPE *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexParamCompBufferSupplier: {
        eError = VideoSoftDecSetCompBufferSupplier(
            hComponent, (COMP_PARAM_BUFFERSUPPLIERTYPE *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexVendorMPPChannelInfo: {
        eError = VideoSoftDecSetMPPChannelInfo(hComponent, (MPP_CHN_S *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexVendorVdecChnAttr: {
        eError =
            VideoSoftDecSetChnAttr(hComponent, (VDECSOFT_CHN_ATTR_S *)pComponentConfigStructure);
        break;
    }
    case COMP_IndexVendorVdecResetChannel: {
        eError = VideoSoftDecResetChannel(hComponent);
        break;
    }
    case COMP_IndexVendorVdecReleaseFrame: {
        VdecSoftOutFrame *pFrame = (VdecSoftOutFrame *)pComponentConfigStructure;
        eError = VideoSoftDecReleaseFrame(hComponent, pFrame);
        break;
    }
    case COMP_IndexVendorSeekToPosition: {
        eError = VideoSoftDecSeek(hComponent);
        break;
    }
    case COMP_IndexVendorSetStreamEof: {
        eError = VideoSoftDecSetStreamEof(hComponent);
        break;
    }
    case COMP_IndexVendorClearStreamEof: {
        eError = VideoSoftDecClearStreamEof(hComponent);
        break;
    }
    default: {
        aloge("fatal error! unknown nIndex[0x%x] in state[%d]", nIndex,
              get_Component_currentState(pVideoDecData));
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
        break;
    }
    }

    return eError;
}

ERRORTYPE VideoSoftDecGetState(COMP_HANDLETYPE hComponent, COMP_STATETYPE *pState)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);
    *pState = currentState;

    return SUCCESS;
}

ERRORTYPE VideoSoftDecComponentTunnelRequest(COMP_HANDLETYPE hComponent, unsigned int nPort,
                                             COMP_HANDLETYPE hTunneledComp,
                                             unsigned int nTunneledPort,
                                             COMP_TUNNELSETUPTYPE *pTunnelSetup)
{
    ERRORTYPE eError = SUCCESS;
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);

    if (currentState == COMP_StateExecuting) {
        alogw("Be careful! tunnel request may be some danger in StateExecuting");
    } else if (currentState != COMP_StateIdle) {
        aloge("fatal error! tunnel request can't be in state[0x%x]", currentState);
        eError = ERR_VDECSOFT_INCORRECT_STATE_OPERATION;
        goto COMP_CMD_FAIL;
    }

    COMP_PARAM_PORTDEFINITIONTYPE *pPortDef;
    COMP_PARAM_PORTEXTRADEFINITIONTYPE *pPortExtraDef = NULL;
    COMP_INTERNAL_TUNNELINFOTYPE *pPortTunnelInfo;
    COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufSupplier;
    BOOL bFindFlag;
    int i;

    bFindFlag = FALSE;
    for (i = 0; i < MAX_VDECSOFTODER_IN_PORTS; i++) {
        if (pVideoDecData->sInPortDef[i].nPortIndex == nPort) {
            pPortDef = &pVideoDecData->sInPortDef[i];
            pPortExtraDef = &pVideoDecData->sInPortExtraDef[i];
            bFindFlag = TRUE;
            break;
        }
    }
    if (FALSE == bFindFlag) {
        if (pVideoDecData->sOutPortDef.nPortIndex == nPort) {
            pPortDef = &pVideoDecData->sOutPortDef;
            bFindFlag = TRUE;
        }
    }
    if (FALSE == bFindFlag) {
        aloge("fatal error! portIndex[%d] wrong!", nPort);
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
        goto COMP_CMD_FAIL;
    }

    bFindFlag = FALSE;
    for (i = 0; i < MAX_VDECSOFTODER_IN_PORTS; i++) {
        if (pVideoDecData->sInPortTunnelInfo[i].nPortIndex == nPort) {
            pPortTunnelInfo = &pVideoDecData->sInPortTunnelInfo[i];
            bFindFlag = TRUE;
            break;
        }
    }
    if (FALSE == bFindFlag) {
        if (pVideoDecData->sOutPortTunnelInfo.nPortIndex == nPort) {
            pPortTunnelInfo = &pVideoDecData->sOutPortTunnelInfo;
            bFindFlag = TRUE;
        }
    }
    if (FALSE == bFindFlag) {
        aloge("fatal error! portIndex[%d] wrong!", nPort);
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
        goto COMP_CMD_FAIL;
    }

    bFindFlag = FALSE;
    for (i = 0; i < MAX_VDECSOFTODER_PORTS; i++) {
        if (pVideoDecData->sPortBufSupplier[i].nPortIndex == nPort) {
            pPortBufSupplier = &pVideoDecData->sPortBufSupplier[i];
            bFindFlag = TRUE;
            break;
        }
    }
    if (FALSE == bFindFlag) {
        aloge("fatal error! portIndex[%d] wrong!", nPort);
        eError = ERR_VDECSOFT_ILLEGAL_PARAM;
        goto COMP_CMD_FAIL;
    }

    pPortTunnelInfo->nPortIndex = nPort;
    pPortTunnelInfo->hTunnel = hTunneledComp;
    pPortTunnelInfo->nTunnelPortIndex = nTunneledPort;
    pPortTunnelInfo->eTunnelType =
        (pPortDef->eDomain == COMP_PortDomainOther) ? TUNNEL_TYPE_CLOCK : TUNNEL_TYPE_COMMON;
    if (NULL == hTunneledComp && 0 == nTunneledPort && NULL == pTunnelSetup) {
        alogd("omx_core cancel setup tunnel on port[%d]", nPort);
        if (pPortDef->eDir == COMP_DirOutput) {
            pVideoDecData->mOutputPortTunnelFlag = FALSE;
        } else {
            pVideoDecData->mInputPortTunnelFlag = FALSE;
        }
        eError = SUCCESS;
        goto COMP_CMD_FAIL;
    }
    if (pPortDef->eDir == COMP_DirOutput) {
        if (pVideoDecData->mOutputPortTunnelFlag) {
            aloge("VDecSoft_Comp outport already bind, why bind again?!");
            eError = FAILURE;
            goto COMP_CMD_FAIL;
        }
        pTunnelSetup->nTunnelFlags = 0;
        pTunnelSetup->eSupplier = pPortBufSupplier->eBufferSupplier;
        pVideoDecData->mOutputPortTunnelFlag = TRUE;
    } else {
        if (pVideoDecData->mInputPortTunnelFlag) {
            aloge("VDecSoft_Comp inport already bind, why bind again?!");
            eError = FAILURE;
            goto COMP_CMD_FAIL;
        }
        // Check the data compatibility between the ports using one or more GetParameter calls.
        // B checks if its input port is compatible with the output port of component A.
        COMP_PARAM_PORTDEFINITIONTYPE out_port_def;
        out_port_def.nPortIndex = nTunneledPort;
        ((MM_COMPONENTTYPE *)hTunneledComp)
            ->GetConfig(hTunneledComp, COMP_IndexParamPortDefinition, &out_port_def);
        if (out_port_def.eDir != COMP_DirOutput) {
            aloge("fatal error! tunnel port index[%d] direction is not output!", nTunneledPort);
            eError = ERR_VDECSOFT_ILLEGAL_PARAM;
            goto COMP_CMD_FAIL;
        }
        pPortDef->format = out_port_def.format;
        COMP_PARAM_PORTEXTRADEFINITIONTYPE out_port_extra_def;
        memset(&out_port_extra_def, 0, sizeof(COMP_PARAM_PORTEXTRADEFINITIONTYPE));
        out_port_extra_def.nPortIndex = nTunneledPort;
        ((MM_COMPONENTTYPE *)hTunneledComp)
            ->GetConfig(hTunneledComp, COMP_IndexVendorParamPortExtraDefinition,
                        &out_port_extra_def);
        pPortExtraDef->pVendorInfo = out_port_extra_def.pVendorInfo;

        if (pTunnelSetup->eSupplier != pPortBufSupplier->eBufferSupplier) {
            alogw(
                "Low probability! input portIndex[%d] buffer supplier[%d] is not same as output "
                "portIndex[%d] buffer supplier[%d], respect input port decision!",
                nPort, pPortBufSupplier->eBufferSupplier, nTunneledPort, pTunnelSetup->eSupplier);
            COMP_PARAM_BUFFERSUPPLIERTYPE oSupplier;
            oSupplier.nPortIndex = nTunneledPort;
            ((MM_COMPONENTTYPE *)hTunneledComp)
                ->GetConfig(hTunneledComp, COMP_IndexParamCompBufferSupplier, &oSupplier);
            oSupplier.eBufferSupplier = pPortBufSupplier->eBufferSupplier;
            ((MM_COMPONENTTYPE *)hTunneledComp)
                ->SetConfig(hTunneledComp, COMP_IndexParamCompBufferSupplier, &oSupplier);
        }
        pVideoDecData->mInputPortTunnelFlag = TRUE;
    }

    if (pVideoDecData->mInputPortTunnelFlag) {
        VideoStreamInfo *pVideoStreamInfo =
            (VideoStreamInfo *)pVideoDecData->sInPortExtraDef[VDECSOFT_PORT_SUFFIX_DEMUX]
                .pVendorInfo;

        CodecSpecificInfo codecInfo = {
            .pCodecSpecificData = pVideoStreamInfo->pCodecSpecificData,
            .nCodecSpecificDataLen = pVideoStreamInfo->nCodecSpecificDataLen};

        if (InitAnnexBConverter(&codecInfo, START_CODE_4_BYTE, &pVideoDecData->converter) != 0) {
            aloge("InitAnnexBConverter fail");
        }
    }

COMP_CMD_FAIL:
    return eError;
}

ERRORTYPE VideoSoftDecEmptyThisBuffer(COMP_HANDLETYPE hComponent, COMP_BUFFERHEADERTYPE *pBuffer)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    COMP_STATETYPE currentState = get_Component_currentState(pVideoDecData);

    if (currentState != COMP_StateExecuting && currentState != COMP_StatePause) {
        alogw("Send stream when decoder state[0x%x] is not executing/pause", currentState);
    }

    if (!pVideoDecData->vdec_ctx.pCodecCtx) {
        alogw("decoder is not created! Can't send data!");
        return ERR_VDECSOFT_NOT_PERM;
    }

    if (pVideoDecData->mInputPortTunnelFlag) {
        if (pBuffer->nInputPortIndex ==
            pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex) {
            COMP_PARAM_BUFFERSUPPLIERTYPE *pPortBufferSupplier =
                &pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX];
            if (COMP_BufferSupplyInput == pPortBufferSupplier->eBufferSupplier) {
                eError = VideoSoftDecTunnel_EmptyThisBuffer_BufferSupplyInput(hComponent, pBuffer);
            } else if (COMP_BufferSupplyOutput == pPortBufferSupplier->eBufferSupplier) {
                VideoSoftDecTunnel_EmptyThisBuffer_BufferSupplyOutput(hComponent, pBuffer);
            } else {
                aloge("fatal error! wrong bufferSupplier[0x%x]!",
                      pPortBufferSupplier->eBufferSupplier);
                eError = FAILURE;
            }
        } else {
            aloge("fatal error! PortIndex[%u]!=[%u]!", pBuffer->nInputPortIndex,
                  pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex);
            eError = FAILURE;
        }
    } else {
        eError = VideoSoftDecNonTunnel_EmptyThisBuffer(hComponent, pBuffer);
    }

    return eError;
}

ERRORTYPE VideoSoftDecFillThisBuffer(COMP_HANDLETYPE hComponent, COMP_BUFFERHEADERTYPE *pBuffer)
{
    VIDEOSOFTDECDATATYPE *pVideoDecData =
        (VIDEOSOFTDECDATATYPE *)(((MM_COMPONENTTYPE *)hComponent)->pComponentPrivate);
    ERRORTYPE eError = SUCCESS;

    if (pBuffer->nOutputPortIndex == pVideoDecData->sOutPortDef.nPortIndex) {
        VIDEO_FRAME_INFO_S *pFrameInfo = (VIDEO_FRAME_INFO_S *)pBuffer->pOutputPortPrivate;
        eError = VideoSoftDecTunnel_ReturnVDecCompOutputFrame(hComponent, pFrameInfo->mId);
    } else {
        aloge("fatal error! outPortIndex[%d]!=[%d]", pBuffer->nOutputPortIndex,
              pVideoDecData->sOutPortDef.nPortIndex);
    }

    return eError;
}

static void *ComponentThread(void *pThreadData)
{
    unsigned int cmddata;
    CompInternalMsgType cmd;
    message_t cmd_msg;

    VIDEOSOFTDECDATATYPE *pVideoDecData = (VIDEOSOFTDECDATATYPE *)pThreadData;
    VIDEOSOFTDEC_INPUT_DATA *pInputData = pVideoDecData->pInputData;

    alogv("VideoSoftDecoder ComponentThread start run...");
    snprintf(pVideoDecData->mThreadName, sizeof(pVideoDecData->mThreadName), "VSoftDecChn%d",
             pVideoDecData->mMppChnInfo.mChnId);
    prctl(PR_SET_NAME, (unsigned long)pVideoDecData->mThreadName, 0, 0, 0);

    while (1) {
    PROCESS_MESSAGE:
        if (get_message(&pVideoDecData->cmd_queue, &cmd_msg) == 0) {
            // pump message from message queue

            cmd = cmd_msg.command;
            cmddata = (unsigned int)cmd_msg.para0;

            // State transition command
            if (cmd == SetState) {
                pthread_mutex_lock(&pVideoDecData->mStateLock);

                if (pVideoDecData->state == (COMP_STATETYPE)(cmddata)) {
                    pVideoDecData->pCallbacks->EventHandler(
                        pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                        ERR_VDECSOFT_SAMESTATE, pVideoDecData->state, NULL);
                } else {
                    // transitions/callbacks made based on state transition table
                    // cmddata contains the target state
                    switch ((COMP_STATETYPE)(cmddata)) {
                    case COMP_StateInvalid: {
                        pVideoDecData->state = COMP_StateInvalid;
                        pVideoDecData->pCallbacks->EventHandler(
                            pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                            ERR_VDECSOFT_INVALIDSTATE, 0, NULL);
                        pVideoDecData->pCallbacks->EventHandler(
                            pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventCmdComplete,
                            COMP_CommandStateSet, pVideoDecData->state, NULL);
                        break;
                    }
                    case COMP_StateLoaded: {
                        if (pVideoDecData->state != COMP_StateIdle) {
                            aloge(
                                "fatal error! VideoSoftDec incorrect state transition "
                                "[0x%x]->Loaded!",
                                pVideoDecData->state);
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                                ERR_VDECSOFT_INCORRECT_STATE_TRANSITION, 0, NULL);
                        }

                        // wait all outFrame return.
                        struct list_head *pList;
                        alogd("wait Soft VDec idleOutFrameList full");
                        pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
                        pVideoDecData->mWaitOutFrameFullFlag = TRUE;
                        while (1) {
                            int cnt = 0;
                            list_for_each(pList, &pVideoDecData->mIdleOutFrameList) { cnt++; }
                            list_for_each(pList, &pVideoDecData->mReadyOutFrameList) { cnt++; }
                            if (cnt < pVideoDecData->mFrameNodeNum) {
                                alogd("wait idleOutFrameList [%d]nodes to home",
                                      pVideoDecData->mFrameNodeNum - cnt);
                                pthread_cond_wait(&pVideoDecData->mOutFrameFullCondition,
                                                  &pVideoDecData->mOutFrameListMutex);
                            } else {
                                break;
                            }
                        }
                        pVideoDecData->mWaitOutFrameFullFlag = FALSE;
                        pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                        alogd("wait Soft VDec idleOutFrameList full done");

                        // if inputPort is tunnel_BufferSupplyOutput, then return all input Video
                        // Stream.
                        if (pVideoDecData->mInputPortTunnelFlag) {
                            if (pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                                    .eBufferSupplier == COMP_BufferSupplyOutput) {
                                ReturnAllSoftVideoStreams_Tunnel_BufferSupplyOutput(
                                    pVideoDecData->hSelf);
                            }
                        }

                        // send message to input_thread
                        message_t InputThreadMsg;
                        InputThreadMsg.command = SetState;
                        InputThreadMsg.para0 = COMP_StateLoaded;
                        put_message(&pInputData->cmd_queue, &InputThreadMsg);

                        // Sync input thread state
                        pthread_mutex_lock(&pInputData->mStateLock);
                        while (pInputData->state != COMP_StateLoaded) {
                            pthread_cond_wait(&pInputData->mStateCond, &pInputData->mStateLock);
                        }
                        pthread_mutex_unlock(&pInputData->mStateLock);

                        pVideoDecData->state = COMP_StateLoaded;
                        pVideoDecData->pCallbacks->EventHandler(
                            pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventCmdComplete,
                            COMP_CommandStateSet, pVideoDecData->state, NULL);
                        break;
                    }

                    case COMP_StateIdle: {
                        if (pVideoDecData->state == COMP_StateInvalid) {
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                                ERR_VDECSOFT_INCORRECT_STATE_TRANSITION, 0, NULL);
                        } else if (pVideoDecData->state == COMP_StateLoaded) {
                            pVideoDecData->state = COMP_StateIdle;
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData,
                                COMP_EventCmdComplete, COMP_CommandStateSet, pVideoDecData->state,
                                NULL);
                        } else {
                            alogd("Soft VideoDec state[0x%x]->Idle!", pVideoDecData->state);

                            if (pVideoDecData->vdec_ctx.pCodecCtx) {
                                avcodec_flush_buffers(pVideoDecData->vdec_ctx.pCodecCtx);
                            }

                            if (pVideoDecData->mInputPortTunnelFlag) {
                                if (pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX]
                                        .eBufferSupplier == COMP_BufferSupplyOutput) {
                                    ReturnAllSoftVideoStreams_Tunnel_BufferSupplyOutput(
                                        pVideoDecData->hSelf);
                                }
                            }

                            pVideoDecData->state = COMP_StateIdle;
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData,
                                COMP_EventCmdComplete, COMP_CommandStateSet, pVideoDecData->state,
                                NULL);

                            // send message to input_thread
                            message_t InputThreadMsg;
                            InputThreadMsg.command = SetState;
                            InputThreadMsg.para0 = COMP_StateIdle;
                            put_message(&pInputData->cmd_queue, &InputThreadMsg);

                            // Sync input thread state
                            pthread_mutex_lock(&pInputData->mStateLock);
                            while (pInputData->state != COMP_StateIdle) {
                                pthread_cond_wait(&pInputData->mStateCond, &pInputData->mStateLock);
                            }
                            pthread_mutex_unlock(&pInputData->mStateLock);
                            break;
                        }
                        break;
                    }

                    case COMP_StateExecuting: {
                        // Transition can only happen from pause or idle state
                        if (pVideoDecData->state == COMP_StateIdle ||
                            pVideoDecData->state == COMP_StatePause) {
                            enum AVCodecID codec_id = AV_CODEC_ID_NONE;
                            switch (pVideoDecData->mChnAttr.mType) {
                            case PT_H264:
                                codec_id = AV_CODEC_ID_H264;
                                break;
                            case PT_H265:
                                codec_id = AV_CODEC_ID_HEVC;
                                break;
                            default: {
                                pVideoDecData->pCallbacks->EventHandler(
                                    pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                                    ERR_VDECSOFT_NOT_SUPPORT, 0, NULL);
                                break;
                            }
                            }

                            if (!pVideoDecData->vdec_ctx.pCodecCtx &&
                                codec_id != AV_CODEC_ID_NONE) {
                                pVideoDecData->vdec_ctx.pCodec = avcodec_find_decoder(codec_id);
                                if (!pVideoDecData->vdec_ctx.pCodec) {
                                    aloge("Decoder not found for type: %d",
                                          pVideoDecData->mChnAttr.mType);
                                    pVideoDecData->pCallbacks->EventHandler(
                                        pVideoDecData->hSelf, pVideoDecData->pAppData,
                                        COMP_EventError, ERR_VDECSOFT_UNEXIST, 0, NULL);
                                    break;
                                }

                                pVideoDecData->vdec_ctx.parser =
                                    av_parser_init(pVideoDecData->vdec_ctx.pCodec->id);
                                if (!pVideoDecData->vdec_ctx.parser) {
                                    aloge("Parser init failed");
                                    pVideoDecData->pCallbacks->EventHandler(
                                        pVideoDecData->hSelf, pVideoDecData->pAppData,
                                        COMP_EventError, ERR_VDECSOFT_SYS_NOTREADY, 0, NULL);
                                    break;
                                }

                                pVideoDecData->vdec_ctx.pPacket = av_packet_alloc();
                                if (!pVideoDecData->vdec_ctx.pPacket) {
                                    aloge("Failed to allocate packet");
                                    pVideoDecData->pCallbacks->EventHandler(
                                        pVideoDecData->hSelf, pVideoDecData->pAppData,
                                        COMP_EventError, ERR_VDECSOFT_NOMEM, 0, NULL);
                                    break;
                                }

                                pVideoDecData->vdec_ctx.pCodecCtx =
                                    avcodec_alloc_context3(pVideoDecData->vdec_ctx.pCodec);
                                if (!pVideoDecData->vdec_ctx.pCodecCtx) {
                                    av_parser_close(pVideoDecData->vdec_ctx.parser);
                                    pVideoDecData->vdec_ctx.parser = NULL;
                                    aloge("Codec context alloc failed");
                                    pVideoDecData->pCallbacks->EventHandler(
                                        pVideoDecData->hSelf, pVideoDecData->pAppData,
                                        COMP_EventError, ERR_VDECSOFT_NOMEM, 0, NULL);
                                    break;
                                }
                                FrameBufferPool *pool =
                                    (FrameBufferPool *)calloc(1, sizeof(FrameBufferPool));
                                pool->use_pool = pVideoDecData->mChnAttr.useBufferPoll;
                                pthread_mutex_init(&pool->lock, NULL);
                                pVideoDecData->vdec_ctx.pCodecCtx->opaque = (void *)pool;
                                pVideoDecData->vdec_ctx.pCodecCtx->get_buffer2 =
                                    allocate_frame_buffer;
                                // Set decoder options
                                AVDictionary *opts = NULL;
                                av_dict_set_int(&opts, "threads", 0, 0);
                                av_dict_set_int(&opts, "thread_type",
                                                FF_THREAD_FRAME | FF_THREAD_SLICE, 0);
                                av_dict_set_int(&opts, "lowres", 0, 0);
                                av_dict_set_int(&opts, "flags2", AV_CODEC_FLAG2_FAST, 0);
                                av_dict_set(&opts, "err_detect", "ignore_err", 0);
                                pVideoDecData->vdec_ctx.pCodecCtx->flags &=
                                    ~(AV_CODEC_FLAG_LOW_DELAY);
                                if (avcodec_open2(pVideoDecData->vdec_ctx.pCodecCtx,
                                                  pVideoDecData->vdec_ctx.pCodec, &opts) < 0) {
                                    av_dict_free(&opts);
                                    avcodec_free_context(&pVideoDecData->vdec_ctx.pCodecCtx);
                                    av_parser_close(pVideoDecData->vdec_ctx.parser);
                                    pVideoDecData->vdec_ctx.pCodecCtx = NULL;
                                    pVideoDecData->vdec_ctx.parser = NULL;
                                    aloge("Codec open failed");
                                    pVideoDecData->pCallbacks->EventHandler(
                                        pVideoDecData->hSelf, pVideoDecData->pAppData,
                                        COMP_EventError, ERR_VDECSOFT_BUSY, 0, NULL);
                                    break;
                                }
                                av_dict_free(&opts);
                                alogd("decoder initialized, version: %s", av_version_info());
                                alogd("decoder initialized for codec: %s",
                                      pVideoDecData->vdec_ctx.pCodec->name);
                            }
                            pVideoDecData->state = COMP_StateExecuting;
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData,
                                COMP_EventCmdComplete, COMP_CommandStateSet, pVideoDecData->state,
                                NULL);

                            // send message to input_thread
                            message_t InputThreadMsg;
                            InputThreadMsg.command = SetState;
                            InputThreadMsg.para0 = COMP_StateExecuting;
                            put_message(&pInputData->cmd_queue, &InputThreadMsg);

                            // Sync input thread state
                            pthread_mutex_lock(&pInputData->mStateLock);
                            while (pInputData->state != COMP_StateExecuting) {
                                pthread_cond_wait(&pInputData->mStateCond, &pInputData->mStateLock);
                            }
                            pthread_mutex_unlock(&pInputData->mStateLock);
                        } else {
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                                ERR_VDECSOFT_INCORRECT_STATE_TRANSITION, 0, NULL);
                        }
                        break;
                    }

                    case COMP_StatePause: {
                        // Transition can only happen from idle or executing state
                        if (pVideoDecData->state == COMP_StateIdle ||
                            pVideoDecData->state == COMP_StateExecuting) {
                            pVideoDecData->state = COMP_StatePause;
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData,
                                COMP_EventCmdComplete, COMP_CommandStateSet, pVideoDecData->state,
                                NULL);

                            // send message to input_thread
                            message_t InputThreadMsg;
                            InputThreadMsg.command = SetState;
                            InputThreadMsg.para0 = COMP_StatePause;
                            put_message(&pInputData->cmd_queue, &InputThreadMsg);

                            // Sync input thread state
                            pthread_mutex_lock(&pInputData->mStateLock);
                            while (pInputData->state != COMP_StatePause) {
                                pthread_cond_wait(&pInputData->mStateCond, &pInputData->mStateLock);
                            }
                            pthread_mutex_unlock(&pInputData->mStateLock);
                        } else {
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                                ERR_VDECSOFT_INCORRECT_STATE_TRANSITION, 0, NULL);
                        }
                        break;
                    }

                    default: {
                        break;
                    }
                    }
                }

                pthread_mutex_unlock(&pVideoDecData->mStateLock);
            } else if (cmd == Stop) {
                // send message to input_thread
                message_t InputThreadMsg;
                InputThreadMsg.command = Stop;
                InputThreadMsg.para0 = 0;
                put_message(&pInputData->cmd_queue, &InputThreadMsg);
                // Kill thread
                goto EXIT;
            } else if (cmd == VDecComp_VbsAvailable) {
                alogv("Vdec vbs available");
            } else if (cmd == VDecComp_OutFrameAvailable) {
                alogv("Vdec frame available");
            } else if (cmd ==
                       VDecComp_ChangeGraphicBufferProducer) {  // state is pause here in common
                if (pVideoDecData->state != COMP_StatePause) {
                    aloge("fatal error! state[%d] is not pause", pVideoDecData->state);
                }
            }
            // precede to process message
            goto PROCESS_MESSAGE;
        }

        if (pVideoDecData->mbEof) {
            alogd("Vdecsoft EOF!");
            TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);
        }
        if (pVideoDecData->state == COMP_StateExecuting) {
            if (pVideoDecData->mOutputPortTunnelFlag) {
                // send vo
                while (1) {
                    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
                    if (!list_empty(&pVideoDecData->mReadyOutFrameList)) {
                        VDecSoftCompOutputFrame *pEntry = list_first_entry(
                            &pVideoDecData->mReadyOutFrameList, VDecSoftCompOutputFrame, mList);
                        pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                        VideoSoftDecTunnel_SendVDecCompOutputFrame(pVideoDecData->hSelf, pEntry);
                    } else {
                        pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                        break;
                    }
                }
                alogv(
                    "vo send finish. [VoframeUse:%d-idleFrame:%d], "
                    "[decodedFrameUse:%d-idleFrame:%d]",
                    pVideoDecData->vdec_ctx.rendered_frames,
                    VDECSOFT_VO_FRAME_SUM - pVideoDecData->vdec_ctx.rendered_frames,
                    pVideoDecData->vdec_ctx.decoded_frames,
                    MAX_CANUSE_VDECSOFT_FRAME_SUM - pVideoDecData->vdec_ctx.decoded_frames);
            }

            // decodec
            ERRORTYPE decodecResult;
            if (pVideoDecData->mInputPortTunnelFlag) {
                decodecResult =
                    SendAllVideoStreamsToVencLib_Tunnel_BufferSupplyOutput(pVideoDecData->hSelf);
                alogv(
                    "decodec finish. [VoframeUse:%d-idleFrame:%d], "
                    "[decodedFrameUse:%d-idleFrame:%d]",
                    pVideoDecData->vdec_ctx.rendered_frames,
                    VDECSOFT_VO_FRAME_SUM - pVideoDecData->vdec_ctx.rendered_frames,
                    pVideoDecData->vdec_ctx.decoded_frames,
                    MAX_CANUSE_VDECSOFT_FRAME_SUM - pVideoDecData->vdec_ctx.decoded_frames);

                if (decodecResult == ERR_VDECSOFT_BUF_FULL || decodecResult == ERR_VDECSOFT_BUSY) {
                    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
                    if (pVideoDecData->vdec_ctx.rendered_frames >= VDECSOFT_VO_FRAME_SUM) {
                        pVideoDecData->mWaitOutFrameFlag = TRUE;
                        alogv("wait outframe free");
                    }
                    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                    if (pVideoDecData->mWaitOutFrameFlag)
                        TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);
                } else if (decodecResult == ERR_VDECSOFT_BUF_EMPTY) {
                    if (pVideoDecData->priv_flag & CDX_comp_PRIV_FLAGS_STREAMEOF) {
                        usleep(5 * 1000);

                        alogd("VideoSoftDec notify EOF");
                        pVideoDecData->pCallbacks->EventHandler(pVideoDecData->hSelf,
                                                                pVideoDecData->pAppData,
                                                                COMP_EventBufferFlag, 0, 0, NULL);
                        pVideoDecData->mbEof = TRUE;
                        continue;
                    } else {
                        pthread_mutex_lock(&pVideoDecData->mVbsInputMutex);
                        pVideoDecData->mWaitVbsInputFlag = TRUE;
                        alogv("wait Vbs input");
                        pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);
                        if (pVideoDecData->mWaitVbsInputFlag)
                            TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);
                    }
                }
            } else {
                // Get one frame
                ERRORTYPE getFrameResult;
                pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
                while (1) {
                    if (list_empty(&pVideoDecData->mIdleOutFrameList)) {
                        aloge("fatal error! idle out frame list is empty, wait");
                        VDecSoftCompOutputFrame *pNewNode = malloc(sizeof(VDecSoftCompOutputFrame));
                        if (NULL == pNewNode) {
                            aloge("fatal error! malloc fail! turn to stateInvalid!");
                            pVideoDecData->pCallbacks->EventHandler(
                                pVideoDecData->hSelf, pVideoDecData->pAppData, COMP_EventError,
                                ERR_VDECSOFT_NOMEM, 0, NULL);
                            pVideoDecData->state = COMP_StateInvalid;
                            pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                            goto PROCESS_MESSAGE;
                        }
                        list_add_tail(&pNewNode->mList, &pVideoDecData->mIdleOutFrameList);
                        pVideoDecData->mFrameNodeNum++;
                    }

                    VDecSoftCompOutputFrame *pOutFrame = list_first_entry(
                        &pVideoDecData->mIdleOutFrameList, VDecSoftCompOutputFrame, mList);

                    getFrameResult = vdecSoft_get_frame(pVideoDecData->hSelf, pOutFrame);
                    if (SUCCESS == getFrameResult) {
                        list_move_tail(&pOutFrame->mList, &pVideoDecData->mReadyOutFrameList);
                        if (pVideoDecData->mWaitReadyFrameFlag) {
                            pthread_cond_signal(&pVideoDecData->mReadyFrameCondition);
                        }
                    } else {
                        break;
                    }
                }
                pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);

                if (getFrameResult == ERR_VDECSOFT_BUF_FULL ||
                    getFrameResult == ERR_VDECSOFT_BUSY) {
                    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
                    pVideoDecData->mWaitOutFrameFlag = TRUE;
                    alogv("wait outframe rlease");
                    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                    if (pVideoDecData->mWaitOutFrameFlag)
                        TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);

                    pthread_mutex_lock(&pVideoDecData->mVbsInputMutex);
                    if (pVideoDecData->mWaitEmptyVbsFlag) {
                        pthread_cond_signal(&pVideoDecData->mEmptyVbsCondition);
                    }
                    pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);
                } else if (getFrameResult == ERR_VDECSOFT_BUF_EMPTY) {
                    pthread_mutex_lock(&pVideoDecData->mVbsInputMutex);
                    pVideoDecData->mWaitVbsInputFlag = TRUE;
                    alogv("wait Vbs input");
                    pthread_mutex_unlock(&pVideoDecData->mVbsInputMutex);
                    if (pVideoDecData->mWaitVbsInputFlag)
                        TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);
                }
            }

            if (!pVideoDecData->mOutputPortTunnelFlag) {
                if (pVideoDecData->vdec_ctx.decoded_frames >= MAX_CANUSE_VDECSOFT_FRAME_SUM) {
                    pthread_mutex_lock(&pVideoDecData->mOutFrameListMutex);
                    pVideoDecData->mWaitOutFrameFlag = TRUE;
                    alogv("decoded full! wait use frame");
                    pthread_mutex_unlock(&pVideoDecData->mOutFrameListMutex);
                    if (pVideoDecData->mWaitOutFrameFlag)
                        TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);
                }
            }
        } else {
            TMessage_WaitQueueNotEmpty(&pVideoDecData->cmd_queue, 0);
        }
    }
EXIT:
    alogv("Soft VideoDecoder ComponentThread stopped");
    return NULL;
}

ERRORTYPE VideoSoftDecComponentInit(COMP_HANDLETYPE hComponent)
{
    MM_COMPONENTTYPE *pComp = (MM_COMPONENTTYPE *)hComponent;
    VIDEOSOFTDECDATATYPE *pVideoDecData = NULL;
    ERRORTYPE eError = SUCCESS;
    int err;
    int cleanup_level = 0;  // Tracks how far we got in initialization for cleanup

    if (!hComponent) {
        aloge("Invalid component handle");
        return ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    pVideoDecData = (VIDEOSOFTDECDATATYPE *)calloc(1, sizeof(VIDEOSOFTDECDATATYPE));
    if (!pVideoDecData) {
        aloge("Failed to allocate decoder data");
        return ERR_VDECSOFT_NOMEM;
    }
    pComp->pComponentPrivate = (void *)pVideoDecData;
    pVideoDecData->hSelf = hComponent;
    pVideoDecData->state = COMP_StateLoaded;

    // Initialize all lists first
    INIT_LIST_HEAD(&pVideoDecData->mIdleOutFrameList);
    INIT_LIST_HEAD(&pVideoDecData->mReadyOutFrameList);
    INIT_LIST_HEAD(&pVideoDecData->mUsedOutFrameList);

    // Allocate frame nodes for mIdleOutFrameList
    for (int i = 0; i < VDECSOFT_FRAME_COUNT; i++) {
        VDecSoftCompOutputFrame *pNode =
            (VDecSoftCompOutputFrame *)calloc(1, sizeof(VDecSoftCompOutputFrame));
        if (!pNode) {
            aloge(
                "fatal error! malloc fail[%s]! Allocated %d nodes out of %d for mIdleOutFrameList",
                strerror(errno), i, VDECSOFT_FRAME_COUNT);
            eError = ERR_VDECSOFT_NOMEM;
            goto ERROR_CLEANUP;
        }
        pNode->pFrame = (VDECSOFT_FRAME_INFO_S *)calloc(1, sizeof(VDECSOFT_FRAME_INFO_S));
        list_add_tail(&pNode->mList, &pVideoDecData->mIdleOutFrameList);
        pVideoDecData->mFrameNodeNum++;
    }

    // Initialize mutexes
    if ((err = pthread_mutex_init(&pVideoDecData->mStateLock, NULL)) != 0) {
        aloge("Mutex mStateLock init failed: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }
    cleanup_level = 1;

    if ((err = pthread_mutex_init(&pVideoDecData->mVbsInputMutex, NULL)) != 0) {
        aloge("Mutex mVbsInputMutex init failed: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }

    if ((err = pthread_mutex_init(&pVideoDecData->mOutFrameListMutex, NULL)) != 0) {
        aloge("Mutex mOutFrameListMutex init failed: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }

    if ((err = pthread_mutex_init(&pVideoDecData->vdecCtxLock, NULL)) != 0) {
        aloge("Mutex vdecCtxLock init failed: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }

    // Initialize condition variables
    pthread_condattr_t condAttr;
    pthread_condattr_init(&condAttr);
    pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
    cleanup_level = 2;

    if ((err = pthread_cond_init(&pVideoDecData->mOutFrameFullCondition, &condAttr)) != 0) {
        aloge("pthread cond mOutFrameFullCondition init fail: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }

    if ((err = pthread_cond_init(&pVideoDecData->mReadyFrameCondition, &condAttr)) != 0) {
        aloge("pthread cond mReadyFrameCondition init fail: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }

    if ((err = pthread_cond_init(&pVideoDecData->mEmptyVbsCondition, &condAttr)) != 0) {
        aloge("pthread cond mEmptyVbsCondition init fail: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        goto ERROR_CLEANUP;
    }

    pthread_condattr_destroy(&condAttr);

    // Set component callbacks
    pComp->SetCallbacks = VideoSoftDecSetCallbacks;
    pComp->SendCommand = VideoSoftDecSendCommand;
    pComp->GetConfig = VideoSoftDecGetConfig;
    pComp->SetConfig = VideoSoftDecSetConfig;
    pComp->GetState = VideoSoftDecGetState;
    pComp->ComponentTunnelRequest = VideoSoftDecComponentTunnelRequest;
    pComp->ComponentDeInit = VideoSoftDecComponentDeInit;
    pComp->EmptyThisBuffer = VideoSoftDecEmptyThisBuffer;
    pComp->FillThisBuffer = VideoSoftDecFillThisBuffer;

    // Initialize port parameters
    pVideoDecData->sPortParam.nPorts = 0x2;
    pVideoDecData->sPortParam.nStartPortNumber = 0x0;

    // Initialize input port parameters
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex =
        pVideoDecData->sInPortExtraDef[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex =
            VDECSOFT_PORT_INDEX_DEMUX;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].bEnabled = TRUE;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].eDomain = COMP_PortDomainVideo;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].format.video.cMIMEType = "MPEG2";
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].format.video.nFrameWidth = 176;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].format.video.nFrameHeight = 144;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].eDir = COMP_DirInput;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_DEMUX].format.video.eCompressionFormat =
        PT_MPEG2VIDEO;

    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK].nPortIndex =
        pVideoDecData->sInPortExtraDef[VDECSOFT_PORT_SUFFIX_CLOCK].nPortIndex =
            VDECSOFT_PORT_INDEX_CLOCK;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK].bEnabled = TRUE;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK].eDomain = COMP_PortDomainOther;
    pVideoDecData->sInPortDef[VDECSOFT_PORT_SUFFIX_CLOCK].eDir = COMP_DirInput;

    // Initialize output port parameters
    pVideoDecData->sOutPortDef.nPortIndex = VDECSOFT_OUT_PORT_INDEX_VRENDER;
    pVideoDecData->sOutPortDef.bEnabled = TRUE;
    pVideoDecData->sOutPortDef.eDomain = COMP_PortDomainVideo;
    pVideoDecData->sOutPortDef.format.video.cMIMEType = "YUV420";
    pVideoDecData->sOutPortDef.format.video.nFrameWidth = 176;
    pVideoDecData->sOutPortDef.format.video.nFrameHeight = 144;
    pVideoDecData->sOutPortDef.eDir = COMP_DirOutput;
    pVideoDecData->sOutPortDef.format.video.eColorFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;

    // Initialize buffer suppliers
    pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex =
        VDECSOFT_PORT_INDEX_DEMUX;
    pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_DEMUX].eBufferSupplier =
        COMP_BufferSupplyOutput;
    pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_CLOCK].nPortIndex =
        VDECSOFT_PORT_INDEX_CLOCK;
    pVideoDecData->sPortBufSupplier[VDECSOFT_PORT_SUFFIX_CLOCK].eBufferSupplier =
        COMP_BufferSupplyOutput;
    pVideoDecData->sPortBufSupplier[2].nPortIndex = VDECSOFT_OUT_PORT_INDEX_VRENDER;
    pVideoDecData->sPortBufSupplier[2].eBufferSupplier = COMP_BufferSupplyOutput;

    // Initialize tunnel info
    pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX].nPortIndex =
        VDECSOFT_PORT_INDEX_DEMUX;
    pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_DEMUX].eTunnelType = TUNNEL_TYPE_COMMON;
    pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_CLOCK].nPortIndex =
        VDECSOFT_PORT_INDEX_CLOCK;
    pVideoDecData->sInPortTunnelInfo[VDECSOFT_PORT_SUFFIX_CLOCK].eTunnelType = TUNNEL_TYPE_CLOCK;
    pVideoDecData->sOutPortTunnelInfo.nPortIndex = VDECSOFT_OUT_PORT_INDEX_VRENDER;
    pVideoDecData->sOutPortTunnelInfo.eTunnelType = TUNNEL_TYPE_COMMON;

    // Create message queues
    if (message_create(&pVideoDecData->cmd_queue) < 0) {
        aloge("Command queue creation failed");
        eError = ERR_VDECSOFT_NOMEM;
        goto ERROR_CLEANUP;
    }
    cleanup_level = 3;

    // Allocate input data
    if (!(pVideoDecData->pInputData = calloc(1, sizeof(VIDEOSOFTDEC_INPUT_DATA)))) {
        aloge("Input data allocation failed");
        eError = ERR_VDECSOFT_NOMEM;
        goto ERROR_CLEANUP;
    }
    cleanup_level = 4;

    // Initialize input data
    if ((eError = VideoSoftDec_InputDataInit(pVideoDecData->pInputData, pVideoDecData)) !=
        SUCCESS) {
        aloge("Input data init failed: 0x%x", eError);
        goto ERROR_CLEANUP;
    }

    // Create component thread
    pthread_attr_t thread_attr;
    pthread_attr_init(&thread_attr);
    pthread_attr_setdetachstate(&thread_attr, PTHREAD_CREATE_JOINABLE);

    if ((err = pthread_create(&pVideoDecData->thread_id, &thread_attr, ComponentThread,
                              pVideoDecData)) != 0) {
        aloge("Thread creation failed: %s", strerror(err));
        eError = ERR_VDECSOFT_SYS_NOTREADY;
        pthread_attr_destroy(&thread_attr);
        goto ERROR_CLEANUP;
    }
    pthread_attr_destroy(&thread_attr);
    cleanup_level = 5;

    pVideoDecData->vdec_ctx.pCodecCtx = NULL;
    pVideoDecData->vdec_ctx.parser = NULL;

    alogd("Component initialized successfully");
    return SUCCESS;

ERROR_CLEANUP:
    // Clean up in reverse order of initialization based on cleanup_level
    if (pVideoDecData) {
        // Level 5 cleanup (thread)
        if (cleanup_level >= 5) {
            struct message_t stop_msg = {.command = Stop};
            put_message(&pVideoDecData->cmd_queue, &stop_msg);
            pthread_join(pVideoDecData->thread_id, NULL);
            alogd("Stopped component thread due to initialization failure");
        }

        // Level 4 cleanup (input data)
        if (cleanup_level >= 4) {
            if (pVideoDecData->pInputData) {
                VideoSoftDec_InputDataDestroy(pVideoDecData->pInputData);
                free(pVideoDecData->pInputData);
                alogd("Freed input data due to initialization failure");
            }
        }

        // Level 3 cleanup (message queues)
        if (cleanup_level >= 3) {
            message_destroy(&pVideoDecData->cmd_queue);
            alogd("Destroyed command queue due to initialization failure");

            alogd("Destroyed mCompFrameBufferThreadMessageQueue due to initialization failure");
        }

        // Level 2 cleanup (condition variables)
        if (cleanup_level >= 2) {
            pthread_cond_destroy(&pVideoDecData->mOutFrameFullCondition);
            pthread_cond_destroy(&pVideoDecData->mReadyFrameCondition);
            pthread_cond_destroy(&pVideoDecData->mEmptyVbsCondition);

            alogd("Destroyed all condition variables due to initialization failure");
        }

        // Level 1 cleanup (mutexes)
        if (cleanup_level >= 1) {
            pthread_mutex_destroy(&pVideoDecData->mStateLock);
            pthread_mutex_destroy(&pVideoDecData->mVbsInputMutex);
            pthread_mutex_destroy(&pVideoDecData->mOutFrameListMutex);
            pthread_mutex_destroy(&pVideoDecData->vdecCtxLock);
            alogd("Destroyed all mutexes due to initialization failure");
        }

        // Clean up frame nodes
        struct list_head *pos, *q;
        VDecSoftCompOutputFrame *pNode;
        list_for_each_safe(pos, q, &pVideoDecData->mIdleOutFrameList)
        {
            pNode = list_entry(pos, VDecSoftCompOutputFrame, mList);
            list_del(pos);
            free(pNode->pFrame);
            free(pNode);
        }

        free(pVideoDecData);
        pComp->pComponentPrivate = NULL;
        alogd("Freed decoder data due to initialization failure");
    }

    return eError;
}

ERRORTYPE VideoSoftDecComponentDeInit(COMP_HANDLETYPE hComponent)
{
    if (!hComponent) {
        aloge("Invalid component handle");
        return ERR_VDECSOFT_ILLEGAL_PARAM;
    }

    MM_COMPONENTTYPE *pComp = (MM_COMPONENTTYPE *)hComponent;
    VIDEOSOFTDECDATATYPE *pVideoDecData = (VIDEOSOFTDECDATATYPE *)pComp->pComponentPrivate;
    if (!pVideoDecData) {
        alogw("Component already deinitialized");
        return SUCCESS;
    }

    // Send stop message to command queue
    struct message_t stop_msg = {.command = Stop};
    put_message(&pVideoDecData->cmd_queue, &stop_msg);
    alogd("Sent stop message to command queue");

    // Clean up input data
    if (pVideoDecData->pInputData) {
        VideoSoftDec_InputDataDestroy(pVideoDecData->pInputData);
        free(pVideoDecData->pInputData);
        pVideoDecData->pInputData = NULL;
    }

    // Join component thread
    if (pVideoDecData->thread_id) {
        pthread_join(pVideoDecData->thread_id, NULL);
        pVideoDecData->thread_id = 0;
    }
    FreeAnnexBConverter(&pVideoDecData->converter);

    if (pVideoDecData->vdec_ctx.pCodecCtx) {
        FrameBufferPool *pool = (FrameBufferPool *)pVideoDecData->vdec_ctx.pCodecCtx->opaque;
        if (pool != NULL) {
            for (int i = 0; i < MAX_VDECSOFT_BUFFERPOLL_FRAME_SUM; i++) {
                DecodedFrame *decoded_frame = &pool->frames[i];
                if (decoded_frame->meta_info != NULL) {
                    if (decoded_frame->meta_info->is_locked == TRUE) {
                        decoded_frame->meta_info->is_locked = FALSE;
                        AW_MPI_SYS_MmzFree(decoded_frame->physical_addr,
                                           decoded_frame->virtual_addr);
                        free(decoded_frame->meta_info);
                    }
                }
            }
            pthread_mutex_destroy(&pool->lock);
            free(pool);
            pVideoDecData->vdec_ctx.pCodecCtx->opaque = NULL;
        }

        avcodec_close(pVideoDecData->vdec_ctx.pCodecCtx);
        avcodec_free_context(&pVideoDecData->vdec_ctx.pCodecCtx);
        pVideoDecData->vdec_ctx.pCodecCtx = NULL;

        if (pVideoDecData->vdec_ctx.parser) {
            av_parser_close(pVideoDecData->vdec_ctx.parser);
            pVideoDecData->vdec_ctx.parser = NULL;
        }

        if (pVideoDecData->vdec_ctx.pPacket) {
            av_packet_free(&pVideoDecData->vdec_ctx.pPacket);
            pVideoDecData->vdec_ctx.pPacket = NULL;
        }
    }

    // Destroy mutexes
    pthread_mutex_destroy(&pVideoDecData->mVbsInputMutex);
    pthread_mutex_destroy(&pVideoDecData->mStateLock);
    pthread_mutex_destroy(&pVideoDecData->mOutFrameListMutex);
    pthread_mutex_destroy(&pVideoDecData->vdecCtxLock);

    // Destroy condition variables
    pthread_cond_destroy(&pVideoDecData->mOutFrameFullCondition);
    pthread_cond_destroy(&pVideoDecData->mReadyFrameCondition);
    pthread_cond_destroy(&pVideoDecData->mEmptyVbsCondition);

    // Destroy message queues
    message_destroy(&pVideoDecData->cmd_queue);

    // Free all frame nodes
    struct list_head *pos, *q;
    VDecSoftCompOutputFrame *pNode;

    list_for_each_safe(pos, q, &pVideoDecData->mIdleOutFrameList)
    {
        pNode = list_entry(pos, VDecSoftCompOutputFrame, mList);
        list_del(pos);
        free(pNode->pFrame);
        free(pNode);
    }

    list_for_each_safe(pos, q, &pVideoDecData->mReadyOutFrameList)
    {
        pNode = list_entry(pos, VDecSoftCompOutputFrame, mList);
        list_del(pos);
        free(pNode->pFrame);
        free(pNode);
    }

    list_for_each_safe(pos, q, &pVideoDecData->mUsedOutFrameList)
    {
        pNode = list_entry(pos, VDecSoftCompOutputFrame, mList);
        list_del(pos);
        free(pNode->pFrame);
        free(pNode);
    }

    // Free decoder data
    free(pVideoDecData);
    pComp->pComponentPrivate = NULL;

    alogd("Component deinitialized completely");
    return SUCCESS;
}

#ifdef __cplusplus
}
#endif /* __cplusplus */