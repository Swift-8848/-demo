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
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <AudioSystem.h>

#include "wav_parser.h"
#include <pthread.h>

#define PTHRAD_ID_MAX 4

static int g_loop_count = 0;
/*static int8_t g_play_sine = 0;*/
static int8_t g_record_then_play = 0;
static int8_t g_bits = 0;
static int8_t g_through = 0;
static int g_run_time = 0;
static int g_at_task_id = 0;
static int g_at_txhub_task_id = 0;
static int g_ar_task_id = 0;
static int g_rate = 0;
static int g_channels = 0;
static char g_wav_path[PTHRAD_ID_MAX][64];
static char g_at_name[12] = "default";
static char g_at_1_name[12] = "default";
static char g_ar_name[12] = "default";
static int g_ar_softvol_type = 0;
static int8_t g_ar_softvol = 0;
pthread_t g_pthread_at[PTHRAD_ID_MAX];
pthread_t g_pthread_at_txhub;
pthread_t g_pthread_ar[PTHRAD_ID_MAX];
static volatile sig_atomic_t in_aborting = 0;

struct as_test_data {
	int loop_count;
	int type;		/* 0:wav, 1:data */
	int pthread_index;
	uint32_t rate,channels;
	void *ptr;
	int data_bytes;
	uint8_t bits;
	int8_t sec;
	int8_t record_then_play;
};

#ifndef CONFIG_ARCH_DSP
static void dump_wav_header(struct wav_info *wav_info)
{
	struct WAVE_FORMAT_DEF *wave_fmt = &wav_info->fmt_block.wav_format;

	char *ptr = (char *)&wav_info->header.riff_id;
	printf("riffType:     %c%c%c%c\n", ptr[0], ptr[1], ptr[2], ptr[3]);
	ptr = (char *)&wav_info->header.riff_format;
	printf("waveType:     %c%c%c%c\n", ptr[0], ptr[1], ptr[2], ptr[3]);
	printf("channels:     %u\n", wave_fmt->channels);
	printf("rate:         %u\n", wave_fmt->samples_per_sec);
	printf("bits:         %u\n", wave_fmt->bits_per_sample);
	printf("align:        %u\n", wave_fmt->block_align);
	printf("data size:    %u\n", wav_info->data_block.data_size);
}

static int check_wav_header(struct wav_info *wav_info, wav_hw_params_t *hwparams)
{
	struct WAVE_FORMAT_DEF *wave_fmt = &wav_info->fmt_block.wav_format;

	if (!wav_info)
		return -1;
	dump_wav_header(wav_info);

	if (strncmp(wav_info->header.riff_id, "RIFF", sizeof(wav_info->header.riff_id)))
	{
		return -1;
	}

	if (strncmp(wav_info->header.riff_format, "WAVE", sizeof(wav_info->header.riff_format)))
	{
		return -1;
	}

	hwparams->rate = wave_fmt->samples_per_sec;
	hwparams->channels =  wave_fmt->channels;
	/* ignore bit endian */
	switch (wave_fmt->bits_per_sample) {
	case 8:
		hwparams->format = PCM_FORMAT_S8;
		break;
	case 16:
		hwparams->format = PCM_FORMAT_S16_LE;
		break;
	case 24:
		switch (wave_fmt->block_align/wave_fmt->channels) {
			case 4:
				hwparams->format = PCM_FORMAT_S24_LE;
				break;
			case 3:
				/*hwparams->format = SND_PCM_FORMAT_S24_3LE;*/
			default:
				printf("unknown format..\n");
				return -1;
		}
		break;
	case 32:
		hwparams->format = PCM_FORMAT_S32_LE;
		break;
	default:
		printf("unknown sampling depth..\n");
		return -1;
	}

	return 0;
}
#endif

#define PI (3.1415926)
static int sine_generate(void *buf, uint32_t len, uint32_t rate, uint32_t channels, uint8_t bits, float amp)
{
	int sine_hz = 1000;
	int sine_point, sine_cycle, sine_point_bytes;
	int i,j;
	int accuracy = INT16_MAX;
	int frame_bytes;

	if (amp > 1.0)
		amp = 1.0;
	else if (amp < 0.01)
		amp = 0.01;

	frame_bytes = channels * bits / 8;
	sine_point = rate / sine_hz;
	sine_point_bytes = frame_bytes * sine_point;
	sine_cycle = len / sine_point_bytes;
	if (bits == 16) {
		int16_t *data = buf;
		accuracy = INT16_MAX;
		for (j = 0; j < sine_point; j++) {
			int16_t value = (int16_t)(amp * accuracy * sin(2 * (double)PI * j / sine_point));
			if (channels == 1) {
				data[j] = value;
			} else if (channels == 2) {
				data[2 * j] = value;
				data[2 * j + 1] = value;
			} else {
				printf("unsupport channels:%d\n", channels);
				while(1);
			}
		}
	} else if (bits == 32) {
		int32_t *data = buf;
		accuracy = INT32_MAX;
		for (j = 0; j < sine_point; j++) {
			int32_t value = (int32_t)(amp * accuracy * sin(2 * (double)PI * j / sine_point));
			if (channels == 1) {
				data[j] = value;
			} else if (channels == 2) {
				data[2 * j] = value;
				data[2 * j + 1] = value;
			} else {
				printf("unsupport channels:%d\n", channels);
				while(1);
			}
		}
	}

	for (i = 1; i < sine_cycle; i++) {
		memcpy(buf + i * sine_point_bytes, buf, sine_point_bytes);
		/*printf("[%s] line:%d buf:%p, dest:%p, ofs:%u\n", __func__, __LINE__,*/
			/*buf, buf + i * sine_point_bytes, i * sine_point_bytes);	*/
	}

	return sine_cycle * sine_point_bytes;
}

