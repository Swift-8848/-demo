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
#define TAG	"AudioHWPCM"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

#include "audio_hw/audio_hw.h"
#include "AudioBase.h"
#include <AudioSystem.h>

#include "local_audio_hw.h"


struct pcm_attr {
	struct pcm *handle;
	audio_hw_t *ahw;
};

#ifdef ENABLE_PARSE_PARAMS
//static struct ahw_params *g_pcm_params[2] = {NULL, NULL};
static struct as_hw_config_params g_as_config_params;
#endif

#if 0
static int set_param(snd_pcm_t *handle, snd_pcm_format_t format,
			unsigned int rate, unsigned int channels,
			snd_pcm_uframes_t period_size,
			snd_pcm_uframes_t buffer_size)
{
	int ret = 0;
	snd_pcm_hw_params_t *params;
	snd_pcm_sw_params_t *sw_params;

	/* HW params */
	snd_pcm_hw_params_alloca(&params);
	ret =  snd_pcm_hw_params_any(handle, params);
	if (ret < 0) {
		printf("no configurations available\n");
		return ret;
	}
	snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
	ret = snd_pcm_hw_params_set_format(handle, params, format);
	ret = snd_pcm_hw_params_set_channels(handle, params, channels);
	ret = snd_pcm_hw_params_set_rate(handle, params, rate, 0);
	ret = snd_pcm_hw_params_set_period_size(handle, params, period_size, 0);
	ret = snd_pcm_hw_params_set_buffer_size(handle, params, buffer_size);
	ret = snd_pcm_hw_params(handle, params);
	if (ret < 0) {
		printf("Unable to install hw prams!\n");
		return ret;
	}

	snd_pcm_hw_params_get_period_size(params, &period_size, NULL);
	snd_pcm_hw_params_get_buffer_size(params, &buffer_size);

	/* SW params */
	snd_pcm_sw_params_alloca(&sw_params);
	snd_pcm_sw_params_current(handle, sw_params);
	if (snd_pcm_stream(handle) == SND_PCM_STREAM_CAPTURE) {
		snd_pcm_sw_params_set_start_threshold(handle, sw_params, 1);
	} else {
		snd_pcm_uframes_t boundary = 0;
		snd_pcm_sw_params_get_boundary(sw_params, &boundary);
		snd_pcm_sw_params_set_start_threshold(handle, sw_params, buffer_size);
		/* set silence size, in order to fill silence data into ringbuffer */
		snd_pcm_sw_params_set_silence_size(handle, sw_params, boundary);
	}
	snd_pcm_sw_params_set_stop_threshold(handle, sw_params, buffer_size);
	snd_pcm_sw_params_set_avail_min(handle, sw_params, period_size);
	ret = snd_pcm_sw_params(handle ,sw_params);
	if (ret < 0) {
		printf("Unable to install sw prams!\n");
		return ret;
	}

	return ret;
}
#endif

