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
#include "event_group.h"
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define SCHEDULE_EVENT         (1 << 0)
#define AUDIO_INPUT_READY      (1 << 1)
#define AUDIO_OUTPUT_READY     (1 << 2)

void* sensor_thread(void* arg) {
    struct event_group* eg = (struct event_group*)arg;
    sleep(1);
    printf("[Sensor] Audio input ready\n");
    event_group_set_bit(eg, AUDIO_INPUT_READY);

    sleep(2);
    printf("[Sensor] Schedule event\n");
    event_group_set_bit(eg, SCHEDULE_EVENT);

    return NULL;
}

int main() {
    struct event_group* eg = event_group_create();
    pthread_t tid;
    pthread_create(&tid, NULL, sensor_thread, eg);

    while (1) {
        unsigned char bits =  event_group_wait(eg,
         AUDIO_INPUT_READY | SCHEDULE_EVENT | AUDIO_OUTPUT_READY,
		 AUDIO_INPUT_READY | SCHEDULE_EVENT | AUDIO_OUTPUT_READY, 0, 0xFFFF);
        if (bits & AUDIO_INPUT_READY) {
            printf("[Main] Processing audio input\n");
        }
        if (bits & SCHEDULE_EVENT) {
            printf("[Main] Handling scheduled task\n");
        }
        if (bits & AUDIO_OUTPUT_READY) {
            printf("[Main] Outputting audio\n");
        }
    }

    pthread_join(tid, NULL);
    event_group_delete(eg);
    return 0;
}