static void play_sine(tAudioTrack *at, uint32_t rate, uint8_t channels, uint8_t bits, int sec)
{
	int frame_loop = 480;
	int count, frame_bytes;
	void *buf;
	int len, size = 0;

	frame_bytes = frame_loop * channels * (bits == 16 ? 2 : 4);
	count = rate * sec / frame_loop;

	buf = malloc(frame_bytes);
	/*printf("[%s] line:%d malloc %u bytes\n", __func__, __LINE__, frame_bytes);*/
	if (!buf)
		return;

	len = sine_generate(buf, frame_bytes, rate, channels, bits, 0.8);
	while (count-- && !in_aborting) {
		size = AudioTrackWrite(at, buf, len);
		if (size != len) {
			printf("at write return %d\n", size);
			break;
		}
	}
	free(buf);
}

#if 0
static void test_at_api(tAudioTrack *at)
{
#if 0
	uint32_t rate;
	uint8_t channels, bits;
	int size;
	/* re-setup */
	rate = 16000;
	channels = 2;
	bits = 16;

	printf("do setup again, rate=%d\n", rate);
	ret = AudioTrackSetup(at, rate, channels, bits);
	if (ret < 0)
		return ret;
	ret = AudioTrackStop(at);
	if (ret < 0)
		return ret;
	ret = AudioTrackSetup(at, rate, channels, bits);
	if (ret < 0)
		return ret;
	play_sine(at, rate, channels, bits, sec);

	size = AudioTrackDelay(at);
	printf("delay:%d\n", size);
	hal_msleep(20);
	size = AudioTrackDelay(at);
	printf("delay:%d\n", size);

	ret = AudioTrackStop(at);
	if (ret < 0)
		return ret;

	ret = AudioTrackSetup(at, rate, channels, bits);
	if (ret < 0)
		return ret;
	ret = AudioTrackStop(at);
	if (ret < 0)
		return ret;
#endif
}
#endif

static void *at_sine_task(void *arg)
{
	tAudioTrack *at;
	int channels = g_channels;
	int rate = g_rate;
	int sec = g_run_time;
	uint8_t bits = g_bits;
	int ret;
	enum AUDIO_CONTROL_TYPE type;

#if 1
	if (!g_through) {
		at = AudioTrackCreate(g_at_name);
		if (!at) {
			printf("at create failed\n");
			goto err;
		}
	} else {
		at = AudioTrackCreateWithStreamNoMix(g_at_name, AUDIO_STREAM_SYSTEM);
		if (!at) {
			printf("at create failed\n");
			goto err;
		}
	}
#else
	/*at = AudioTrackCreateWithStream(g_at_name, AUDIO_STREAM_MUSIC);*/
	at = AudioTrackCreateWithStreamNoMix(g_at_name, AUDIO_STREAM_MUSIC);
#endif

#if 0
	AudioTrackResampleCtrl(at, 1);
#endif
	type = AUDIO_CONTROL_NORMAL;
	AudioTrackMixControl(at, &type, sizeof(type));
	AudioTrackTbufCtrl(at, 0);

	ret = AudioTrackSetup(at, rate, channels, bits);
	if (ret < 0) {
		AudioTrackDestroy(at);
		goto err;
	}
	play_sine(at, rate, channels, bits, sec);

	AudioTrackStop(at);

	AudioTrackDestroy(at);
	printf("[%s] line:%d finish.\n", __func__, __LINE__);
err:
	return NULL;
}

static void at_sine_task_create(int pthread_index)
{
	char buf[32];
	pthread_t *thread_as = &g_pthread_at[pthread_index];

	snprintf(buf, sizeof(buf), "at_sine%d", g_at_task_id);
	g_at_task_id++;
	pthread_create(thread_as,
                   NULL,
                   at_sine_task,
                   NULL);
	pthread_setname_np(*thread_as, buf);
}