static int pcm_ahw_init(audio_hw_t *ahw)
{
	struct pcm_attr *pa;
	as_pcm_config_t *pcm_config;

	pa = as_alloc(sizeof(struct pcm_attr));
	if (!pa) {
		_err("no memory");
		goto err;
	}

	pa->handle = NULL;
	pa->ahw = ahw;
	/*_debug("set ahw(%p) into pcm_attr", ahw);*/
	audio_hw_set_private_data(ahw, pa);

	pcm_config = audio_hw_pcm_config(ahw);

#ifdef ENABLE_PARSE_PARAMS
	int ret = 0;
	void *tmp_config;
	struct ahw_params *ahw_params;
	struct audio_hw_elem *elem = audio_hw_elem_item(ahw);

	ret = as_hw_params_open(&g_as_config_params);
	if (ret != 0) {
		_err("as_hw_params_open failed");
		goto err;
	}

	if (!strncmp(elem->name, "playback", sizeof(elem->name))||
		!strncmp(elem->name, "capture", sizeof(elem->name)))
	{
		tmp_config = as_hw_params_init("pcm", strlen("pcm"), &g_as_config_params, audio_hw_stream(ahw));
	}
	else if (!strncmp(elem->name, "playback1", sizeof(elem->name))) {
		tmp_config = as_hw_params_init("pcm_i2s0", strlen("pcm_i2s0"), &g_as_config_params, audio_hw_stream(ahw));
	}
	else if (!strncmp(elem->name, "playbackuac", sizeof(elem->name))||
			!strncmp(elem->name, "captureuac", sizeof(elem->name))) {
		tmp_config = as_hw_params_init("pcm_uac", strlen("pcm_uac"), &g_as_config_params, audio_hw_stream(ahw));
	}
	else {
		_err("don't find elem %s params", elem->name);
		goto err;
	}

	if (tmp_config == NULL) {
		_err("parse params err");
		goto err;
	}
	ahw_params = (struct ahw_params *)tmp_config;

	pcm_config->rate = ahw_params->rate;
	pcm_config->channels = ahw_params->channels;
	switch (ahw_params->bits) {
	case 16:
		pcm_config->format = PCM_FORMAT_S16_LE;
		break;
	case 32:
		pcm_config->format = PCM_FORMAT_S32_LE;
		break;
	}
	pcm_config->period_frames = ahw_params->period_frames;
	pcm_config->periods = ahw_params->periods;

	if (strlen(ahw_params->card_name)) {
		if (!audio_hw_stream(ahw))
			strncpy(elem->card_name_pb, ahw_params->card_name, sizeof(elem->card_name_pb));
		else
			strncpy(elem->card_name_cap, ahw_params->card_name, sizeof(elem->card_name_cap));

		elem->card_num = ahw_params->card_num;
	}

	as_hw_params_close(&g_as_config_params);

#else

	if (!audio_hw_stream(ahw)) {
		/* playback */
		pcm_config->rate = AHW_DEFAULT_PB_RATE;
		pcm_config->channels = AHW_DEFAULT_PB_CHANNELS;
		pcm_config->format = AHW_DEFAULT_PB_FORMAT;
		pcm_config->period_frames = AHW_DEFAULT_PB_PERIOD_SIZE;
		pcm_config->periods = AHW_DEFAULT_PB_PERIODS;
	} else {
		/* capture */
		pcm_config->rate = AHW_DEFAULT_CAP_RATE;
		pcm_config->channels = AHW_DEFAULT_CAP_CHANNELS;
		pcm_config->format = AHW_DEFAULT_CAP_FORMAT;
		pcm_config->period_frames = AHW_DEFAULT_CAP_PERIOD_SIZE;
		pcm_config->periods = AHW_DEFAULT_CAP_PERIODS;

	}
#endif
	pcm_config->frame_bytes = format_to_bits(pcm_config->format) / 8 \
			* pcm_config->channels;
	pcm_config->buffer_frames = pcm_config->period_frames * pcm_config->periods;
	pcm_config->boundary = pcm_config->buffer_frames;
	while (pcm_config->boundary * 2 <= LONG_MAX - pcm_config->buffer_frames)
		pcm_config->boundary *= 2;

#ifdef ENABLE_HW_EQ
	int ret_eq;
	ret_eq = eq_hw_init();
	if (ret_eq != 0) {
		_err("eq_hw_init failed");
	}
#endif

#ifdef ENABLE_HW_DRC
	int ret_drc;
	ret_drc = drc_hw_init();
	if (ret_drc != 0) {
		_err("drc_hw_init failed");
	}
#endif

	return 0;
err:

	return -1;
}

static int pcm_ahw_destroy(audio_hw_t *ahw)
{
	struct pcm_attr *pa;

	pa = audio_hw_get_private_data(ahw);
	if (!pa)
		return 0;
	as_free(pa);
	audio_hw_set_private_data(ahw, NULL);

#ifdef ENABLE_HW_EQ
	eq_hw_destroy();
#endif

#ifdef ENABLE_HW_DRC
	drc_hw_destroy();
#endif

	return 0;
}

static int pcm_ahw_open(struct pcm_attr *pa)
{
	int ret;
	audio_hw_t *ahw = pa->ahw;
	as_pcm_config_t *pcm_config = audio_hw_pcm_config(ahw);
	struct audio_hw_elem *elem = audio_hw_elem_item(ahw);
	const char *card = NULL;
	unsigned int flags = 0;
	unsigned int card_num = 0;
	struct pcm_config config;

	if (audio_hw_stream(ahw) == 0) {
		card = elem->card_name_pb;
		card_num = elem->card_num;
	}
	else {
		card = elem->card_name_cap;
		card_num = elem->card_num;
	}
#ifdef CONFIG_SND_PLATFORM_SUNXI_MAD
	if (audio_hw_stream(ahw) != 0) {
		snd_ctl_set("audiocodecadc", "bind mad function", 1);
		snd_ctl_set("audiocodecadc", "mad standby channel sel function", 2);
	}
#endif

	_debug("card:%s, card_num:%d stream:%d", card, card_num ,audio_hw_stream(ahw));
	if (audio_hw_stream(ahw) == AS_SND_PCM_STREAM_PLAYBACK)
		flags = PCM_OUT;
	else if (audio_hw_stream(ahw) == AS_SND_PCM_STREAM_CAPTURE)
		flags = PCM_IN;
	else {
		_err("stream %d is invaild \n", audio_hw_stream(ahw));
		return -1;
	}

	memset(&config, 0, sizeof(config));
	config.channels = pcm_config->channels;
	config.rate = pcm_config->rate;
	config.period_size = pcm_config->period_frames;
	config.period_count = pcm_config->periods;
	config.format = pcm_config->format;
	if (audio_hw_stream(ahw) == AS_SND_PCM_STREAM_PLAYBACK)
		config.start_threshold = pcm_config->period_frames;
	else if (audio_hw_stream(ahw) == AS_SND_PCM_STREAM_CAPTURE)
		config.start_threshold = 1;
	config.stop_threshold = pcm_config->period_frames * pcm_config->periods;
	config.silence_threshold = pcm_config->period_frames * pcm_config->periods;

	_debug("rate:%u, ch:%u, bits:%u, period_size %u, period_count %u", config.rate, config.channels, \
		format_to_bits(pcm_config->format), config.period_size, config.period_count);

	pa->handle = pcm_open(card_num, 0, flags, &config);
	if (!pa->handle) {
		_err("Unable to open PCM device (%s)", pcm_get_error(pa->handle));
		return -1;
	} else if (!pcm_is_ready(pa->handle)) {
		_err("failed to open for pcm %u\n", card_num);
		pcm_close(pa->handle);
		return -1;
	}
	return 0;
}

