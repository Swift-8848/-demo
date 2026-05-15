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
#include "schedule.h"
#include <stdlib.h>
#include <pthread.h>

struct schedule {
    pthread_mutex_t lock;
    struct task_node* task_queue;
    volatile int running;
};

struct task_node {
    schedule_callback_t callback;
    void* arg;
    struct task_node* next;
};

struct schedule* schedule_create(void)
{
    struct schedule* sched = malloc(sizeof(struct schedule));
    if (!sched) return NULL;

    pthread_mutex_init(&sched->lock, NULL);
    sched->task_queue = NULL;
    sched->running = 1;
    return sched;
}

void schedule_destroy(struct schedule* sched)
{
    if (!sched) return;

    pthread_mutex_lock(&sched->lock);
    sched->running = 0;

    struct task_node* task = sched->task_queue;
    while (task) {
        struct task_node* next = task->next;
        free(task);
        task = next;
    }
    pthread_mutex_unlock(&sched->lock);

    pthread_mutex_destroy(&sched->lock);
    free(sched);
}

int schedule_post(struct schedule* sched, schedule_callback_t fn, void* arg)
{
    if (!sched || !fn) return -1;

    struct task_node* new_task = malloc(sizeof(struct task_node));

    if (!new_task) return -1;
    new_task->callback = fn;
    new_task->arg = arg;
    new_task->next = NULL;

    pthread_mutex_lock(&sched->lock);
    if (!sched->task_queue) {
        sched->task_queue = new_task;
    } else {
        struct task_node* tail = sched->task_queue;
        while (tail->next) tail = tail->next;
        tail->next = new_task;
    }

    pthread_mutex_unlock(&sched->lock);
    return 0;
}

void schedule_run(struct schedule* sched, void* user_data)
{
	struct task_node* task = NULL;

    if (!sched) return;
    while (sched->running && sched->task_queue) {
        pthread_mutex_lock(&sched->lock);

        if (!sched->running) {
            pthread_mutex_unlock(&sched->lock);
            break;
        }

        task = sched->task_queue;

        sched->task_queue = task->next;
        pthread_mutex_unlock(&sched->lock);

        if (task->callback) {
            task->callback(task->arg);
        }
        free(task);
    }
}
