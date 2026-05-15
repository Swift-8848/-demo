#ifndef _LIBUAPI_SEMAPHORE_H_
#define _LIBUAPI_SEMAPHORE_H_

#include <pthread.h>

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

typedef struct
{
    pthread_cond_t  condition;
    pthread_mutex_t mutex;
    unsigned int    semval;
} libuapiSem;

int libuapiSem_Init(libuapiSem *pSem, unsigned int val);
void libuapiSem_Destroy(libuapiSem *pSem);

void libuapiSem_Down(libuapiSem *pSem);
int libuapiSem_DownTimedwait(libuapiSem *pSem, unsigned int timeout);

void libuapiSem_Up(libuapiSem *pSem);
void libuapiSem_UpUnique(libuapiSem *pSem);

void libuapiSem_WaitUnique(libuapiSem *pSem);
int libuapiSem_TimedwaitUnique(libuapiSem *pSem, unsigned int timeout);

void libuapiSem_Reset(libuapiSem *pSem);
unsigned int libuapiSem_GetVal(libuapiSem *pSem);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _LIBUAPI_SEMAPHORE_H_ */