static int pcm_ahw_write_through(struct pcm_attr *pa, void *data, uint32_t frames)
{
	audio_hw_t *ahw = pa->ahw;
	struct pcm *handle = pa->handle;
	snd_pcm_sframes_t size = 0, residue = frames;
	uint32_t frame_bytes = pcm_frames_to_bytes(handle, 1);
	uint32_t ofs = 0;

	while (residue > 0) {
		size = pcm_writei(handle, data + ofs, residue);
		if (size != frames) {
			printf("pcm_writei return %ld\n", size);
		}
		if (size == -EPIPE) {
			_info("ahw instance%d underrun...", audio_hw_instance(ahw));
			pcm_prepare(handle);
			continue;
		} else if (size < 0) {
			printf("-----pcm_writei failed!!, return %ld\n", size);
			return size;
		}
		residue -= size;
		ofs += (frame_bytes * size);
	}
	return frames;
}

static int pcm_ahw_write(struct pcm_attr *pa, struct rb_attr *rb)
{
	audio_hw_t *ahw = pa->ahw;
	as_pcm_config_t *pcm_config = audio_hw_pcm_config(ahw);
	struct pcm *handle = pa->handle;

	snd_pcm_sframes_t size;
	snd_pcm_uframes_t frames_total = pcm_config->period_frames;
	snd_pcm_uframes_t frames_loop = 480;
	snd_pcm_uframes_t frames_count = 0;
	snd_pcm_uframes_t frames = 0, cont, offset;
	uint32_t frame_bytes = pcm_frames_to_bytes(handle, 1);
	void *data;

	while (1) {
		if ((frames_total - frames_count) < frames_loop)
			frames = frames_total - frames_count;
		if (!frames)
			frames = frames_loop;
		cont = pcm_config->buffer_frames -
			rb->hw_ptr % pcm_config->buffer_frames;
		if (frames > cont)
			frames = cont;
		offset = rb->hw_ptr % pcm_config->buffer_frames;
		data = rb->rb_buf + offset * frame_bytes;
		/*_debug("frames=%lu, count=%lu, offset:%u", frames, cont, offset);*/
		size = pcm_writei(handle, data, frames);
		if (size != frames) {
			_info("pcm_writei return %ld\n", size);
		}
		if (size == -EPIPE) {
			_info("ahw instance%d underrun...", audio_hw_instance(ahw));
			pcm_prepare(handle);
			continue;
		} else if (size < 0) {
			_err("-----snd_pcm_writei failed!!, return %ld\n", size);
			return size;
		}
		rb->hw_ptr += size;
		if (rb->hw_ptr >= pcm_config->boundary)
			rb->hw_ptr -= pcm_config->boundary;
		/*_debug("update mixer_ptr:%u, ofs:%u", rb->hw_ptr, rb->hw_ptr % as_pcm->pcm_config.buffer_frames);*/
		/* fill silence data */
		memset(data, 0x0, size * frame_bytes);
		frames_count += size;
		frames -= size;
		if (frames_total == frames_count)
			break;
	}
	return frames_count;
}

#ifdef CONFIG_SND_SUNXI_MAD_DEBUG
#include <console.h>
static int do_mad_standby = 0;
static int cmd_as_mad(int argc, char *argv[])
{
	if (argc == 2)
		do_mad_standby = atoi(argv[1]);

	printf("do_mad_standby = %d\n", do_mad_standby);
	return 0;
}
FINSH_FUNCTION_EXPORT_CMD(cmd_as_mad, as_mad, AudioSystem mad test);

extern hal_sem_t mad_sleep;
extern int sunxi_mad_schd_timeout(hal_sem_t semaphore, long ms);
#endif


