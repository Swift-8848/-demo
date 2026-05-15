#define LOG_TAG "libuapiMessageQueue"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>

#include "libuapi_message_queue.h"
#include "libuapi_log.h"
#include <base_list.h>

struct libuapiMessageQueue
{
    struct list_head IdleMessageList;    //libuapiMessage
    struct list_head ReadyMessageList;
	int nMessageCount; //valid message count.
    int nMaxMessageNum;
	pthread_mutex_t mutex;
    pthread_cond_t CondMessageQueueChanged;
    bool bWaitMessageFlag;
};

/**
  @return
    0: success
    -1: fail
*/
static int libuapiMessage_DeepCopy(libuapiMessage *pDesMsg, libuapiMessage *pSrcMsg)
{
    pDesMsg->msgId = pSrcMsg->msgId;
    pDesMsg->para0 = pSrcMsg->para0;
    pDesMsg->para1 = pSrcMsg->para1;
    pDesMsg->pData = NULL;
    pDesMsg->nDataSize = 0;
    if(pSrcMsg->pData && pSrcMsg->nDataSize > 0)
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

/**
  @return
    0: success
    -1: fail
*/
static int libuapiMessage_Set(libuapiMessage *pDesMsg, libuapiMessage *pSrcMsg)
{
    pDesMsg->msgId = pSrcMsg->msgId;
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
static int libuapiMessageQueue_IncreaseIdleMessageList(libuapiMessageQueue* pThiz, int num)
{
    int ret = 0;
    libuapiMessage *pMsg;
    int i;
    for(i = 0; i < num; i++)
    {
        pMsg = (libuapiMessage *)calloc(1, sizeof(libuapiMessage));
        if(NULL == pMsg)
        {
            aw_loge("fatal error! malloc fail");
            ret = -1;
            break;
        }
        list_add_tail(&pMsg->mList, &pThiz->IdleMessageList);
    }
    return ret;
}

libuapiMessageReply *CreatelibuapiMessageReply()
{
    libuapiMessageReply *pReply = (libuapiMessageReply*)malloc(sizeof(libuapiMessageReply));
    if(NULL == pReply)
    {
        aw_loge("fatal error! malloc fail.");
    }
    memset(pReply, 0, sizeof(libuapiMessageReply));
    int ret = libuapiSem_Init(&pReply->ReplySem, 0);
    if(ret != 0)
    {
        aw_loge("fatal error! libuapiSem ini fail:%d", ret);
    }
    return pReply;
}
void DeletelibuapiMessageReply(libuapiMessageReply *pReply)
{
    if(pReply)
    {
        if(pReply->pReplyExtra)
        {
            free(pReply->pReplyExtra);
            pReply->pReplyExtra = NULL;
            pReply->nReplyExtraSize = 0;
        }
        libuapiSem_Destroy(&pReply->ReplySem);
        free(pReply);
    }
    else
    {
        aw_loge("fatal error! reply is null");
    }
}

int InitlibuapiMessage(libuapiMessage *pMsg)
{
    memset(pMsg, 0, sizeof(libuapiMessage));
    return 0;
}

libuapiMessageQueue *CreatelibuapiMessageQueue(int nMaxMessageNum)
{
    int ret;

    libuapiMessageQueue *pMsgQueue = (libuapiMessageQueue *)calloc(1, sizeof(libuapiMessageQueue));
    if(NULL == pMsgQueue)
    {
        aw_loge("fatal error! malloc fail.");
        return NULL;
    }

    ret = pthread_mutex_init(&pMsgQueue->mutex, NULL);
    if (ret != 0)
    {
        aw_loge("fatal error! pthread mutex init fail");
    }
    pthread_condattr_t  condAttr;
    pthread_condattr_init(&condAttr);
    pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
    ret = pthread_cond_init(&pMsgQueue->CondMessageQueueChanged, &condAttr);
    if(ret != 0)
    {
        aw_loge("fatal error! pthread cond init fail");
    }
    pMsgQueue->bWaitMessageFlag = false;
    INIT_LIST_HEAD(&pMsgQueue->IdleMessageList);
    INIT_LIST_HEAD(&pMsgQueue->ReadyMessageList);
    if(libuapiMessageQueue_IncreaseIdleMessageList(pMsgQueue, nMaxMessageNum) != 0)
    {
        aw_loge("fatal error! increase [%d]messages fail!", nMaxMessageNum);
    }
    pMsgQueue->nMessageCount = 0;
    pMsgQueue->nMaxMessageNum = nMaxMessageNum;

    return pMsgQueue;
}

void DeletelibuapiMessageQueue(libuapiMessageQueue *pMsgQueue)
{
    pthread_mutex_lock(&pMsgQueue->mutex);
    if(!list_empty(&pMsgQueue->ReadyMessageList))
    {
        libuapiMessage *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &pMsgQueue->ReadyMessageList, mList)
        {
            aw_logd("msg destroy: cmd[%x]mpData[%p]size[%d]", pEntry->msgId, pEntry->pData, pEntry->nDataSize);
            if(pEntry->pData)
            {
                free(pEntry->pData);
                pEntry->pData = NULL;
            }
            if(pEntry->pReply)
            {
                aw_loge("fatal error! MessageReply[%p] is not destroy? It should be destroyed out. check code!", pEntry->pReply);
            }
            pEntry->nDataSize = 0;
            list_move_tail(&pEntry->mList, &pMsgQueue->IdleMessageList);
            pMsgQueue->nMessageCount--;
        }
    }
    if(pMsgQueue->nMessageCount != 0)
    {
        aw_loge("fatal error! msg count[%d]!=0", pMsgQueue->nMessageCount);
    }
    int cnt = 0;
    if(!list_empty(&pMsgQueue->IdleMessageList))
    {
        libuapiMessage *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &pMsgQueue->IdleMessageList, mList)
        {
            list_del(&pEntry->mList);
            free(pEntry);
            cnt++;
        }
    }
    if (cnt != pMsgQueue->nMaxMessageNum)
    {
        aw_loge("fatal error! msg count not match[%d!=%d]. check code!", cnt, pMsgQueue->nMaxMessageNum);
    }
    INIT_LIST_HEAD(&pMsgQueue->IdleMessageList);
    INIT_LIST_HEAD(&pMsgQueue->ReadyMessageList);
    pthread_mutex_unlock(&pMsgQueue->mutex);
    pthread_cond_destroy(&pMsgQueue->CondMessageQueueChanged);
    pthread_mutex_destroy(&pMsgQueue->mutex);
    free(pMsgQueue);
}