static void play_fs_wav(tAudioTrack *at, tAudioTrack *at_1, int count, int index)
{
	wav_hw_params_t wav_hwparams;
	uint32_t rate, channels;
	enum pcm_format  format;
	int size, bits = 16, buf_size;
	uint8_t *buf = NULL;
	FILE *infile;
	struct wav_info audio_info;
	uint32_t playback_count = 0;

	infile = fopen(g_wav_path[index], "rb");
	if (!infile)
	{
		printf("open file %s error!\n", g_wav_path[index]);
		return;
	}

	if (fread(&audio_info.header,
					  sizeof(struct RIFF_HEADER_DEF), 1, infile) != 1)
	{
		printf("read header info error");
		goto out;
	}

	if (fread(&audio_info.fmt_block,
			  sizeof(struct FMT_BLOCK_DEF), 1, infile) != 1)
	{
		printf("read fmt_block info error");
		goto out;
	}

	if (fread(&audio_info.data_block,
			  sizeof(struct DATA_BLOCK_DEF), 1, infile) != 1)
	{
		printf("read data_block info error");
		goto out;
	}

	if (!strncmp(audio_info.data_block.data_id, "data", sizeof(audio_info.data_block.data_id)))
	{
		playback_count = audio_info.data_block.data_size;
	}
	else
	{
		printf("read data_block info error\n");
		goto out;
	}

	if (check_wav_header(&audio_info, &wav_hwparams) != 0) {
		printf("check wav header failed\n");
		goto out;
	}

	rate = wav_hwparams.rate;
	format = wav_hwparams.format;
	channels = wav_hwparams.channels;

	if (format == PCM_FORMAT_S16_LE) {
		bits = 16;
		AudioTrackSetup(at, rate, channels, 16);
		if (at_1)
			AudioTrackSetup(at_1, rate, channels, 16);
	} else if (format == PCM_FORMAT_S32_LE) {
		bits = 32;
		AudioTrackSetup(at, rate, channels, 32);
		if (at_1)
			AudioTrackSetup(at_1, rate, channels, 32);
	}

	if (at_1)
		AudioTrackStart(at_1);

	buf_size = bits / 8 * channels * rate / 50; /* 20ms buffer */
	buf = malloc(buf_size);
	if (!buf) {
		printf("no memory\n");
		return;
	}

	while (count-- > 0 && !in_aborting) {
		uint32_t total = playback_count;
		while (total) {
			size = fread(buf, 1, buf_size, infile);
			if (size <= 0)
				break;
			size = AudioTrackWrite(at, (void *)buf, size);
			if (size < 0)
				break;
			total -= size;
		}
		fseek(infile, -playback_count, SEEK_CUR);
	}

out:
	if (infile)
		fclose(infile);
	if (buf)
		free(buf);

	return;
}

static void *at_task(void *arg)
{
	tAudioTrack *at;
	struct as_test_data *data = arg;
	enum AUDIO_CONTROL_TYPE type;
	uint32_t play_vol = 0;
	uint16_t play_min = 0, play_max = 0;

	if (!g_through) {
		at = AudioTrackCreate(g_at_name);
		if (!at) {
			printf("at create failed\n");
			goto err;
		}
	} else {
		at = AudioTrackCreateWithStreamNoMix(g_at_name, AUDIO_STREAM_SYSTEM);
		if (!at) {
			printf("at create failed\n");
			goto err;
		}
	}

	type = AUDIO_CONTROL_NORMAL;
	AudioTrackMixControl(at, &type, sizeof(type));

	AudioTrackTbufCtrl(at, 0);

	if (g_ar_softvol) {
		AudioTrackVolumeGet(at, &play_vol);
		printf("[%s] line:%d play softval:%u,%u\n", __func__, __LINE__, (play_vol & 0xffff),
					((play_vol >> 16) & 0xffff));
		AudioTrackVolumeGetRange(at, &play_min, &play_max);
		printf("[%s] line:%d play softval min=%u, max=%u\n", __func__, __LINE__, play_min, play_max);

		AudioTrackVolumeSet(at, play_max/2);
	}

	if (data->type == 0)  {
#ifndef CONFIG_ARCH_DSP
		if (!access(g_wav_path[data->pthread_index], F_OK))
			play_fs_wav(at, NULL, data->loop_count, data->pthread_index);
#endif
	} else if (data->type == 1 && data->ptr != NULL){
		/* play pcm data */
		int value = 0;
		int count = data->loop_count;
		AudioTrackSetup(at, data->rate, data->channels, data->bits);
		while (count--) {
			AudioTrackWrite(at, data->ptr, data->data_bytes);
			value++;
			printf("[%s] line:%d playback count=%d\n", __func__, __LINE__, value);
		}
	}
	AudioTrackStop(at);

	AudioTrackDestroy(at);
err:
	if (data->ptr)
		free(data->ptr);
	free(data);
	return NULL;
}

static void at_task_create(struct as_test_data *data, int pthread_index)
{
	char buf[32];
	struct as_test_data *d;
	pthread_t *thread_at = &g_pthread_at[pthread_index];

	d = malloc(sizeof(struct as_test_data));
	if (!data) {
		d->type = 0;
		d->ptr = NULL;
		d->pthread_index = pthread_index;
		d->loop_count = g_loop_count;
	} else {
		memcpy(d, data, sizeof(struct as_test_data));
	}
	snprintf(buf, sizeof(buf), "at_task%d", g_at_task_id);
	g_at_task_id++;
	pthread_create(thread_at,
                   NULL,
                   at_task,
                   d);
	pthread_setname_np(*thread_at, buf);

}