static int pcm_ahw_read(struct pcm_attr *pa, struct rb_attr *rb)
{
	audio_hw_t *ahw = pa->ahw;
	as_pcm_config_t *pcm_config = audio_hw_pcm_config(ahw);
	struct pcm *handle = pa->handle;

	snd_pcm_sframes_t size;
	snd_pcm_uframes_t frames_total = pcm_config->period_frames;
	snd_pcm_uframes_t frames_loop = 320;
	snd_pcm_uframes_t frames_count = 0;
	snd_pcm_uframes_t frames = 0, cont, offset;
	uint32_t frame_bytes = pcm_frames_to_bytes(handle, 1);
	void *data;
#ifdef PCM_READ_DEBUG
	struct timeval tv1, tv2;
#endif
	while (1) {
		if ((frames_total - frames_count) < frames_loop)
			frames = frames_total - frames_count;
		if (!frames)
			frames = frames_loop;
		cont = pcm_config->buffer_frames -
			rb->hw_ptr % pcm_config->buffer_frames;
		if (frames > cont)
			frames = cont;
		offset = rb->hw_ptr % pcm_config->buffer_frames;
		data = rb->rb_buf + offset * frame_bytes;
		/*_debug("frames=%lu, count=%lu, offset:%u", frames, cont, offset);*/
#ifdef PCM_READ_DEBUG
		gettimeofday(&tv1, NULL);
#endif
		size = pcm_readi(handle, data, frames);
		if (size != frames) {
			_info("pcm_readi return %ld\n", size);
		}
		if (size == -EPIPE) {
			_info("ahw instance%d overrun...", audio_hw_instance(ahw));
			pcm_prepare(handle);
			continue;
		} else if (size < 0) {
			_err("-----pcm_readi failed!!, return %ld\n", size);
			return size;
		}
#ifdef PCM_READ_DEBUG
		gettimeofday(&tv2, NULL);
		_debug("frames=%lu, ms=%ld\n", \
			frames, (tv2.tv_sec * 1000 + tv2.tv_usec / 1000) - (tv1.tv_sec * 1000 + tv1.tv_usec / 1000));
#endif
		rb->hw_ptr += size;
		if (rb->hw_ptr >= pcm_config->boundary)
			rb->hw_ptr -= pcm_config->boundary;
		/*_debug("update mixer_ptr:%u, ofs:%u", mt->mt_rb.hw_ptr, mt->mt_rb.hw_ptr % mt->mt_pcm.pcm_config.buffer_frames);*/
		frames_count += size;
		frames -= size;
#ifdef CONFIG_SND_SUNXI_MAD_DEBUG
		if (do_mad_standby) {
			AudioSystemSetSchdTimeout(1, -1);
			printf("[%s] line:%d enter mad standby\n", __func__, __LINE__);
			snd_pcm_drop(handle);
			snd_ctl_set("audiocodecadc", "mad standby control", 1);
			sunxi_mad_schd_timeout(mad_sleep, 1000*20);
			printf("[%s] line:%d exit mad standby\n", __func__, __LINE__);
			snd_pcm_prepare(handle);
			AudioSystemSetSchdTimeout(1, 5000);
			do_mad_standby = 0;
		}
#endif
		if (frames_total == frames_count)
			break;
		/*_debug("frames_count = %ld, frames_total = %ld\n", frames_count, frames_total);*/
	}

	return frames_count;
}

static int pcm_ahw_read_through(struct pcm_attr *pa, void *data, uint32_t frames)
{
	audio_hw_t *ahw = pa->ahw;
	struct pcm *handle = pa->handle;
	snd_pcm_sframes_t size = 0, residue = frames;
	uint32_t frame_bytes = pcm_frames_to_bytes(handle, 1);
	uint32_t ofs = 0;

	while (residue > 0) {
		size = pcm_readi(handle, data + ofs, residue);
		if (size != frames) {
			printf("pcm_readi return %ld\n", size);
		}
		if (size == -EPIPE) {
			_info("ahw instance%d underrun...", audio_hw_instance(ahw));
			pcm_prepare(handle);
			continue;
		} else if (size < 0) {
			printf("-----pcm_readi failed!!, return %ld\n", size);
			return size;
		}
		residue -= size;
		ofs += (frame_bytes * size);
	}
	return frames;
}

static int pcm_ahw_delay(struct pcm_attr *pa)
{
	int ret;
	snd_pcm_sframes_t delayp = 0;
	as_pcm_config_t *pcm_config = NULL;

	_debug("");
	if (!pa->handle)
		return 0;
	delayp = pcm_get_delay(pa->handle);
	if (delayp < 0) {
		_err("pcm delay return:%ld", delayp);
		return -1;
	}

	pcm_config = audio_hw_pcm_config(pa->ahw);
	ret = delayp * 1000 / pcm_config->rate;

	return ret;
}

static int pcm_ahw_stop(struct pcm_attr *pa)
{
	int ret;

	_debug("");
	if (!pa->handle)
		return 0;
	ret = pcm_stop(pa->handle);
	if (ret < 0) {
		_err("pcm drop failed:%d", ret);
		return -1;
	}
	return ret;
}

static int pcm_ahw_close(struct pcm_attr *pa)
{
	int ret;

	_debug("");
	if (!pa->handle)
		return 0;
	ret = pcm_close(pa->handle);
	if (ret < 0) {
		_err("pcm close failed:%d", ret);
		return -1;
	}
	pa->handle = NULL;
	return 0;
}


#ifdef ENABLE_HW_MULTIPCM
#define MULTI_CARD_NUM		(2)


static int8_t g_channel_map_card0[] = {
	0
};

