/*
 * Copyright (c) 2008-2016 Allwinner Technology Co. Ltd.
 * All rights reserved.
 *
 * File : CdxMessageQueue.h
 * Description : message queue
 * History :
 *
 */

#ifndef MESSAGE_QUEUE_H
#define MESSAGE_QUEUE_H

#include <stdint.h>
#include <semaphore.h>

#include <base_list.h>
#include "awrt_semaphore.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MessageQueueContext AwRtMessageQueue;

typedef struct AwRtMessageReply
{
    awrt_sem_t ReplySem;
    int ReplyResult;
    void *pReplyExtra;   //message processor malloc memory, message sender free memory.
    int nReplyExtraSize;
}AwRtMessageReply;
AwRtMessageReply *CreateAwRtMessageReply();
void DeleteAwRtMessageReply(AwRtMessageReply *pReply);

typedef struct AwRtMessage {
    int     messageId;
    int     para0;
    int     para1;
    void    *pData;
    int     nDataSize;
    AwRtMessageReply    *pReply;
    struct list_head    mList;
}AwRtMessage;
int InitAwRtMessage(AwRtMessage *m);

/**
 * @param nMaxMessageNum How many messages the message queue can hold
 * @param pName The name of the message queue which is used in log output
 * @param nMessageSize sizeof(struct AwMessage)
 */
AwRtMessageQueue* aw_message_queue_create(int nMaxMessageNum, const char *pName);

void aw_message_queue_destroy(AwRtMessageQueue *mq);

int aw_message_queue_postMessage(AwRtMessageQueue *mq, AwRtMessage *m);

int aw_message_queue_waitMessage(AwRtMessageQueue *mq, int64_t timeout);

int aw_message_queue_getMessage(AwRtMessageQueue *mq, AwRtMessage *m);

//* timeout: ms
int aw_message_queue_tryGetMessage(AwRtMessageQueue *mq, AwRtMessage *m, int64_t timeout_ms);

int aw_message_queue_flush(AwRtMessageQueue *mq);

int aw_message_queue_getCount(AwRtMessageQueue *mq);

#ifdef __cplusplus
}
#endif

#endif
