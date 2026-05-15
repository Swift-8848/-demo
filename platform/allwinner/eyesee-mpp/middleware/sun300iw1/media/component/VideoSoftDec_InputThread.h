#ifndef _VIDEOSOFTDEC_INPUTTHREAD_H_
#define _VIDEOSOFTDEC_INPUTTHREAD_H_

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <mm_component.h>
#include <pthread.h>
#include <stdio.h>

#include "plat_errno.h"
#include "plat_type.h"
#include "tmessage.h"
#include "tsemaphore.h"

typedef struct VIDEOSOFTDEC_INPUT_DATA {
    COMP_STATETYPE state;
    pthread_mutex_t mStateLock;
    pthread_cond_t mStateCond;
    char mThreadName[32];

    int nRequestLen;  // Set when not enough buffer for component A

    struct list_head
        mIdleVbsList;  // DMXPKT_NODE_T. used in COMP_BufferSupplyOutput, COMP_BufferSupplyInput
    struct list_head mReadyVbsList;  // used in COMP_BufferSupplyOutput
    struct list_head mUsingVbsList;  // used in COMP_BufferSupplyInput
    struct list_head mUsedVbsList;   // not used now.
    int mNodeNum;
    pthread_mutex_t mVbsListLock;
    volatile BOOL mWaitVbsValidFlag;  // for COMP_BufferSupplyInput
    BOOL mbWaitVbsFullFlag;           // for COMP_BufferSupplyInput
    pthread_cond_t mVbsFullCond;      // for COMP_BufferSupplyInput

    BOOL mbWaitUsedVbsFlag;  // for COMP_BufferSupplyOutput

    void *pVideoDecData;  // struct VIDEOSOFTDECDATATYPE*
    message_queue_t cmd_queue;
    pthread_t thread_id;
} VIDEOSOFTDEC_INPUT_DATA;

ERRORTYPE VideoSoftDec_InputDataInit(VIDEOSOFTDEC_INPUT_DATA *pInputData,
                                     void *pVideoDecData /*VIDEOSOFTDECDATATYPE*/);
ERRORTYPE VideoSoftDec_InputDataDestroy(VIDEOSOFTDEC_INPUT_DATA *pInputData);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _VIDEOSOFTDEC_INPUTTHREAD_H_ */