static int8_t g_channel_map_card1[] = {
	0
};

static struct multi_card_attr {
	const char *name;
	int16_t card;	  /* this is card number */
	int16_t channels; /* if this val is not equal to AHW_MULTIX_CAP_CHANNELS, it will channelmap */
	int8_t read_through;  /* if this val is set, it will config hardware. */
	int8_t record_softvol;  /* if this val is set, it will enable softvol. */
	int16_t record_value;  /* if this val is set, it will set softvol value . */
	int8_t *chmap; /* this is for channelmap */

} g_multi_card_attr[MULTI_CARD_NUM] = {
	{
		.name		=  AHW_MULTI0_CARD_NAME,
		.card		= AHW_MULTI0_CARD_NUM,
		.channels	= AHW_MULTI0_CARD_CHANNELS,
		.read_through = AHW_MULTI0_CAP_READ_THROUGH,
		.record_softvol = AHW_MULTI0_CAP_REC_SOFTVOL,
		.record_value = AHW_MULTI0_CAP_REC_SOFTVALUE,
		.chmap = g_channel_map_card0,
	},
	{
		.name		= AHW_MULTI1_CARD_NAME,
		.card		= AHW_MULTI1_CARD_NUM,
		.channels	= AHW_MULTI1_CARD_CHANNELS,
		.read_through = AHW_MULTI1_CAP_READ_THROUGH,
		.record_softvol = AHW_MULTI1_CAP_REC_SOFTVOL,
		.record_value = AHW_MULTI1_CAP_REC_SOFTVALUE,
		.chmap = g_channel_map_card1,
	},
};

/* ARRAY_SIZE(g_channel_map) must be same with AHW_MULTI_CAP_CHANNELS 
 * and the sum channels of each g_multi_card_attr elem.
 */

static int g_channel_map[16] = {
	0,	/* audiocodec ch0 --> ch0 */
	1,	/* snddaudio0 ch0 --> ch1 */
};

static uint32_t g_channel_map_vaild_cnt = 2;

struct multi_pcm_attr {
	audio_hw_t *ahw;
	void *handle;
	as_pcm_config_t card_pcm[MULTI_CARD_NUM];
};

#include "pcm_merge.c"


