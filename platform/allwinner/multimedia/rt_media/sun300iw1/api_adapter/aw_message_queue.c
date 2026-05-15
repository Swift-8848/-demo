/*
 * Copyright (c) 2008-2016 Allwinner Technology Co. Ltd.
 * All rights reserved.
 *
 * File : messageQueue.c
 * Description : message queue
 * History :
 *
 */

#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <malloc.h>
#include <semaphore.h>
#include <string.h>
#include <time.h>
#include <errno.h>

#include "awrt_log.h"
#include "aw_util.h"
#include "aw_message_queue.h"

typedef struct MessageQueueContext
{
    char                *pName;
    struct list_head    IdleMessageList;   //AwRtMessage
    struct list_head    ReadyMessageList;   //AwRtMessage
    int                 nCount;
    int                 nMaxMessageNum;
    pthread_mutex_t     mutex;
    pthread_cond_t      CondMessageQueueChanged;
    int                 bWaitMessageFlag;
}MessageQueueContext;

static int AwRtMessageQueue_DeepCopyMessage(AwRtMessage *pDesMsg, AwRtMessage *pSrcMsg)
{
    pDesMsg->messageId = pSrcMsg->messageId;
    pDesMsg->para0 = pSrcMsg->para0;
    pDesMsg->para1 = pSrcMsg->para1;
    pDesMsg->pData = NULL;
    pDesMsg->nDataSize = 0;
    if(pSrcMsg->pData && pSrcMsg->nDataSize>=0)
    {
        pDesMsg->pData = malloc(pSrcMsg->nDataSize);
        if(pDesMsg->pData)
        {
            pDesMsg->nDataSize = pSrcMsg->nDataSize;
            memcpy(pDesMsg->pData, pSrcMsg->pData, pSrcMsg->nDataSize);
        }
        else
        {
            aw_loge("fatal error! malloc MessageData fail!");
            return -1;
        }
    }
    pDesMsg->pReply = pSrcMsg->pReply;
    return 0;
}

static int AwRtMessageQueue_SetMessage(AwRtMessage *pDesMsg, AwRtMessage *pSrcMsg)
{
    pDesMsg->messageId = pSrcMsg->messageId;
    pDesMsg->para0 = pSrcMsg->para0;
    pDesMsg->para1 = pSrcMsg->para1;
    pDesMsg->pData = pSrcMsg->pData;
    pDesMsg->nDataSize = pSrcMsg->nDataSize;
    pDesMsg->pReply = pSrcMsg->pReply;
    return 0;
}

/**
  @return
    0: success
    -1: fail
*/
static int AwRtMessageQueue_IncreaseIdleMessageList(AwRtMessageQueue* pThiz, int num)
{
    int ret = 0;
    AwRtMessage *pMsg;
    int i;
    for(i = 0; i < num; i++)
    {
        pMsg = (AwRtMessage*)malloc(sizeof(AwRtMessage));
        if(NULL == pMsg)
        {
            aw_loge("fatal error! malloc fail");
            ret = -1;
            break;
        }
        memset(pMsg, 0, sizeof(AwRtMessage));
        list_add_tail(&pMsg->mList, &pThiz->IdleMessageList);
    }
    return ret;
}

AwRtMessageReply *CreateAwRtMessageReply()
{
    AwRtMessageReply *pReply = (AwRtMessageReply *)malloc(sizeof(AwRtMessageReply));
    if(NULL == pReply)
    {
        aw_loge("fatal error! malloc fail.");
    }
    memset(pReply, 0, sizeof(AwRtMessageReply));
    int ret = awrt_sem_init(&pReply->ReplySem, 0);
    if(ret != 0)
    {
        aw_loge("fatal error! awrt sem init fail:%d", ret);
    }
    return pReply;
}
void DeleteAwRtMessageReply(AwRtMessageReply *pReply)
{
    if(pReply)
    {
        if(pReply->pReplyExtra)
        {
            free(pReply->pReplyExtra);
            pReply->pReplyExtra = NULL;
            pReply->nReplyExtraSize = 0;
        }
        awrt_sem_destroy(&pReply->ReplySem);
        free(pReply);
    }
    else
    {
        aw_loge("fatal error! reply is null");
    }
}