static void *at_txhub_task(void *arg)
{
	tAudioTrack *at, *at_1;
	struct as_test_data *data = arg;
	enum AUDIO_CONTROL_TYPE type;

	at = AudioTrackCreate(g_at_name);
	if (!at) {
		printf("at create failed\n");
		goto err;
	}

	at_1 = AudioTrackCreateWithStreamNoMix(g_at_1_name, AUDIO_STREAM_SYSTEM);
	if (!at_1) {
		printf("at_1 create failed\n");
		goto err;
	}

	AudioTrackTbufCtrl(at, 0);

	type = AUDIO_CONTROL_AEC;
	AudioTrackMixControl(at_1, &type, sizeof(type));

	if (data->type == 0)  {
		if (!access(g_wav_path[data->pthread_index], F_OK))
			play_fs_wav(at, at_1, data->loop_count, data->pthread_index);
	} else if (data->type == 1 && data->ptr != NULL){
		/* play pcm data */
		int value = 0;
		int count = data->loop_count;
		AudioTrackSetup(at, data->rate, data->channels, data->bits);
		AudioTrackSetup(at_1, data->rate, data->channels, data->bits);
		AudioTrackStart(at_1);
		while (count--) {
			AudioTrackWrite(at, data->ptr, data->data_bytes);
			value++;
			printf("[%s] line:%d playback count=%d\n", __func__, __LINE__, value);
		}
	}

	AudioTrackStop(at);
	AudioTrackDestroy(at);

	AudioTrackStop(at_1);
	AudioTrackDestroy(at_1);
err:
	if (data->ptr)
		free(data->ptr);
	free(data);
	return NULL;
}

static void at_txhub_task_create(struct as_test_data *data)
{
	char buf[32];
	struct as_test_data *d;
	pthread_t *thread_at_txhub = &g_pthread_at_txhub;

	d = malloc(sizeof(struct as_test_data));
	if (!data) {
		d->type = 0;
		d->ptr = NULL;
		d->pthread_index = 0;
		d->loop_count = g_loop_count;
	} else {
		memcpy(d, data, sizeof(struct as_test_data));
	}
	snprintf(buf, sizeof(buf), "at_txhub_task%d", g_at_txhub_task_id);
	g_at_txhub_task_id++;
	pthread_create(thread_at_txhub,
                   NULL,
                   at_txhub_task,
                   d);
	pthread_setname_np(*thread_at_txhub, buf);

}


#include <sys/time.h>
#if 0
#include "speexrate/speex_resampler.h"
/*#include <xtensa/xtbsp.h>*/
/*#include "xtensa_timer.h"*/
static unsigned int div_of_us_cycle = 400000000 / 1000000;
#if 0
#define TIMESTAMP_INIT()	\
	hal_tick_t _start, _end;
#define TIMESTAMP_START()	\
do { \
	_start = hal_tick_get(); \
} while (0)
#define TIMESTAMP_END()		\
do { \
	_end = hal_tick_get(); \
	printf("TICK: %u\n", _end - _start); \
} while (0)
#else
#define TIMESTAMP_INIT()	 \
	int64_t _start, _end;
#define TIMESTAMP_START()	\
do { \
	_start = hal_gettime_ns(); \
} while (0)

#define TIMESTAMP_END()		\
do { \
	_end = hal_gettime_ns(); \
} while (0)

#define TIMESTAMP_PRINTF()	\
do { \
	uint64_t delta; \
	uint64_t sec, ms, us; \
	delta = _end - _start; \
	sec = delta / 1000000000ULL; \
	ms = delta % 1000000000ULL / 1000000UL; \
	us = delta % 1000000UL / 1000; \
	printf("speed %d sec, %d ms, %d us\n", \
		sec, ms, us); \
} while (0)
#endif

static void resample_test()
{
	int ret;
	SpeexResamplerState *st;
	int16_t *src;
	int16_t *dst;
	uint32_t frame_bytes = 2*2;
	int count;
	int in_rate = 16000;
	int out_rate = 48000;
	uint32_t dst_frames = g_tmp_arg;
	uint32_t src_frames, bak_dst_frames, bak_src_frames;
	int i;
	uint32_t src_bytes;

#if 1
	src_frames = in_rate * dst_frames / out_rate;
#else
	src_frames = 320;
#endif
#if 0
	if (in_rate * dst_frames % out_rate != 0)
		src_frames++;
#endif
	src_bytes = src_frames * frame_bytes;

	bak_src_frames = src_frames;
	bak_dst_frames = dst_frames;

	src = malloc(src_bytes);
	dst = malloc(dst_frames * frame_bytes);
	st = speex_resampler_init_frac(2, in_rate, out_rate, in_rate, out_rate, 3, &ret);
	for (i = 0; i < src_bytes / 2; i++)
		src[i] = i%0xffff;

	count = g_loop_count;

	printf("in_rate:%u, in_frames:%u, out_rate:%u, out_frames:%u\n",
		in_rate, src_frames, out_rate, dst_frames);

	TIMESTAMP_INIT();
	uint32_t start, delta;
#if 0
        start = xthal_get_ccount();
#else
#endif
	TIMESTAMP_START();
	while (count-- > 0) {
		ret = speex_resampler_process_interleaved_int(st, src, &src_frames, dst, &dst_frames);
		if (ret != 0) {
			printf("resample failed, ret = %d\n", ret);
			break;
		}
		if (src_frames != bak_src_frames) {
			/*_debug("src_frames=%d, expected src_frames=%d", src_frames, bak_src_frames);*/
			src_frames = bak_src_frames;
		} else {
			/*_info("get src_frames = expected src_frames = %d", src_frames);*/
		}
		if (dst_frames != bak_dst_frames) {
			/*_err("dst_frames=%d, expected dst_frames=%d", dst_frames, bak_dst_frames);*/
			dst_frames = bak_dst_frames;
		} else {
			/*_info("get dst_frames = expected dst_frames = %d", dst_frames);*/
		}
		/*memcpy(src, dst, src_bytes);*/
	}
	TIMESTAMP_END();
#if 0
        delta = xthal_get_ccount() - start;
	printf("delta=%u, spend time:%uus\n", delta, delta / div_of_us_cycle);
#else
	TIMESTAMP_PRINTF();
#endif

	/*printf("src:%p, src_frames:%u, dst:%p, dst_frames:%u\n",*/
			/*src, src_frames, dst, dst_frames);*/
	speex_resampler_destroy(st);
}
#endif