static int pcm_ahw_multi_init(audio_hw_t *ahw)
{
	struct multi_pcm_attr *mpa = NULL;
	as_pcm_config_t *pcm_config = NULL;
	as_pcm_config_t *card_config[MULTI_CARD_NUM];
	int i;

	mpa = as_alloc(sizeof(struct multi_pcm_attr));
	if (!mpa) {
		_err("no memory");
		return -1;
	}

	mpa->ahw = ahw;
	audio_hw_set_private_data(ahw, mpa);

	pcm_config = audio_hw_pcm_config(ahw);

#ifdef ENABLE_PARSE_PARAMS
	int ret = 0;
	void *tmp_config;
	struct ahw_params *ahw_params;

	ret = as_hw_params_open(&g_as_config_params);
	if (ret != 0) {
		_err("as_plugin_params_open failed");
		goto err;
	}

	tmp_config = as_hw_params_init("pcm_multihw", strlen("pcm_multihw"), &g_as_config_params, -1);
	if (tmp_config == NULL) {
		_err("parse params err");
		goto err;
	}
	ahw_params = (struct ahw_params *)tmp_config;

	pcm_config->rate = ahw_params->rate;
	pcm_config->channels = ahw_params->channels;
	switch (ahw_params->bits) {
	case 16:
		pcm_config->format = PCM_FORMAT_S16_LE;
		break;
	case 32:
		pcm_config->format = PCM_FORMAT_S32_LE;
		break;
	}
	pcm_config->period_frames = ahw_params->period_frames;
	pcm_config->periods = ahw_params->periods;

#else
	if (!audio_hw_stream(ahw))
		goto err;
	/* support capture only */
	/* capture */
	pcm_config->rate = AHW_MULTI_CAP_RATE;
	pcm_config->channels = AHW_MULTI_CAP_CHANNELS;
	pcm_config->format = AHW_MULTI_CAP_FORMAT;
	pcm_config->period_frames = AHW_MULTI_CAP_PERIOD_SIZE;
	pcm_config->periods = AHW_MULTI_CAP_PERIODS;
#endif

	pcm_config->frame_bytes = format_to_bits(pcm_config->format) / 8 \
			* pcm_config->channels;
	pcm_config->buffer_frames = pcm_config->period_frames * pcm_config->periods;
	pcm_config->boundary = pcm_config->buffer_frames;
	while (pcm_config->boundary * 2 <= LONG_MAX - pcm_config->buffer_frames)
		pcm_config->boundary *= 2;


	for (i = 0; i < MULTI_CARD_NUM; i++) {
		card_config[i] = &mpa->card_pcm[i];

#ifdef ENABLE_PARSE_PARAMS
		tmp_config = as_hw_params_init("pcm_multi", strlen("pcm_multi"), &g_as_config_params, i);
		if (tmp_config == NULL) {
			_err("parse params err");
			goto err;
		}
		ahw_params = (struct ahw_params *)tmp_config;

		card_config[i]->rate = ahw_params->rate;
		card_config[i]->channels = ahw_params->channels;
		switch (ahw_params->bits) {
		case 16:
			card_config[i]->format = PCM_FORMAT_S16_LE;
			break;
		case 32:
			card_config[i]->format = PCM_FORMAT_S32_LE;
			break;
		}
		card_config[i]->period_frames = ahw_params->period_frames;
		card_config[i]->periods = ahw_params->periods;
#else
		if (i == 0) {
			card_config[i]->rate = AHW_MULTI0_CAP_RATE;
			card_config[i]->channels = AHW_MULTI0_CAP_CHANNELS;
			card_config[i]->format = AHW_MULTI0_CAP_FORMAT;
			card_config[i]->period_frames = AHW_MULTI0_CAP_PERIOD_SIZE;
			card_config[i]->periods = AHW_MULTI0_CAP_PERIODS;
		}
		else if (i == 1) {
			card_config[i]->rate = AHW_MULTI1_CAP_RATE;
			card_config[i]->channels = AHW_MULTI1_CAP_CHANNELS;
			card_config[i]->format = AHW_MULTI1_CAP_FORMAT;
			card_config[i]->period_frames = AHW_MULTI1_CAP_PERIOD_SIZE;
			card_config[i]->periods = AHW_MULTI1_CAP_PERIODS;
		}
#endif
		card_config[i]->frame_bytes = format_to_bits(card_config[i]->format) / 8 \
				* card_config[i]->channels;
		card_config[i]->buffer_frames = card_config[i]->period_frames * card_config[i]->periods;
		card_config[i]->boundary = card_config[i]->buffer_frames;
		while (card_config[i]->boundary * 2 <= LONG_MAX - card_config[i]->buffer_frames)
			card_config[i]->boundary *= 2;
	}

#ifdef ENABLE_PARSE_PARAMS
	struct ahw_multi_card_params *mc_params;
	for (i = 0; i < MULTI_CARD_NUM; i++) {
		tmp_config = as_hw_params_init("pcm_multi_card", strlen("pcm_multi_card"), &g_as_config_params, i);
		if (tmp_config == NULL) {
			_err("parse params err");
			goto err;
		}
		mc_params = (struct ahw_multi_card_params *)tmp_config;
		g_multi_card_attr[i].name = mc_params->card_name;
		g_multi_card_attr[i].card = mc_params->card_num;
		g_multi_card_attr[i].channels = mc_params->channels;
		g_multi_card_attr[i].read_through = mc_params->read_through;
		g_multi_card_attr[i].record_softvol = mc_params->record_softvol;
		g_multi_card_attr[i].record_value = mc_params->record_value;
		g_multi_card_attr[i].chmap = mc_params->chmap;
	}

	struct ahw_multi_card_chmap *mc_chmap;
	tmp_config = as_hw_params_init("multi_card_channel_map", strlen("multi_card_channel_map") , &g_as_config_params, -1);
	if (tmp_config == NULL) {
		_err("parse params err");
		goto err;
	}
	mc_chmap = (struct ahw_multi_card_chmap *)tmp_config;
	for (i = 0; i < mc_chmap->chmap_vaild_cnt; i++) {
		g_channel_map[i] = mc_chmap->chmap[i];
	}
	g_channel_map_vaild_cnt = mc_chmap->chmap_vaild_cnt;

	as_hw_params_close(&g_as_config_params);
#endif


	return 0;
err:
	if (mpa)
		as_free(mpa);
	audio_hw_set_private_data(ahw, NULL);

	return -1;
}

static int pcm_ahw_multi_destroy(audio_hw_t *ahw)
{
	struct multi_pcm_attr *mpa;

	mpa = audio_hw_get_private_data(ahw);
	if (!mpa)
		return 0;
	as_free(mpa);
	audio_hw_set_private_data(ahw, NULL);

	return 0;
}

static int pcm_ahw_multi_open(struct multi_pcm_attr *mpa)
{
	int ret;

	mpa->handle = pcm_merge_create(g_multi_card_attr, ARRAY_SIZE(g_multi_card_attr));
	if (!mpa->handle)
		return -1;

	ret = pcm_merge_set_channel_map(mpa->handle, g_channel_map, g_channel_map_vaild_cnt);
	if (ret != 0)
		return ret;

	ret = pcm_merge_open(mpa);
	if (ret != 0)
		return ret;

	ret = pcm_merge_hw_params(mpa);
	if (ret != 0)
		return ret;

	ret = pcm_merge_prepare(mpa->handle);
	if (ret != 0)
		return ret;

	ret = pcm_merge_start(mpa->handle);
	if (ret != 0)
		return ret;

	return 0;
}