void libuapiMessageQueue_Flush(libuapiMessageQueue *pMsgQueue)
{
    pthread_mutex_lock(&pMsgQueue->mutex);
    if(!list_empty(&pMsgQueue->ReadyMessageList))
    {
        libuapiMessage *pEntry, *pTmp;
        list_for_each_entry_safe(pEntry, pTmp, &pMsgQueue->ReadyMessageList, mList)
        {
            aw_logd("msg destroy: cmd[%x]mpData[%p]size[%d]", pEntry->msgId, pEntry->pData, pEntry->nDataSize);
            if(pEntry->pData)
            {
                free(pEntry->pData);
                pEntry->pData = NULL;
            }
            if(pEntry->pReply)
            {
                aw_loge("fatal error! MessageReply[%p] is not destroy? It should be destroyed out. check code!", pEntry->pReply);
            }
            pEntry->nDataSize = 0;
            list_move_tail(&pEntry->mList, &pMsgQueue->IdleMessageList);
            pMsgQueue->nMessageCount--;
        }
    }
    if(pMsgQueue->nMessageCount != 0)
    {
        aw_loge("fatal error! msg count[%d]!=0", pMsgQueue->nMessageCount);
    }
    pthread_mutex_unlock(&pMsgQueue->mutex);
}

/**
  put a new message to message queue.
  @return
    0: success
    -1: fail
*/
int libuapiMessageQueue_PutMessage(libuapiMessageQueue *pMsgQueue, libuapiMessage *pMsgIn)
{
    int ret = 0;
    pthread_mutex_lock(&pMsgQueue->mutex);
    if(list_empty(&pMsgQueue->IdleMessageList))
    {
        aw_logw("idleMessageList are all used, malloc more, msgcmd:%d!", pMsgIn->msgId);
        //dumpCallStack("TMsg");
        if(libuapiMessageQueue_IncreaseIdleMessageList(pMsgQueue, 8) != 0)
        {
            pthread_mutex_unlock(&pMsgQueue->mutex);
            return -1;
        }
        pMsgQueue->nMaxMessageNum += 8;
    }
    libuapiMessage *pMessageEntry = list_first_entry(&pMsgQueue->IdleMessageList, libuapiMessage, mList);
    if(0==libuapiMessage_DeepCopy(pMessageEntry, pMsgIn))
    {
        list_move_tail(&pMessageEntry->mList, &pMsgQueue->ReadyMessageList);
        pMsgQueue->nMessageCount++;
        aw_logv("new msg command[%d], para[%d][%d] pData[%p]size[%d]", pMessageEntry->msgId, pMessageEntry->para0,
            pMessageEntry->para1, pMessageEntry->pData, pMessageEntry->nDataSize);
        if(pMsgQueue->bWaitMessageFlag)
        {
            pthread_cond_signal(&pMsgQueue->CondMessageQueueChanged);
        }
    }
    else
    {
        ret = -1;
    }
    pthread_mutex_unlock(&pMsgQueue->mutex);
    return ret;
}

