/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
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
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

struct thread {
    pthread_t tid;
    void (*threadfn)(void *data);
    void *data;
};

struct thread *thread_create_ex(void (*threadfn)(void *data), void *data,
		                   const char *namefmt, int stacksize, int priority, int detached)
{
    struct thread* thread = malloc(sizeof(struct thread));
    if (!thread) return NULL;

    thread->threadfn = threadfn;
    thread->data = data;

    pthread_attr_t attr;
    struct sched_param sched;
    sched.sched_priority = priority;
    pthread_attr_init(&attr);
    pthread_attr_setschedparam(&attr, &sched);
    if (stacksize > 0) {
        pthread_attr_setstacksize(&attr, stacksize * 8);
    }
    if (detached) {
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    }
    if (pthread_create(&thread->tid, &attr,
                      (void* (*)(void*))threadfn, data) != 0) {
        free(thread);
        pthread_attr_destroy(&attr);
        return NULL;
    }

    pthread_attr_destroy(&attr);
    if (namefmt)
        pthread_setname_np(thread->tid, namefmt);
    return thread;
}

struct thread *thread_create(void (*threadfn)(void *data), void *data,
                   const char *namefmt, int stacksize, int priority)
{
    return thread_create_ex(threadfn, data, namefmt, stacksize, priority, 0);
}

int thread_stop_ex(struct thread *thread, int detached)
{
	if (!thread)
		return 0;

	if (!detached) {
		pthread_cancel(thread->tid);
		pthread_join(thread->tid, NULL);
	}

	free(thread);

	return 0;
}

int thread_stop(struct thread *thread)
{
	return thread_stop_ex(thread, 0);
}

int thread_msleep(unsigned int ms)
{
	return usleep(1000 * ms);
}

int thread_sleep(unsigned int sec)
{
    return sleep(sec);
}