int InitAwRtMessage(AwRtMessage *m)
{
    memset(m, 0, sizeof(AwRtMessage));
    return 0;
}

AwRtMessageQueue* aw_message_queue_create(int nMaxMessageNum, const char* pName)
{
    int ret;
    MessageQueueContext* mqCtx;

    mqCtx = (MessageQueueContext*)malloc(sizeof(MessageQueueContext));
    if(mqCtx == NULL)
    {
        aw_loge("%s, allocate memory fail.", pName);
        return NULL;
    }
    memset(mqCtx, 0, sizeof(MessageQueueContext));

    if(pName != NULL)
    {
        mqCtx->pName = strdup(pName);
    }

    ret = pthread_mutex_init(&mqCtx->mutex, NULL);
    if (ret!=0)
    {
        aw_loge("fatal error! pthread mutex init fail");
    }
    pthread_condattr_t  condAttr;
    pthread_condattr_init(&condAttr);
//#if defined(__LP64__)
    pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
//#endif
    ret = pthread_cond_init(&mqCtx->CondMessageQueueChanged, &condAttr);
    if(ret!=0)
    {
        aw_loge("fatal error! pthread cond init fail");
    }
    mqCtx->bWaitMessageFlag = 0;
    INIT_LIST_HEAD(&mqCtx->IdleMessageList);
    INIT_LIST_HEAD(&mqCtx->ReadyMessageList);
    if(AwRtMessageQueue_IncreaseIdleMessageList(mqCtx, nMaxMessageNum) != 0)
    {
        aw_loge("fatal error! increase [%d]messages fail!", nMaxMessageNum);
    }
    mqCtx->nCount = 0;
    mqCtx->nMaxMessageNum = nMaxMessageNum;

    return mqCtx;
}

void aw_message_queue_destroy(AwRtMessageQueue* mq)
{
    MessageQueueContext* mqCtx;

    mqCtx = (MessageQueueContext*)mq;

    pthread_mutex_lock(&mqCtx->mutex);
    if(!list_empty(&mqCtx->ReadyMessageList))
    {
        AwRtMessage *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &mqCtx->ReadyMessageList, mList)
        {
            aw_logd("msg destroy: cmd[%x]mpData[%p]size[%d]", pEntry->messageId, pEntry->pData, pEntry->nDataSize);
            if(pEntry->pData)
            {
                free(pEntry->pData);
                pEntry->pData = NULL;
            }
            pEntry->nDataSize = 0;
            if(pEntry->pReply)
            {
                aw_loge("fatal error! [%s] MessageReply[%p] is not destroy? It should be destroyed out. check code!", mqCtx->pName,
					pEntry->pReply);
            }
            list_move_tail(&pEntry->mList, &mqCtx->IdleMessageList);
            mqCtx->nCount--;
        }
    }
    if(mqCtx->nCount != 0)
    {
        aw_loge("fatal error! msg count[%d]!=0", mqCtx->nCount);
    }
    int cnt = 0;
    if(!list_empty(&mqCtx->IdleMessageList))
    {
        AwRtMessage   *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &mqCtx->IdleMessageList, mList)
        {
            list_del(&pEntry->mList);
            free(pEntry);
            cnt++;
        }
    }
    INIT_LIST_HEAD(&mqCtx->IdleMessageList);
    INIT_LIST_HEAD(&mqCtx->ReadyMessageList);
    pthread_mutex_unlock(&mqCtx->mutex);
    pthread_cond_destroy(&mqCtx->CondMessageQueueChanged);
    pthread_mutex_destroy(&mqCtx->mutex);

    if(mqCtx->pName != NULL)
    {
        free(mqCtx->pName);
    }

    free(mqCtx);

    return;
}

