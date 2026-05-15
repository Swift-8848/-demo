
#ifndef _LIBUAPI_MESSAGE_QUEUE_H_
#define _LIBUAPI_MESSAGE_QUEUE_H_

#include <pthread.h>
#include <base_list_type.h>
#include "libuapi_semaphore.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    libuapiSem ReplySem;
    int ReplyResult;
    void *pReplyExtra;   //message processor malloc memory, message sender free memory.
    int nReplyExtraSize;
} libuapiMessageReply;
libuapiMessageReply *CreatelibuapiMessageReply();
void DeletelibuapiMessageReply(libuapiMessageReply *pReply);

typedef struct
{
    int msgId;
    int para0;
    int para1;
    void *pData;
    int nDataSize;
    libuapiMessageReply *pReply;
    struct list_head mList;
}libuapiMessage;
int InitlibuapiMessage(libuapiMessage *pMsg);

typedef struct libuapiMessageQueue libuapiMessageQueue;
libuapiMessageQueue *CreatelibuapiMessageQueue(int nMaxMessageNum);
void DeletelibuapiMessageQueue(libuapiMessageQueue *pMsgQueue);
void libuapiMessageQueue_Flush(libuapiMessageQueue *pMsgQueue);
int libuapiMessageQueue_PutMessage(libuapiMessageQueue *pMsgQueue, libuapiMessage *pMsgIn);
int libuapiMessageQueue_GetMessage(libuapiMessageQueue *pMsgQueue, libuapiMessage *pMsgOut);
int libuapiMessageQueue_GetMessageCount(libuapiMessageQueue *pMsgQueue);
int libuapiMessageQueue_WaitMessage(libuapiMessageQueue *pMsgQueue, unsigned int timeout);//unit:ms

#ifdef __cplusplus
}
#endif

#endif  /* _LIBUAPI_MESSAGE_QUEUE_H_ */