static ssize_t writefile(FILE *file, const void *buf, size_t count)
{
	ssize_t written;
	size_t offset = 0;

	while (offset < count) {
		written = fwrite((char *)buf + offset, 1, count - offset, file);
		if (written <= 0)
			return written;

		offset += written;
	}

	return offset;
}

/* write a WAVE-header */
static int start_wave_header(FILE *file, size_t cnt ,uint32_t rate, uint8_t bits, uint32_t channels)
{
	struct RIFF_HEADER_DEF head;
	struct FMT_BLOCK_DEF f;
	struct DATA_BLOCK_DEF cd;
	uint32_t tmp;
	uint8_t tmp2;

	/* WAVE cannot handle greater than 32bit (signed?) int */
	if (cnt == (size_t)-2)
		cnt = 0x7fffff00;

	strncpy(head.riff_id, "RIFF", sizeof(head.riff_id));
	tmp = cnt + sizeof(struct RIFF_HEADER_DEF) + sizeof(struct FMT_BLOCK_DEF) + sizeof(struct DATA_BLOCK_DEF) - 8;
	head.riff_size = tmp;
	strncpy(head.riff_format, "WAVE", sizeof(head.riff_format));

	strncpy(f.fmt_id, "fmt ", sizeof(f.fmt_id));
	f.fmt_size = 16;


	f.wav_format.format_tag = WAV_FMT_PCM;

	f.wav_format.channels = channels;
	f.wav_format.samples_per_sec = rate;

	tmp2 = channels * bits / 8;
	f.wav_format.block_align = tmp2;
	tmp = (uint32_t) tmp2 * channels;

	f.wav_format.avg_bytes_per_sec = tmp;
	f.wav_format.bits_per_sample = bits;

	strncpy(cd.data_id, "data", sizeof(cd.data_id));
	cd.data_size = cnt;

	if (writefile(file, &head, sizeof(struct RIFF_HEADER_DEF)) != sizeof(struct RIFF_HEADER_DEF) ||
	    writefile(file, &f, sizeof(struct FMT_BLOCK_DEF)) != sizeof(struct FMT_BLOCK_DEF) ||
	    writefile(file, &cd, sizeof(struct DATA_BLOCK_DEF)) != sizeof(struct DATA_BLOCK_DEF)) {
		printf("write error\n");
	}

	return 0;
}

static void end_wave(FILE *file, uint32_t fdcount)
{
	struct DATA_BLOCK_DEF cd;
	uint32_t length_seek;
	uint32_t filelen;
	uint32_t rifflen;

	length_seek = sizeof(struct RIFF_HEADER_DEF) +
		      sizeof(struct FMT_BLOCK_DEF);

	strncpy(cd.data_id, "data", sizeof(cd.data_id));
	cd.data_size = fdcount > 0x7fffffff ? 0x7fffffff : fdcount;

	filelen = fdcount + sizeof(struct DATA_BLOCK_DEF) + sizeof(struct FMT_BLOCK_DEF) + 4;

	rifflen = filelen > 0x7fffffff ? 0x7fffffff : filelen;

	if (fseek(file, 4, SEEK_SET) == 4)
		writefile(file, &rifflen, 4);
	if (fseek(file, length_seek, SEEK_SET) == length_seek)
		writefile(file, &cd, sizeof(struct DATA_BLOCK_DEF));

	fseek(file, 0, SEEK_END);

}

