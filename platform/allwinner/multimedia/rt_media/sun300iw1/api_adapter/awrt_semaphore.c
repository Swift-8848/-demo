/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/
//#include <CDX_LogNDebug.h>
#define LOG_TAG "awrt_sem"

#include <pthread.h>
#include <time.h>
#include <errno.h>

#include "awrt_log.h"
#include "aw_util.h"
#include "awrt_semaphore.h"

/**
  Initializes the semaphore at a given value

  @param pSem the semaphore to initialize
  @param val the initial value of the semaphore

  @return
    0: success
    -1: fail
*/
int awrt_sem_init(awrt_sem_t *pSem, unsigned int val)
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
void awrt_sem_destroy(awrt_sem_t *pSem)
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
void awrt_sem_down(awrt_sem_t *pSem)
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
int awrt_sem_down_timedwait(awrt_sem_t *pSem, unsigned int timeout)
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
void awrt_sem_up(awrt_sem_t *pSem)
{
    pthread_mutex_lock(&pSem->mutex);

    pSem->semval++;
    aw_logv("semup signal:%p val:%d", pSem, pSem->semval);
    pthread_cond_signal(&pSem->condition);

    pthread_mutex_unlock(&pSem->mutex);
}

void awrt_sem_up_unique(awrt_sem_t *pSem)
{
    pthread_mutex_lock(&pSem->mutex);

    if(0 == pSem->semval)
    {
        pSem->semval++;
        pthread_cond_signal(&pSem->condition);
    }

    pthread_mutex_unlock(&pSem->mutex);
}


void awrt_sem_wait_unique(awrt_sem_t *pSem)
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
int awrt_sem_timedwait_unique(awrt_sem_t *pSem, unsigned int timeout)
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
void awrt_sem_reset(awrt_sem_t *pSem)
{
	pthread_mutex_lock(&pSem->mutex);

	pSem->semval=0;

	pthread_mutex_unlock(&pSem->mutex);
}

unsigned int awrt_sem_get_val(awrt_sem_t* pSem)
{
    pthread_mutex_lock(&pSem->mutex);
    unsigned int val = pSem->semval;
    pthread_mutex_unlock(&pSem->mutex);
    return val;
}