/**
  @return
    0: success
    -1: fail
*/
int aw_message_queue_postMessage(AwRtMessageQueue *mq, AwRtMessage *m)
{
    int ret = 0;
    MessageQueueContext *mqCtx;

    mqCtx = (MessageQueueContext *)mq;

    pthread_mutex_lock(&mqCtx->mutex);
    if(list_empty(&mqCtx->IdleMessageList))
    {
        aw_loge("[%s] msgId[%d], message count exceed, current message count = %d, max message count = %d", mqCtx->pName,
            m->messageId, mqCtx->nCount, mqCtx->nMaxMessageNum);
        //dumpCallStack("TMsg");
        pthread_mutex_unlock(&mqCtx->mutex);
        return -1;
    }

    AwRtMessage *pMessageEntry = list_first_entry(&mqCtx->IdleMessageList, AwRtMessage, mList);
    if(0==AwRtMessageQueue_DeepCopyMessage(pMessageEntry, m))
    {
        list_move_tail(&pMessageEntry->mList, &mqCtx->ReadyMessageList);
        mqCtx->nCount++;
        aw_logv("new msg command[%d], para[%d-%d] data[%p-%d]", pMessageEntry->messageId, pMessageEntry->para0,
            pMessageEntry->para1, pMessageEntry->pData, pMessageEntry->nDataSize);
        if(mqCtx->bWaitMessageFlag)
        {
            pthread_cond_signal(&mqCtx->CondMessageQueueChanged);
        }
    }
    else
    {
        ret = -1;
    }
    pthread_mutex_unlock(&mqCtx->mutex);

    return ret;
}

/**
  @param timeout unit:ms
    < 0: wait forever
    >=0: timeout

  @return message count
*/
int aw_message_queue_waitMessage(AwRtMessageQueue *mq, int64_t timeout)
{
    int message_count;

    pthread_mutex_lock(&mq->mutex);
    mq->bWaitMessageFlag = 1;
    if(timeout < 0)
    {
        while(list_empty(&mq->ReadyMessageList))
        {
            pthread_cond_wait(&mq->CondMessageQueueChanged, &mq->mutex);
        }
    }
    else
    {
        if(list_empty(&mq->ReadyMessageList))
        {
            int ret;
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            int relative_sec = timeout/1000;
            int relative_nsec = (int)((timeout%1000)*1000000);
            ts.tv_sec += relative_sec;
            ts.tv_nsec += relative_nsec;
            ts.tv_sec += ts.tv_nsec/(1000*1000*1000);
            ts.tv_nsec = ts.tv_nsec%(1000*1000*1000);
            ret = pthread_cond_timedwait(&mq->CondMessageQueueChanged, &mq->mutex, &ts);
            if(ETIMEDOUT == ret)
            {
                //aw_logd(" pthread cond timedwait timeout[%d]", ret);
            }
            else if(0 == ret)
            {
            }
            else
            {
                aw_loge("fatal error! pthread cond timedwait[%d]", ret);
            }
        }
    }
    mq->bWaitMessageFlag = 0;
    message_count = mq->nCount;
    pthread_mutex_unlock(&mq->mutex);

    return message_count;
}

/**
  get message, if no message, wait forever util message is received.

  @return
    0: success
    -1: fail to get message.
*/
int aw_message_queue_getMessage(AwRtMessageQueue* mq, AwRtMessage *m)
{
    return aw_message_queue_tryGetMessage(mq, m, -1);
}