static void *ar_task(void *arg)
{
	tAudioRecord *ar;
	struct as_test_data *data = arg;
	uint32_t rate = data->rate;
	uint32_t channels = data->channels;
	uint8_t bits = data->bits;
	int total, read_size, size, read = 0;
	int frame_bytes = bits / 8  * channels;
	int frames_bytes_loop = frame_bytes * rate / 100; /* 10ms */
	void *buf = NULL;
	FILE *outfile = NULL;
	uint32_t fdcount = 0;
	uint32_t count = 0;
	uint32_t rec_vol = 0;
	uint16_t rec_min = 0, rec_max = 0;
	enum AUDIO_CONTROL_TYPE type;

	if (data->sec) {
		total = data->sec * rate * frame_bytes;
		count = total;
	}
	else {
		total = frames_bytes_loop; /* 10ms buffer */
		count = total * data->loop_count;
	}

	if (!g_through) {
		ar = AudioRecordCreate(g_ar_name);
		if (!ar) {
			printf("ar create failed\n");
			goto err;
		}
	} else {
		ar = AudioRecordCreateWithNoSnoop(g_ar_name);
		if (!ar) {
			printf("ar create failed\n");
			goto err;
		}
	}
#if 0
	AudioRecordResampleCtrl(ar, 1);
#endif

	if (!strncmp(g_ar_name, "multicard", sizeof(g_ar_name)))
		type = AUDIO_CONTROL_AEC;
	else
		type = AUDIO_CONTROL_NORMAL;

	AudioRecordMixControl(ar, &type, sizeof(type));

	buf = malloc(total);
	if (!buf) {
		printf("no memory\n");
		goto err;
	}

	outfile = fopen(g_wav_path[data->pthread_index], "wb+");
	if (!outfile) {
		printf("open file %s error!\n", g_wav_path[data->pthread_index]);
		goto err;
	}

	start_wave_header(outfile, count, rate, bits, channels);

#if 0
	{
	uint8_t maps[3] = {2, 1, 0};
	AudioRecordChannelMap(ar, maps, sizeof(maps));
	}
#endif
	if (g_ar_softvol)
		AudioRecordSetupSoftVolume(ar, AUDIO_STREAM_RECORD);

	AudioRecordSetup(ar, rate, channels, bits);
	AudioRecordStart(ar);

	if (g_ar_softvol) {
		AudioRecordVolumeGet(ar, &rec_vol);
		printf("[%s] line:%d rec softval:%u,%u\n", __func__, __LINE__, (rec_vol & 0xffff),
					((rec_vol >> 16) & 0xffff));
		AudioRecordVolumeGetRange(ar, &rec_min, &rec_max);
		printf("[%s] line:%d rec softval min=%u, max=%u\n", __func__, __LINE__, rec_min, rec_max);
		AudioRecordVolumeSet(ar, rec_max/2);
	}
	printf("[%s] line:%d buf:%p, %d\n", __func__, __LINE__, buf, total);
	while (data->loop_count-- && !in_aborting) {
		if (data->sec)
			total = data->sec * rate * frame_bytes;
		else
			total = frames_bytes_loop;
		read = 0;
		while (total > 0 && !in_aborting) {
			if (total > frames_bytes_loop)
				size = frames_bytes_loop;
			else
				size = total;
			read_size = AudioRecordRead(ar, buf + read, size);
			if (read_size != size) {
				printf("read_size(%d) != frames_bytes_loop(%d)\n", read_size, size);
				break;
			}

			if (writefile(outfile, buf + read, size) != size) {
				printf("write size %d error!\n", size);
				break;
			}
			fdcount += size;

			total -= read_size;
			read += read_size;
			/*printf("[%s] line:%d residue:%d read=%u\n", __func__, __LINE__, total, read);*/
		}
		if (read_size < 0)
			break;

	}
	AudioRecordStop(ar);
	AudioRecordDestroy(ar);
	ar = NULL;

	if (data->record_then_play != 0) {
		sleep(1);
		struct as_test_data d = {
			.loop_count = 1,
			.type = 1,
			.rate = rate,
			.channels = channels,
			.ptr = buf,
			.data_bytes = read,
			.bits = bits,
		};
		at_task_create(&d, data->pthread_index);
		buf = NULL;
	}

err:
	if (ar)
		AudioRecordDestroy(ar);

	if (outfile)
		end_wave(outfile, fdcount);

	if (outfile) {
		fflush(outfile);
		fsync(fileno(outfile));
		fclose(outfile);
	}
	free(data);
	if (buf)
		free(buf);
	return NULL;
}

static void ar_task_create(struct as_test_data *data, int pthread_index)
{
	char buf[32];
	struct as_test_data *d;
	pthread_t *thread_ar = &g_pthread_ar[pthread_index];

	d = malloc(sizeof(struct as_test_data));
	if (!data) {
		d->type = 0;
		d->ptr = NULL;
		d->pthread_index = pthread_index;
		d->rate = g_rate;
		d->channels = g_channels;
		d->bits = g_bits;
		d->record_then_play = g_record_then_play;
		d->loop_count = g_loop_count;
		d->sec = g_run_time;
	} else {
		memcpy(d, data, sizeof(struct as_test_data));
	}
	snprintf(buf, sizeof(buf), "ar_task%d", g_ar_task_id);
	g_ar_task_id++;
	pthread_create(thread_ar,
                   NULL,
                   ar_task,
                   d);
	pthread_setname_np(*thread_ar, buf);
}

static void *softvol_ctl_task(void *params)
{
	int *exit_config = (int *)params;
	char buf[64] = {0};
	char *ptr = NULL;
	char *str = NULL;

	int type = g_ar_softvol_type;
	int volume_mode = 0;
	uint32_t volume_value = 0;
	int ret = 0;

	while (!(*exit_config)) {
		str = fgets(buf, 64, stdin);
		if (str == NULL)
			continue;

		ptr = buf;
		while(*ptr++ != ' ' && *ptr != '\n');
		if (!strncmp(buf, "setsoftvol ", 11)) {
			int value;
			value = atoi(ptr);
			printf("set soft volume: %d\n", value);
			volume_value = (uint32_t)(value | value << 16);
			volume_mode = 1;
			ret = softvol_control_with_streamtype(type, &volume_value, volume_mode);
			if (ret != 0) {
				printf("softvol(t:%d, m:%d), control failed:%d\n", type, volume_mode, ret);
				continue;
			}

			printf("softvol(%d) write, value=%d,%d\n", type,
					(volume_value & 0xffff),
					((volume_value >> 16) & 0xffff));
		}
		else if (!strncmp(buf, "getsoftvol", 10))
		{
			volume_mode = 0;
			ret = softvol_control_with_streamtype(type, &volume_value, volume_mode);
			if (ret != 0) {
				printf("softvol(t:%d, m:%d), control failed:%d\n", type, volume_mode, ret);
				continue;
			}
			printf("softvol(%d) read, value=%d,%d\n", type,
				(volume_value & 0xffff),
				((volume_value >> 16) & 0xffff));
		}
		else if (!strncmp(buf, "softvolrange", 12))
		{
			volume_mode = 2;
			ret = softvol_control_with_streamtype(type, &volume_value, volume_mode);
			if (ret != 0) {
				printf("softvol(t:%d, m:%d), control failed:%d\n", type, volume_mode, ret);
				continue;
			}
			printf("softvol(%d) read, min=%d, max=%d\n", type,
				(volume_value & 0xffff),
				((volume_value >> 16) & 0xffff));
		}
		else {
			printf("unknow cmd: %s!", buf);
			printf("help: setsoftvol x for set volume/mute\n");
			printf("      getsoftvol for get volume value\n");
			printf("      softvolrange for get volume range\n");
		}
		memset(buf, 0, 64);
	}
	return NULL;
}