static int pcm_ahw_multi_read(struct multi_pcm_attr *mpa, struct rb_attr *rb)
{
	audio_hw_t *ahw = mpa->ahw;
	as_pcm_config_t *pcm_config = audio_hw_pcm_config(ahw);
	snd_pcm_uframes_t offset, frames = pcm_config->period_frames;
	void *data;
	snd_pcm_sframes_t size;

	offset = rb->hw_ptr % pcm_config->buffer_frames;
	data = rb->rb_buf + offset * pcm_config->frame_bytes;
	size = pcm_merge_read(mpa->handle, data, frames * pcm_config->frame_bytes);
	if (size != frames) {
		_info("pcm_merge_read return %ld\n", size);
	}
	if (size < 0) {
		_err("-----pcm_merge_read failed!!, return %ld\n", size);
		return size;
	}

	rb->hw_ptr += size;
	if (rb->hw_ptr >= pcm_config->boundary)
		rb->hw_ptr -= pcm_config->boundary;

	return size;
}

static int pcm_ahw_multi_read_through(struct multi_pcm_attr *mpa, void *data, uint32_t frames)
{
	audio_hw_t *ahw = mpa->ahw;
	as_pcm_config_t *pcm_config = audio_hw_pcm_config(ahw);
	snd_pcm_sframes_t size = 0, residue = frames;
	uint32_t frame_bytes = pcm_config->frame_bytes;
	uint32_t ofs = 0;

	while (residue > 0) {
		size = pcm_merge_read(mpa->handle, data + ofs, residue * frame_bytes);
		if (size != frames) {
			_info("pcm_merge_read return %ld\n", size);
		}
		if (size < 0) {
			_err("-----pcm_merge_read failed!!, return %ld\n", size);
			return size;
		}
		residue -= size;
		ofs += (frame_bytes * size);
	}
	return frames;
}

static int pcm_ahw_multi_close(struct multi_pcm_attr *mpa)
{
	if (!mpa->handle)
		return 0;
	pcm_merge_stop(mpa->handle);
	pcm_merge_close(mpa->handle);
	pcm_merge_destroy(mpa->handle);
	mpa->handle = NULL;
	return 0;
}

#endif

#if 0
/*
 * default pcm ahw
 * instance:	AUDIO_HW_TYPE_PCM
 * ops:		support pcm_write,pcm_read
 * */
static struct audio_hw_ops pcm_ops = {
	.ahw_open = (ahw_func)pcm_ahw_open,
	.ahw_read = (ahw_func_xfer)pcm_ahw_read,
	.ahw_write = (ahw_func_xfer)pcm_ahw_write,
	.ahw_close = (ahw_func)pcm_ahw_close,
	.ahw_init = (ahw_func)pcm_ahw_init,
	.ahw_destroy = (ahw_func)pcm_ahw_destroy,
};

struct audio_hw_elem g_pcm_ahw = {
	.name = "default",
	.instance = AUDIO_HW_TYPE_PCM,
	.card_name_pb = "hw:audiocodecdac",
	.card_name_cap = "hw:audiocodecadc",
	.ops = &pcm_ops,
};

#endif

/*
 * playback ahw
 * instance:	AUDIO_HW_TYPE_PCM_PB_ONLY
 * ops:		only support pcm_write
 * */
static struct audio_hw_ops pcm_pb_ops = {
	.ahw_open = (ahw_func)pcm_ahw_open,
	.ahw_read = NULL,
	.ahw_write = (ahw_func_xfer)pcm_ahw_write,
	.ahw_write_through = (ahw_func_xfer_through)pcm_ahw_write_through,
	.ahw_stop = (ahw_func)pcm_ahw_stop,
	.ahw_delay = (ahw_func)pcm_ahw_delay,
	.ahw_close = (ahw_func)pcm_ahw_close,
	.ahw_init = (ahw_func)pcm_ahw_init,
	.ahw_destroy = (ahw_func)pcm_ahw_destroy,
};

struct audio_hw_elem g_pcm_pb_ahw = {
	.name = "playback",
	.instance = AUDIO_HW_TYPE_PCM_PB_ONLY,
	.card_num = 0,
#if defined(CONFIG_SND_CODEC_AUDIOCODEC_DAC)
	.card_name_pb = "hw:audiocodec",
#elif defined(CONFIG_SND_PLATFORM_SUNXI_DAUDIO0)
	.card_name_pb = "hw:snddaudio0",
#else
	.card_name_pb = "hw:audiocodec",
#endif
	.ops = &pcm_pb_ops,
};

/*
 * playback ahw
 * instance:	AUDIO_HW_TYPE_PCM_PB_ONLY
 * ops:		only support pcm_write
 * */
static struct audio_hw_ops pcm_pb1_ops = {
	.ahw_open = (ahw_func)pcm_ahw_open,
	.ahw_read = NULL,
	.ahw_write = (ahw_func_xfer)pcm_ahw_write,
	.ahw_write_through = (ahw_func_xfer_through)pcm_ahw_write_through,
	.ahw_stop = (ahw_func)pcm_ahw_stop,
	.ahw_delay = (ahw_func)pcm_ahw_delay,
	.ahw_close = (ahw_func)pcm_ahw_close,
	.ahw_init = (ahw_func)pcm_ahw_init,
	.ahw_destroy = (ahw_func)pcm_ahw_destroy,
};

