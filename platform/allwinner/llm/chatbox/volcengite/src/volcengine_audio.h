

#ifndef _VOLCENGINE_RTCLITE_H_
#define _VOLCENGINE_RTCLITE_H_

#include <ClockCompPortIndex.h>
#include <cdx_list.h>
#include <errno.h>
#include <fcntl.h>
#include <mm_comm_aenc.h>
#include <mm_comm_aio.h>
#include <mm_common.h>
#include <mpi_adec.h>
#include <mpi_aenc.h>
#include <mpi_ai.h>
#include <mpi_ao.h>
#include <mpi_clock.h>
#include <mpi_sys.h>
#include <plat_type.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include "config.h"
#include "tsemaphore.h"
#include "utility/log.h"

typedef struct VolcengineAudioFrameNode {
    AUDIO_FRAME_S mAFrame;
    struct list_head mList;
} VolcengineAudioFrameNode;

typedef struct VolcengineAudioFrameManager {
    struct list_head mIdleList;
    struct list_head mUsingList;
    int mNodeCnt;
    pthread_mutex_t mLock;

    /* Frame management interface */
    AUDIO_FRAME_S *(*PrefetchFirstIdleFrame)(void *pThiz);
    int (*UseFrame)(void *pThiz, AUDIO_FRAME_S *pFrame);
    int (*ReleaseFrame)(void *pThiz, unsigned int nFrameId);
} VolcengineAudioFrameManager;

typedef struct volcengineAdecStreamNode {
    AUDIO_STREAM_S mAStream;
    struct list_head mList;
} volcengineAdecStreamNode;

typedef struct VolcengineAdecStreamManager {
    struct list_head mIdleList;  // volcengineAdecStreamNode
    struct list_head mUsingList;
    int mNodeCnt;
    pthread_mutex_t mLock;
    AUDIO_STREAM_S *(*PrefetchFirstIdleStream)(void *pThiz);
    int (*UseStream)(void *pThiz, AUDIO_STREAM_S *pStream);
    int (*ReleaseStream)(void *pThiz, unsigned int nFrameId);
} VolcengineAdecStreamManager;

typedef struct Volcengine_AudioContext {
    MPP_SYS_CONF_S mSysConf;
    /* ao */
    AUDIO_DEV mAoDev;
    AO_CHN mAoChn;
    AIO_ATTR_S mAoAttr;
    ADEC_CHN mAdecChn;
    ADEC_CHN_ATTR_S mAdecAttr;
    CLOCK_CHN mAoClkChn;
    CLOCK_CHN_ATTR_S mClockChnAttr;
    /* ai */
    AUDIO_DEV mAiDev;
    AI_CHN mAiChn;
    AIO_ATTR_S mAiAttr;
    AENC_CHN mAencChn;
    AENC_ATTR_S mAencAttr;
    pthread_t mThdId;
    BOOL mOverFlag;
    VolcengineAudioFrameManager mFrameManager;
    VolcengineAdecStreamManager mStreamManager;
#if (AUDIO_USE_STDOPUS == 1)
    struct opus_wraper_decoder *g_opus_decoder;
    struct opus_wraper_encoder *g_opus_encoder;
#endif
} Volcengine_AudioContext;

int volcengine_audio_init(Volcengine_AudioContext *pContext);
int volcengine_audio_start(Volcengine_AudioContext *pContext);
int volcengine_audio_stop(Volcengine_AudioContext *pContext);
int volcengine_audio_deinit(Volcengine_AudioContext *pContext);

typedef int (*__volcengine_stream_cb)(uint8_t *audio_data, size_t data_size);
void volcengine_audio_set_stream_cb(__volcengine_stream_cb cb);
void volcengine_audio_callback(int codec, uint8_t *data_ptr, size_t data_len);

#if (AUDIO_USE_STDOPUS == 1)
#include <stddef.h>
#include <stdint.h>

#include "opus.h"

#define OPUS_APPLICATION OPUS_APPLICATION_VOIP
#define OPUS_COMPLEXITY 2
#define OPUS_SIGNAL_TYPE OPUS_SIGNAL_VOICE
#define DEFAULT_OPUSFRAME_SIZE_MS 20

struct opus_wraper_decoder {
    OpusDecoder *opusdec;
    uint8_t *opus_data;
    int duration_bytes;
    int duration_frame;
    int sample_rate;
    int channels;
};

struct opus_wraper_encoder {
    OpusEncoder *opusenc;
    uint8_t *opus_data;
    int duration_bytes;
    int sample_rate;
    int channels;
};
static void opus_encode_callback(uint8_t *opus_data, size_t opus_size);

struct opus_wraper_decoder *opus_wraper_decoder_create(int sample_rate, int channels,
                                                       int duration_ms);
void opus_wraper_decoder_destroy(struct opus_wraper_decoder *dec);
int opus_wraper_decoder_decode(struct opus_wraper_decoder *dec, const uint8_t *opus,
                               size_t opus_size, uint8_t *pcm, size_t pcm_bytes, size_t *dec_size);
void opus_wraper_decoder_reset_state(struct opus_wraper_decoder *dec);
struct opus_wraper_encoder *opus_wraper_encoder_create(int sample_rate, int channels,
                                                       int duration_ms);
void opus_wraper_encoder_destroy(struct opus_wraper_encoder *enc);
int opus_wraper_encoder_encode(struct opus_wraper_encoder *enc, uint8_t *pcm, size_t pcm_bytes,
                               void (*handler)(uint8_t *opus, size_t opus_size));
int opus_wraper_encoder_is_buffer_empty(const struct opus_wraper_encoder *enc);
void opus_wraper_encoder_reset_state(struct opus_wraper_encoder *enc);
#endif

#endif /* _VOLCENGINE_RTCLITE_H_ */