static void softvol_task_create(pthread_t *pthread_sv, int *exit_flag)
{
	pthread_create(pthread_sv,
                   NULL,
                   softvol_ctl_task,
                   exit_flag);
	pthread_setname_np(*pthread_sv, "sv_task");
}

static void as_test_usage()
{
	printf("Usgae: astest [option]\n");
	printf("-h,          as_test help\n");
	printf("-s,          stream, 0-playback; 1-capture; 2-playback sine; 3-playback txhub;\n");
	printf("-d,          duration, sec\n");
	printf("-r,          rate\n");
	printf("-c,          channels\n");
	printf("-b,          bits\n");
	printf("-t,          capture and then playback\n");
	printf("-n,          AudioTrack name\n");
	printf("-N,          AudioTrack Txhub name\n");
	printf("-m,          AudioRecord name\n");
	printf("-l,          loop count\n");
	printf("-i,          play or record using i thread, only support two threads\n");
	printf("-p,          config path for multithread test, only support two threads\n");
	printf("-o,          play or record through hardware\n");
	printf("-g,          play or record use softvol\n");
	printf("-v,          open debug info\n");
	printf("\n");
	printf("play sine:\n");
	printf("astest -s 2 -d 10 -r 48000\n");
	printf("capture:\n");
	printf("astest -s 1 -d 0 -l 1000 -c 1 /tmp/test.wav\n");
	printf("record then play and save data:\n");
	printf("astest -s 1 -d 3 -c 1 -t /tmp/test.wav\n");
	printf("multithread capture:\n");
	printf("astest -s 1 -d 0 -l 500 -c 1 -i 2 -p /tmp/test1.wav /tmp/test2.wav\n");
	printf("multithread play:\n");
	printf("astest -s 0 -n playback -i 2 -p /tmp/16000.wav /tmp/48000.wav\n");
	printf("play softvol:\n");
	printf("astest -s 0 -n playback -k /tmp/16000.wav\n");
	printf("capture use softvol:\n");
	printf("astest -s 1 -d 0 -l 1000 -c 1 -g -k /tmp/test.wav\n");
	printf("multicard capture:\n");
	printf("astest -s 1 -m multicard -d 0 -l 1000 -c 2 /tmp/test1.wav\n");
	printf("play through hardware:\n");
	printf("astest -s 0 -n playback -o 1 /tmp/16000_1ch.wav\n");
	printf("record through hardware:\n");
	printf("astest -s 1 -d 0 -l 1000 -c 1 -o 1 /tmp/test.wav\n");
	printf("multicard record through hardware:\n");
	printf("astest -s 1 -m multicard -d 0 -l 1000 -c 2 -o 1 /tmp/test1.wav\n");
	printf("playback txhub:\n");
	printf("astest -s 3 -n playback -N playback1 /tmp/test1.wav\n");
	printf("\n");
}

static void signal_handler(int sig)
{
	if (in_aborting)
		return;

	in_aborting = 1;

	signal(sig, SIG_DFL);
}