struct audio_hw_elem g_pcm_pb1_ahw = {
	.name = "playback1",
	.instance = AUDIO_HW_TYPE_PCM_PB_ONLY,
	.card_num = 1,
#if defined(CONFIG_SND_CODEC_AUDIOCODEC_DAC)
	.card_name_pb = "hw:audiocodec",
#elif defined(CONFIG_SND_PLATFORM_SUNXI_DAUDIO0)
	.card_name_pb = "hw:snddaudio0",
#else
	.card_name_pb = "hw:snddaudio0",
#endif
	.ops = &pcm_pb1_ops,
};

/*
 * playback uac ahw
 * instance:	AUDIO_HW_TYPE_PCM_PB_ONLY
 * ops:		only support pcm_write
 * */
static struct audio_hw_ops pcm_pb_uac_ops = {
	.ahw_open = (ahw_func)pcm_ahw_open,
	.ahw_read = NULL,
	.ahw_write = (ahw_func_xfer)pcm_ahw_write,
	.ahw_write_through = (ahw_func_xfer_through)pcm_ahw_write_through,
	.ahw_stop = (ahw_func)pcm_ahw_stop,
	.ahw_delay = (ahw_func)pcm_ahw_delay,
	.ahw_close = (ahw_func)pcm_ahw_close,
	.ahw_init = (ahw_func)pcm_ahw_init,
	.ahw_destroy = (ahw_func)pcm_ahw_destroy,
};

struct audio_hw_elem g_pcm_pb_uac_ahw = {
	.name = "playbackuac",
	.instance = AUDIO_HW_TYPE_PCM_PB_ONLY,
	.card_num = 2,
	.card_name_pb = "hw:UAC1Gadget",
	.ops = &pcm_pb_uac_ops,
};


/*
 * capture ahw
 * instance:	AUDIO_HW_TYPE_PCM_CAP_ONLY
 * ops:		only support pcm_read
 * */
static struct audio_hw_ops pcm_cap_ops = {
	.ahw_open = (ahw_func)pcm_ahw_open,
	.ahw_read = (ahw_func_xfer)pcm_ahw_read,
	.ahw_read_through = (ahw_func_xfer_through)pcm_ahw_read_through,
	.ahw_write = NULL,
	.ahw_close = (ahw_func)pcm_ahw_close,
	.ahw_init = (ahw_func)pcm_ahw_init,
	.ahw_destroy = (ahw_func)pcm_ahw_destroy,
};

struct audio_hw_elem g_pcm_cap_ahw = {
	.name = "capture",
	.instance = AUDIO_HW_TYPE_PCM_CAP_ONLY,
	.card_num = 0,
	.card_name_cap = "hw:audiocodec",
	.ops = &pcm_cap_ops,
};

/*
 * capture uac1 ahw
 * instance:	AUDIO_HW_TYPE_PCM_CAP_ONLY
 * ops:		only support pcm_read
 * */
static struct audio_hw_ops pcm_cap_uac_ops = {
	.ahw_open = (ahw_func)pcm_ahw_open,
	.ahw_read = (ahw_func_xfer)pcm_ahw_read,
	.ahw_read_through = (ahw_func_xfer_through)pcm_ahw_read_through,
	.ahw_write = NULL,
	.ahw_close = (ahw_func)pcm_ahw_close,
	.ahw_init = (ahw_func)pcm_ahw_init,
	.ahw_destroy = (ahw_func)pcm_ahw_destroy,
};

struct audio_hw_elem g_pcm_cap_uac_ahw = {
	.name = "captureuac",
	.instance = AUDIO_HW_TYPE_PCM_CAP_ONLY,
	.card_num = 2,
	.card_name_cap = "hw:UAC1Gadget",
	.ops = &pcm_cap_uac_ops,
};


#ifdef ENABLE_HW_MULTIPCM
/*
 * multicard ahw
 * instance:	AUDIO_HW_TYPE_PCM_MULTI
 * ops:		only support multi card read
 * */
static struct audio_hw_ops pcm_multi_ops = {
	.ahw_open = (ahw_func)pcm_ahw_multi_open,
	.ahw_read = (ahw_func_xfer)pcm_ahw_multi_read,
	.ahw_read_through = (ahw_func_xfer_through)pcm_ahw_multi_read_through,
	.ahw_write = NULL,
	.ahw_close = (ahw_func)pcm_ahw_multi_close,
	.ahw_init = (ahw_func)pcm_ahw_multi_init,
	.ahw_destroy = (ahw_func)pcm_ahw_multi_destroy,
};

struct audio_hw_elem g_pcm_multi_ahw = {
	.name = "multicard",
	.instance = AUDIO_HW_TYPE_PCM_MULTI,
	.ops = &pcm_multi_ops,
};
#endif
