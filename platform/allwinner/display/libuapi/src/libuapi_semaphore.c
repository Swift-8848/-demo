#define LOG_TAG "libuapiSem"

#include <pthread.h>
#include <time.h>
#include <errno.h>

#include "libuapi_log.h"
#include "libuapi_semaphore.h"

/**
  Initializes the semaphore at a given value

  @param pSem the semaphore to initialize
  @param val the initial value of the semaphore

  @return
    0: success
    -1: fail
*/
int libuapiSem_Init(libuapiSem *pSem, unsigned int val)
{
    int ret;
    pthread_condattr_t  condAttr;
    pthread_condattr_init(&condAttr);
    pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
    ret = pthread_cond_init(&pSem->condition, &condAttr);
    if (ret!=0)
    {
        aw_loge("fatal error! pthread cond init fail[%d]", ret);
    }
    ret = pthread_mutex_init(&pSem->mutex, NULL);
    if (ret!=0)
    {
        aw_loge("fatal error! pthread mutex init fail[%d]", ret);
    }

    pSem->semval = val;

    return 0;
}

/**
  Destroy the semaphore

  @param pSem the semaphore to destroy
*/
void libuapiSem_Destroy(libuapiSem *pSem)
{
	pthread_mutex_lock(&pSem->mutex);
	pthread_cond_destroy(&pSem->condition);
	pthread_mutex_unlock(&pSem->mutex);

	pthread_mutex_destroy(&pSem->mutex);
}

/**
  Decreases the value of the semaphore. Blocks if the semaphore value is zero.

  @param pSem the semaphore to decrease
*/
void libuapiSem_Down(libuapiSem *pSem)
{
    pthread_mutex_lock(&pSem->mutex);

    aw_logv("semdown:%p val:%d", pSem, pSem->semval);
    while (pSem->semval == 0)
    {
        aw_logv("semdown wait:%p val:%d", pSem, pSem->semval);
        pthread_cond_wait(&pSem->condition, &pSem->mutex);
        aw_logv("semdown wait end:%p val:%d", pSem, pSem->semval);
    }

    pSem->semval--;
    pthread_mutex_unlock(&pSem->mutex);
}

/**
  @return
    0: success
    <0: fail
    ETIMEDOUT: timeout
*/
int libuapiSem_DownTimedwait(libuapiSem *pSem, unsigned int timeout)
{
    int ret = 0;
    pthread_mutex_lock(&pSem->mutex);

    aw_logv("semdown:%p val:%d", pSem, pSem->semval);
    while(pSem->semval == 0)
    {
        aw_logv("semdown wait:%p val:%d", pSem, pSem->semval);
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        int relative_sec = timeout/1000;
        int relative_nsec = (timeout%1000)*1000000;
        ts.tv_sec += relative_sec;
        ts.tv_nsec += relative_nsec;
        ts.tv_sec += ts.tv_nsec/(1000*1000*1000);
        ts.tv_nsec = ts.tv_nsec%(1000*1000*1000);
        ret = pthread_cond_timedwait(&pSem->condition, &pSem->mutex, &ts);
        if(ETIMEDOUT == ret)
        {
            //aw_logd("pthread cond timedwait timeout[%d]", ret);
            break;
        }
        else if(0 == ret)
        {
        }
        else
        {
            aw_loge("fatal error! pthread cond timedwait[%d]", ret);
        }
        aw_logv("semdown wait end:%p val:%d", pSem, pSem->semval);
    }
    if(pSem->semval > 0)
    {
        if(ret != 0)
        {
            if(ETIMEDOUT == ret)
            {
                aw_logw("Be careful! semval[%d]>0 when ETIMEDOUT[%d], check code!", pSem->semval, ret);
            }
            else
            {
                aw_loge("fatal error! semval[%d]>0 when ret[%d], check code!", pSem->semval, ret);
            }
            ret = 0;
        }
        pSem->semval--;
    }
    pthread_mutex_unlock(&pSem->mutex);
    return ret;
}

/**
  Increases the value of the semaphore

  @param pSem the semaphore to increase
*/
void libuapiSem_Up(libuapiSem *pSem)
{
    pthread_mutex_lock(&pSem->mutex);

    pSem->semval++;
    aw_logv("semup signal:%p val:%d", pSem, pSem->semval);
    pthread_cond_signal(&pSem->condition);

    pthread_mutex_unlock(&pSem->mutex);
}

void libuapiSem_UpUnique(libuapiSem *pSem)
{
    pthread_mutex_lock(&pSem->mutex);

    if(0 == pSem->semval)
    {
        pSem->semval++;
        pthread_cond_signal(&pSem->condition);
    }

    pthread_mutex_unlock(&pSem->mutex);
}


void libuapiSem_WaitUnique(libuapiSem *pSem)
{
    int ret = 0;
    pthread_mutex_lock(&pSem->mutex);
    while(0 == pSem->semval)
    {
        ret = pthread_cond_wait(&pSem->condition, &pSem->mutex);
        if(ret != 0)
        {
            aw_loge("fatal error! pthread cond wait fail[%d]", ret);
        }
    }
    pthread_mutex_unlock(&pSem->mutex);
}

/**
  @param timeout unit:ms

  @return
    0: success
    <0: fail
    ETIMEDOUT: timeout
*/
int libuapiSem_TimedwaitUnique(libuapiSem *pSem, unsigned int timeout)
{
    int ret = 0;
    pthread_mutex_lock(&pSem->mutex);
    while(0 == pSem->semval)
    {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        int relative_sec = timeout/1000;
        int relative_nsec = (timeout%1000)*1000000;
        ts.tv_sec += relative_sec;
        ts.tv_nsec += relative_nsec;
        ts.tv_sec += ts.tv_nsec/(1000*1000*1000);
        ts.tv_nsec = ts.tv_nsec%(1000*1000*1000);
        ret = pthread_cond_timedwait(&pSem->condition, &pSem->mutex, &ts);
        if(ETIMEDOUT == ret)
        {
            //aw_logd("Be careful! pthread cond timedwait timeout[%d]", ret);
            break;
        }
        else if(0 == ret)
        {
        }
        else
        {
            aw_loge("fatal error! pthread cond timedwait[%d]", ret);
        }
    }
    if (pSem->semval > 0)
    {
        if (ret != 0)
        {
            aw_loge("Be careful! ret[%d] is not right when semval[%d]>0", ret, pSem->semval);
        }
        ret = 0;
    }
    pthread_mutex_unlock(&pSem->mutex);
    return ret;
}

/**
  Reset the value of the semaphore

  @param pSem the semaphore to reset
*/
void libuapiSem_Reset(libuapiSem *pSem)
{
	pthread_mutex_lock(&pSem->mutex);

	pSem->semval=0;

	pthread_mutex_unlock(&pSem->mutex);
}

unsigned int libuapiSem_GetVal(libuapiSem *pSem)
{
    pthread_mutex_lock(&pSem->mutex);
    unsigned int val = pSem->semval;
    pthread_mutex_unlock(&pSem->mutex);
    return val;
}