/**
  get message, if no message, see timeout_ms to decide what to do.

  @param timeout_ms
    <0: must get message, wait forever
    =0: try to get immediately
    >0: if timeout, return fail.

  @return
    0: success
    -1: fail to get message.
*/
int aw_message_queue_tryGetMessage(AwRtMessageQueue *mq, AwRtMessage *m, int64_t timeout_ms)
{
    int result = 0;
    MessageQueueContext* mqCtx;

    mqCtx = (MessageQueueContext*)mq;

    pthread_mutex_lock(&mqCtx->mutex);
    mqCtx->bWaitMessageFlag = 1;
    if(timeout_ms < 0)
    {
        while(list_empty(&mqCtx->ReadyMessageList))
        {
            pthread_cond_wait(&mqCtx->CondMessageQueueChanged, &mqCtx->mutex);
        }
    }
    else if (timeout_ms > 0)
    {
        if(list_empty(&mqCtx->ReadyMessageList))
        {
            int ret;
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            int relative_sec = timeout_ms/1000;
            int relative_nsec = (timeout_ms%1000)*1000000;
            ts.tv_sec += relative_sec;
            ts.tv_nsec += relative_nsec;
            ts.tv_sec += ts.tv_nsec/(1000*1000*1000);
            ts.tv_nsec = ts.tv_nsec%(1000*1000*1000);
            ret = pthread_cond_timedwait(&mqCtx->CondMessageQueueChanged, &mqCtx->mutex, &ts);
            if(ETIMEDOUT == ret)
            {
                //aw_logd("pthread cond timedwait timeout[%d]", ret);
                if(!list_empty(&mqCtx->ReadyMessageList))
                {
                    struct list_head *pList;
                    int cnt = 0;
                    list_for_each(pList, &mqCtx->ReadyMessageList){cnt++;}
                    aw_loge("Be careful! [%s] timedwait timeout[%lld]ms, but has [%d]messages!", mqCtx->pName, timeout_ms, cnt);
                }
            }
            else if(0 == ret)
            {
            }
            else
            {
                aw_loge("fatal error! pthread cond timedwait[%d]", ret);
            }
        }
    }
    mqCtx->bWaitMessageFlag = 0;

    AwRtMessage *pMessageEntry = list_first_entry_or_null(&mqCtx->ReadyMessageList, AwRtMessage, mList);
    if (pMessageEntry)
    {
        AwRtMessageQueue_SetMessage(m, pMessageEntry);
        list_move_tail(&pMessageEntry->mList, &mqCtx->IdleMessageList);
        mqCtx->nCount--;
        if (mqCtx->nCount < 0)
        {
            aw_loge("fatal error! [%s] message count[%d] < 0, check code!", mqCtx->pName, mqCtx->nCount);
        }
    }
    else
    {
        result = -1;
    }
    pthread_mutex_unlock(&mqCtx->mutex);

    return result;
}

/**
  flush all messages from message queue.

  @return
    0: success
*/
int aw_message_queue_flush(AwRtMessageQueue *mq)
{
    MessageQueueContext* mqCtx;

    mqCtx = (MessageQueueContext*)mq;

    aw_logv("%s, flush messages.", mqCtx->pName);

    pthread_mutex_lock(&mqCtx->mutex);
    if(!list_empty(&mqCtx->ReadyMessageList))
    {
        AwRtMessage *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &mqCtx->ReadyMessageList, mList)
        {
            aw_logv("msg destroy: cmd[%x]mpData[%p]size[%d]", pEntry->messageId, pEntry->pData, pEntry->nDataSize);
            if(pEntry->pData)
            {
                free(pEntry->pData);
                pEntry->pData = NULL;
            }
            pEntry->nDataSize = 0;
            list_move_tail(&pEntry->mList, &mqCtx->IdleMessageList);
            mqCtx->nCount--;
        }
    }
    if(mqCtx->nCount != 0)
    {
        aw_loge("fatal error! [%s] msg count[%d]!=0", mqCtx->pName, mqCtx->nCount);
    }
    pthread_mutex_unlock(&mqCtx->mutex);

    return 0;
}

int aw_message_queue_getCount(AwRtMessageQueue *mq)
{
    MessageQueueContext* mqCtx;

    mqCtx = (MessageQueueContext*)mq;

    int message_count;

    pthread_mutex_lock(&mqCtx->mutex);
    message_count = mqCtx->nCount;
    pthread_mutex_unlock(&mqCtx->mutex);

    return message_count;
}