/**
  @return
    0: success
    -1: fail
*/
int libuapiMessageQueue_GetMessage(libuapiMessageQueue *pMsgQueue, libuapiMessage *pMsgOut)
{
    pthread_mutex_lock(&pMsgQueue->mutex);

    if(list_empty(&pMsgQueue->ReadyMessageList))
    {
        pthread_mutex_unlock(&pMsgQueue->mutex);
        return -1;
    }
    libuapiMessage *pMessageEntry = list_first_entry(&pMsgQueue->ReadyMessageList, libuapiMessage, mList);
    libuapiMessage_Set(pMsgOut, pMessageEntry);
    list_move_tail(&pMessageEntry->mList, &pMsgQueue->IdleMessageList);
    pMsgQueue->nMessageCount--;

    pthread_mutex_unlock(&pMsgQueue->mutex);
    return 0;
}

/**
  @return
    valid message count.
*/
int libuapiMessageQueue_GetMessageCount(libuapiMessageQueue *pMsgQueue)
{
    int message_count;

    pthread_mutex_lock(&pMsgQueue->mutex);
    message_count = pMsgQueue->nMessageCount;
    pthread_mutex_unlock(&pMsgQueue->mutex);

    return message_count;
}

/**
  @param timeout
    unit:ms
    <= 0: wait forever
    >0: timeout

  @return
    valid message count.
*/
int libuapiMessageQueue_WaitMessage(libuapiMessageQueue *pMsgQueue, unsigned int timeout)
{
    int message_count;

    pthread_mutex_lock(&pMsgQueue->mutex);
    pMsgQueue->bWaitMessageFlag = true;
    if(timeout <= 0)
    {
        while(list_empty(&pMsgQueue->ReadyMessageList))
        {
            pthread_cond_wait(&pMsgQueue->CondMessageQueueChanged, &pMsgQueue->mutex);
        }
    }
    else
    {
        if(list_empty(&pMsgQueue->ReadyMessageList))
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
            ret = pthread_cond_timedwait(&pMsgQueue->CondMessageQueueChanged, &pMsgQueue->mutex, &ts);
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
    pMsgQueue->bWaitMessageFlag = false;
    message_count = pMsgQueue->nMessageCount;
    pthread_mutex_unlock(&pMsgQueue->mutex);

    return message_count;
}