int main(int argc, char **argv)
{
	int c = 0;
	int i;
	int index = 1;
	int type = 0;
	int path_i = 0;
	int8_t control_vol = 0;
	int exit_config = 0;
	pthread_t pthread_sv = 0;

	g_loop_count = 1;
	g_run_time = 3;
	g_rate = 16000;
	g_channels = 2;
	g_bits = 16;
	g_record_then_play = 0;
	g_through = 0;
	g_ar_softvol = 0;


	while ((c = getopt(argc, argv, "htl:s:ad:r:c:b:n:N:m:i:p:kgo:v")) != -1) {
		switch (c) {
		case 'h':
			as_test_usage();
			return 0;
		case 'l':
			g_loop_count = atoi(optarg);
			break;
		case 's':
			/*
			 * 0: playback
			 * 1: capture
			 * 2: playback sine
			 * 3
			 * */
			type = atoi(optarg);
			break;
		case 'a':
			/*resample_test();*/
			return 0;
		case 'd':
			g_run_time = atoi(optarg);
			break;
		case 'r':
			g_rate = atoi(optarg);
			break;
		case 'c':
			g_channels = atoi(optarg);
			break;
		case 'b':
			g_bits = atoi(optarg);
			break;
		case 't':
			g_record_then_play = 1;
			break;
		case 'n':
			strncpy(g_at_name, optarg, sizeof(g_at_name));
			break;
		case 'N':
			strncpy(g_at_1_name, optarg, sizeof(g_at_1_name));
			break;
		case 'm':
			strncpy(g_ar_name, optarg, sizeof(g_ar_name));
			break;
		case 'i':
			index = atoi(optarg);
			if (index > PTHRAD_ID_MAX)
			{
				printf("%d is large than %d, invaild val\n", index, PTHRAD_ID_MAX);
				return -1;
			}
			break;
		case 'p':
			strncpy(g_wav_path[path_i], optarg, sizeof(g_wav_path[path_i]));
			path_i++;
			if (path_i > PTHRAD_ID_MAX - 1)
			{
				printf("%d is large than %d, invaild val\n", path_i, PTHRAD_ID_MAX -1);
				return -1;
			}
			break;
		case 'k':
			control_vol = 1;
			break;
		case 'g':
			g_ar_softvol = 1;
			break;
		case 'o':
			g_through = 1;
			break;
		case 'v':
			AudioSystemDebug(1);
			break;
		default:
			/*printf("%s", APLAY_COMMOND_HELP);*/
			return -1;
		}
	}

	signal(SIGINT, signal_handler);
	signal(SIGTERM, signal_handler);
	signal(SIGABRT, signal_handler);

	if (g_through && index > 1) {
		printf("Only support once thread [%d] %d\n", g_through, index);
		return -1;
	}

	if (optind <= argc - 1)
		strncpy(g_wav_path[path_i], argv[optind++], sizeof(g_wav_path[path_i]) - 1);

	for (i = 0; i < index; i++) {
		printf("wav_path[%d] %s\n", i, g_wav_path[i]);
	}

	AudioSystemInit();

	switch (type) {
	case 0:
		for (i = 0; i < index; i++) {
			at_task_create(NULL, i);
			sleep(1);
		}
		if (control_vol) {
			g_ar_softvol_type = AUDIO_STREAM_SYSTEM;
			softvol_task_create(&pthread_sv, &exit_config);
		}
		for (i = 0; i < index; i++)
			pthread_join(g_pthread_at[i], NULL);

		if (control_vol) {
			exit_config = 1;
			pthread_join(pthread_sv, NULL);
		}
		break;
	case 1:
		for (i = 0; i < index; i++) {
			ar_task_create(NULL, i);
			sleep(1);
		}
		if (control_vol) {
			g_ar_softvol_type = AUDIO_STREAM_RECORD;
			softvol_task_create(&pthread_sv, &exit_config);
		}
		for (i = 0; i < index; i++) {
			pthread_join(g_pthread_ar[i], NULL);
			if (g_record_then_play)
				pthread_join(g_pthread_at[i], NULL);
		}
		if (control_vol) {
			exit_config = 1;
			pthread_join(pthread_sv, NULL);
		}
		break;
	case 2:
		for (i = 0; i < index; i++)
			at_sine_task_create(i);
		for (i = 0; i < index; i++)
			pthread_join(g_pthread_at[i], NULL);
		break;
	case 3:
		at_txhub_task_create(NULL);
		if (g_pthread_at_txhub)
			pthread_join(g_pthread_at_txhub, NULL);
		break;
	default:
		printf("unknown 's' command\n");
		break;
	}

	AudioSystemDeInit();
	return  0;
}

#if 0
static void as_volume_usage(void)
{
	printf("Usgae: as_volume [option]\n");
	printf("-h,          as_volume help\n");
	printf("-t,          volume type\n");
	printf("             1:system\n");
	printf("             2:music\n");
	printf("-m,          option mode\n");
	printf("             0:get\n");
	printf("             1:set\n");
	printf("             2:get range\n");
	printf("\n");
}

static int cmd_as_volume(int argc, char *argv[])
{
	int type = AUDIO_STREAM_SYSTEM;
	int volume_mode = 0;
	uint32_t volume_value = 0;
	int c = 0, ret = 0;

	optind = 0;
	while ((c = getopt(argc, argv, "ht:m:")) != -1) {
		switch (c) {
		case 't':
			type = atoi(optarg);
			break;
		case 'm':
			volume_mode = atoi(optarg);
			break;
		case 'h':
		default:
			as_volume_usage();
			return -1;
		}
	}

	if (optind < argc) {
		int value = atoi(argv[optind]);
		volume_value = (uint32_t)(value | value << 16);
	}

	ret = softvol_control_with_streamtype(type, &volume_value, volume_mode);
	if (ret != 0) {
		printf("softvol(t:%d, m:%d), control failed:%d\n", type, volume_mode, ret);
		return -1;
	}

	switch (volume_mode) {
	case 0: /* read */
		printf("softvol(%d) read, value=%d,%d\n", type,
				(volume_value & 0xffff),
				((volume_value >> 16) & 0xffff));
		break;
	case 1: /* write */
		printf("softvol(%d) write, value=%d,%d\n", type,
				(volume_value & 0xffff),
				((volume_value >> 16) & 0xffff));
		break;
	case 2: /* read range */
		printf("softvol(%d) read, min=%u, max=%u\n", type,
				(volume_value & 0xffff),
				((volume_value >> 16) & 0xffff));
		break;
	}

	return 0;
}
FINSH_FUNCTION_EXPORT_CMD(cmd_as_volume, as_volume, audio system volume control);
#endif
