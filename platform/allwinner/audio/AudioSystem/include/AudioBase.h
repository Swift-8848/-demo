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
#ifndef __AUDIOBASE_H
#define __AUDIOBASE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <stdbool.h>
#include <assert.h>
#include <pthread.h>
#include <list.h>
#include <errno.h>

#include <tinyalsa/asoundlib.h>

#define AUDIO_SYSTEM_VERSION "AW-V0.1.20"

//#define RB_DEBUG

#ifndef TAG
#define TAG	"AS"
#endif

#ifndef unlikely
#define unlikely(x)             __builtin_expect ((x), 0)
#endif

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x)/sizeof((x)[0]))
#endif

#ifndef LONG_MAX
#define LONG_MAX	((long)(~0UL>>1))
#endif
#ifndef ULONG_MAX
#define ULONG_MAX	(~0UL)
#endif
#ifndef UINT_MAX
#define UINT_MAX	(~0U)
#endif

#define LOG_COLOR_NONE		"\e[0m"
#define LOG_COLOR_GREEN		"\e[32m"
#define LOG_COLOR_BLUE		"\e[34m"
#define LOG_COLOR_RED		"\e[31m"

#if 1
#define as_alloc(size)		calloc(1, size)
#define as_free(ptr)		free(ptr)
#else
static inline void *as_alloc(size)
{
	printf("alloc %u bytes\n", size);
	return calloc(1, size);
}

static inline void as_free(void *ptr)
{
	free(ptr);
}
#endif

#if defined(CONFIG_ARCH_ARM_CORTEX_A7)
#define AS_CORE "A7-"
#elif defined(CONFIG_ARCH_ARM_CORTEX_M33)
#define AS_CORE "M33-"
#elif defined(CONFIG_ARCH_RISCV)
#define AS_CORE "RV-"
#elif defined(CONFIG_ARCH_DSP)
#define AS_CORE "DSP-"
#else
#define AS_CORE ""
#endif

extern int g_as_debug_mask;
#define _debug(fmt, args...) \
do { \
	if (unlikely(g_as_debug_mask)) \
		printf(LOG_COLOR_GREEN "[%s%s-DBG][%s](%d) " fmt "\n" \
			LOG_COLOR_NONE, AS_CORE, TAG, __func__, __LINE__, ##args); \
} while (0)


#define _info(fmt, args...)	\
    printf(LOG_COLOR_BLUE "[%s%s-INF][%s](%d) " fmt "\n" LOG_COLOR_NONE, \
			AS_CORE, TAG, __func__, __LINE__, ##args)

#define _err(fmt, args...)	\
    printf(LOG_COLOR_RED "[%s%s-ERR][%s](%d) " fmt "\n" LOG_COLOR_NONE, \
			AS_CORE, TAG, __func__, __LINE__, ##args)

#if 1
#define fatal(msg) \
do {\
	printf("[%s%s-FATAL][%s](%d) %s \n", AS_CORE, TAG, __func__, __LINE__,msg);\
	assert(0);\
} while (0)
#else
#define fatal(msg) \
	assert(0);
#endif


/** PCM stream (direction) */
typedef enum as_snd_pcm_stream {
        /** Playback stream */
        AS_SND_PCM_STREAM_PLAYBACK = 0,
        /** Capture stream */
        AS_SND_PCM_STREAM_CAPTURE,
        AS_SND_PCM_STREAM_LAST = AS_SND_PCM_STREAM_CAPTURE
} as_snd_pcm_stream_t;

typedef unsigned long snd_pcm_uframes_t;
typedef signed long snd_pcm_sframes_t;

#ifndef configAPPLICATION_AUDIO_PRIORITY
#define configAPPLICATION_AUDIO_PRIORITY	(configMAX_PRIORITIES > 20 ? configMAX_PRIORITIES - 8 : configMAX_PRIORITIES - 3)
#endif
#define configAPPLICATION_AUDIO_HIGH_PRIORITY	(configAPPLICATION_AUDIO_PRIORITY + 2)

#define AS_MAYBE_UNUSED(v) 	(void)(v)

struct rb_attr {
	volatile snd_pcm_uframes_t hw_ptr;
	snd_pcm_uframes_t appl_ptr;
	void *rb_buf;
	uint32_t rb_bytes;
};


#define MAX_QUEUE_ELEMENTS 10

typedef struct qelem_t as_qelem_t;
struct qelem_t{
	as_qelem_t* q_forw;
	void* data;
};

/** This structure contains the queue
 */
typedef struct queue_t{
	as_qelem_t* first; /**< Output buffer queue head */
	as_qelem_t* last; /**< Output buffer queue tail */
	int nelem; /**< Number of elements in the queue */
	pthread_mutex_t mutex;
} as_queue_t;

int as_queue_init(as_queue_t* queue);
void as_queue_deinit(as_queue_t* queue);
int as_queue(as_queue_t* queue, void* data);
void* as_dequeue(as_queue_t* queue);
int as_getquenelem(as_queue_t* queue);

typedef struct as_sem as_sem_t;
as_sem_t *as_sem_init(unsigned int val);
void as_sem_deinit(as_sem_t *sem);
int as_sem_timeout_down(as_sem_t *sem, long ms);
void as_sem_up(as_sem_t *sem);
void as_sem_down(as_sem_t* sem);
void as_sem_wait(as_sem_t* sem);
void as_sem_signal(as_sem_t* sem);

typedef pthread_mutex_t *as_mutex_t;
as_mutex_t as_mutex_init();
int as_mutex_lock(as_mutex_t mutex);
int as_mutex_unlock(as_mutex_t mutex);
void as_mutex_destroy(as_mutex_t mutex);

#define as_schd_init(cnt) 	 	as_sem_init(cnt)
#define as_schd_timeout_down(schd, ms) 	as_sem_timeout_down(schd, ms)
#define as_schd_wakeup(schd) 	 	as_sem_up(schd)
#define as_schd_destroy(schd) 	 	as_sem_deinit(schd)

typedef struct as_pcm_config {
	uint32_t rate;
	uint32_t period_frames;
	uint32_t buffer_frames;
	snd_pcm_uframes_t boundary;
	uint8_t periods;
	enum pcm_format format;
	uint8_t channels;
	uint8_t frame_bytes;
} as_pcm_config_t;

#define as_msleep(ms) 	usleep(ms * 1000)

static inline unsigned int format_to_bits(enum pcm_format format)
{
	int bits = 0;
	switch (format) {
	case PCM_FORMAT_S8:
		bits = 8;
		break;
	case PCM_FORMAT_S16_LE:
		bits = 16;
		break;
	case PCM_FORMAT_S32_LE:
		bits = 32;
		break;
	default:
		printf("unsupported format:%d\n", format);
		break;
	}
	return bits;
}

static inline enum pcm_format bits_to_format(unsigned int bits)
{
	enum pcm_format format;

	if (bits == 16) {
		format = PCM_FORMAT_S16_LE;
	} else if (bits == 32) {
		format = PCM_FORMAT_S32_LE;
	} else {
		printf("unsupported format:%d\n", bits);
		format = PCM_FORMAT_MAX;
	}
	return format;
}

#endif /* __AUDIOBASE_H */
