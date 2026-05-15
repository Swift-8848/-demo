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
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

#include "audio_hw/audio_hw.h"
#include "AudioBase.h"
#include "audio_plugin/audio_plugin.h"
#include <AudioSystem.h>

#include "local_audio_hw.h"

#define PCM_MERGE_CARD_NAME_MAX		(24)
#define PCM_CARD_NUM_MAX		(2)
#define PCM_MERGE_CHANNELS_MAX     (16)

#ifdef MERGE_DEBUG
static char dumpch[PCM_CARD_NUM_MAX][32] ={"/tmp/ch1.pcm", "/tmp/ch2.pcm"};
FILE *g_chfile[PCM_CARD_NUM_MAX];
#endif

typedef struct pcm_merge_hw_config {
	char name[PCM_MERGE_CARD_NAME_MAX];
	uint32_t card;
	int32_t chnum;
	int8_t read_through;
	int8_t record_softvol;
	int8_t record_value;
	int8_t *chmap;
} pcm_merge_hw_config_t;

typedef struct pcm_merge_card_params {
	void *tbuf;
	uint32_t tbuf_len;
	struct pcm *pcm;
	struct as_pcm_config merge_pcm;
	struct as_pcm_config slave_pcm;
	struct list_head audio_plugin_list;
} pcm_merge_card_params_t;

typedef struct pcm_merge_card {
	pcm_merge_hw_config_t cards_config[PCM_CARD_NUM_MAX];
	pcm_merge_card_params_t cards_params[PCM_CARD_NUM_MAX];
	uint32_t frame_bytes;
	uint32_t period_size;
	uint32_t rate;
	int channels;
	int bits;
	int card_num;
	int chmap[PCM_MERGE_CHANNELS_MAX];
	bool in_use;
} pcm_merge_card_t;

bool pcm_merge_in_use(void *handle)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;

	return card_info->in_use;
}

static int pcm_merge_config_adjust(pcm_merge_card_params_t *card_params, uint32_t rate, uint8_t channels, uint8_t bits)
{
	struct as_pcm_config *pcm_config;
	struct as_pcm_config *slave_pcm;

	pcm_config = &card_params->merge_pcm;
	slave_pcm = &card_params->slave_pcm;
	if (!slave_pcm) {
		_err("slave pcm not setup");
		return -1;
	}

	pcm_config->rate = rate;
	pcm_config->periods = slave_pcm->periods;
	if (pcm_config->rate != slave_pcm->rate) {
		pcm_config->period_frames = slave_pcm->period_frames * pcm_config->rate
				/ slave_pcm->rate;
		/* ensure period_frames large enough with resample */
		if (slave_pcm->period_frames * pcm_config->rate % slave_pcm->rate > 0)
			pcm_config->period_frames++;
	} else {
		pcm_config->period_frames = slave_pcm->period_frames;
	}
#if 0
	if (pcm_config->format != slave_pcm->format) {
		_err("not support format convert now. %d->%d", pcm_config->format, slave_pcm->format);
	}
#endif
	pcm_config->buffer_frames = pcm_config->period_frames *
					pcm_config->periods;
	pcm_config->boundary = pcm_config->buffer_frames;
	while (pcm_config->boundary * 2 <= LONG_MAX - pcm_config->buffer_frames)
		pcm_config->boundary *= 2;
	switch (bits) {
		case 16:
			pcm_config->format = PCM_FORMAT_S16_LE;
			break;
		case 32:
			pcm_config->format = PCM_FORMAT_S32_LE;
			break;
		default:
			_err("unknown bits:%u", bits);
			break;
	}
	pcm_config->channels = channels;
	pcm_config->frame_bytes = 
		format_to_bits(pcm_config->format) / 8
		* pcm_config->channels;
#if 0
	_debug("pcm param adjust:");
	_debug("rate:        %u", pcm_config->rate);
	_debug("channels:    %u", pcm_config->channels);
	_debug("period_size: %u", pcm_config->period_frames);
	_debug("periods:     %u", pcm_config->periods);
#endif

	return 0;
}

int pcm_merge_set_card_channel_map(pcm_merge_card_params_t *card_params, uint8_t *map, uint32_t size)
{
	struct audio_plugin *ap;

	list_for_each_entry(ap, &card_params->audio_plugin_list, list) {
		if (!strcmp(ap->ap_name, "chmap"))
			goto found;
	}
	return -1;
found:
	if (!ap->ap_setup)
		return -1;
	return ap->ap_setup(ap, map, size);
}

int pcm_merge_set_channel_map(void* handle, int *array, unsigned int size)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;

	int i;
	if (size > ARRAY_SIZE(card_info->chmap))
		return -1;
	_info("channel map:");
	for (i = 0; i < size && size < ARRAY_SIZE(card_info->chmap); i++) {
		card_info->chmap[i] = array[i];
		_info("%d --> %d", array[i], i);
	}
	_info("-----------");
	card_info->channels = size;
	return 0;
}

void *pcm_merge_create(struct multi_card_attr *ca, unsigned int size)
{
	pcm_merge_card_t *card_info = NULL;
	pcm_merge_hw_config_t *cards_config = NULL;
	int i;

	if (size > PCM_CARD_NUM_MAX)
		goto err;

	card_info = as_alloc(sizeof(pcm_merge_card_t));
	if (!card_info) {
		_err("no memory");
		goto err;
	}

	for (i = 0; i < size; i++) {
		if (ca[i].card < 0 || ca[i].channels <= 0 || !ca[i].name) {
			_err("card num %d ch %d name %s is invalid", 
				ca[i].card, ca[i].channels, ca[i].name);
			goto err;
		}
		_debug("name:%s card:%d\n", ca[i].name, ca[i].card);
		cards_config = &card_info->cards_config[i];
		snprintf(cards_config->name, PCM_MERGE_CARD_NAME_MAX - 1, "%s", ca[i].name);
		cards_config->card = ca[i].card;
		cards_config->chnum = ca[i].channels;
		cards_config->read_through = ca[i].read_through;
		cards_config->record_softvol = ca[i].record_softvol;
		cards_config->record_value = ca[i].record_value;
		cards_config->chmap = ca[i].chmap;
	}

	card_info->card_num = size;

	for (i = 0; i < ARRAY_SIZE(card_info->chmap); i++)
		card_info->chmap[i] = -1;
	card_info->channels = -1;

	return card_info;

err:
	if (card_info)
		as_free(card_info);
	return NULL;
}

void pcm_merge_destroy(void *handle)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	int i;
	struct audio_plugin *ap = NULL, *tmp = NULL;

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		if (card_params->tbuf) {
			as_free(card_params->tbuf);
			card_params->tbuf = NULL;
			card_params->tbuf_len = 0;
		}

		list_for_each_entry_safe(ap, tmp, &card_params->audio_plugin_list, list) {
			list_del(&ap->list);
			ap->ap_release(ap);
			as_free(ap);
		}
	}

	as_free(card_info);

}

int pcm_merge_open(struct multi_pcm_attr *mpa)
{
	int i = 0;
	unsigned int flags = 0;
	audio_hw_t *ahw = mpa->ahw;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)mpa->handle;
	pcm_merge_hw_config_t *cards_config = NULL;
	pcm_merge_card_params_t *card_params = NULL;
	struct pcm_config config;
	as_pcm_config_t *pcm_config = NULL;

	_debug("\n");

	if (audio_hw_stream(ahw) == AS_SND_PCM_STREAM_CAPTURE)
		flags = PCM_IN;
	else {
		_err("stream %d is invaild \n", audio_hw_stream(ahw));
		return -1;
	}

	for (i = 0; i < card_info->card_num; i++) {
		cards_config = &card_info->cards_config[i];
		card_params = &card_info->cards_params[i];

		if (cards_config->read_through == 0)
			pcm_config = &mpa->card_pcm[i];
		else
			pcm_config = audio_hw_pcm_config(ahw);

		memset(&config, 0, sizeof(struct pcm_config));
		config.channels = mpa->card_pcm[i].channels;
		config.rate = pcm_config->rate;
		config.period_size = pcm_config->period_frames;
		config.period_count = pcm_config->periods;
		config.format = pcm_config->format;
		config.start_threshold = 0;
		config.stop_threshold = pcm_config->periods * pcm_config->period_frames;
		config.silence_threshold = 0;

		_info("card %u flag %u ch:%u rate:%u period_size:%u period %u bits %u start %u stop %u", \
			cards_config->card, flags, config.channels, config.rate, config.period_size, \
			config.period_count, pcm_format_to_bits(config.format), config.start_threshold, config.stop_threshold);

		card_params->pcm = pcm_open(cards_config->card, 0, flags, &config);
		if (!card_params->pcm || !pcm_is_ready(card_params->pcm)) {
			_err("Unable to open PCM device (%s)", pcm_get_error(card_params->pcm));
			return -1;
		}

#ifdef MERGE_DEBUG
		g_chfile[i] = fopen(dumpch[i], "wb+");
		if (!g_chfile[i]) {
			_err("open file %s error!\n", dumpch[i]);
			return -1;
		}
#endif
	}

	card_info->in_use = true;

	return 0;
}

int pcm_merge_setup_softvolume(void *handle, int index, uint16_t type)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = &card_info->cards_params[index];
	enum AUDIO_STREAM_TYPE stream_type = type;
	struct audio_plugin *ap;
	int ret = -1;

	list_for_each_entry(ap, &card_params->audio_plugin_list, list) {
		if (!strcmp(ap->ap_name, "softvol")) {
			if (ap->ap_setup)
				ret = ap->ap_setup(ap, &stream_type,
					sizeof(stream_type));
			break;
		}
	}
	return ret;
}

int pcm_merge_set_softvolume(int value, int stype)
{
    int err = 0;
    int volume_mode = 0;
    uint32_t volume_value = 0;

    volume_value = (uint32_t)(value | value << 16);
    volume_mode = 1;
    err = softvol_control_with_streamtype(stype, &volume_value, volume_mode);
    if (err != 0) {
        _err("softvol(t:%d, m:%d), val:%u, control failed:%d\n", stype, volume_mode, volume_value, err);
        return err;
    }

    return 0;
}

int pcm_merge_get_softvolume(int *value, int stype)
{
    int err = 0;
    int volume_mode = 0;
    uint32_t volume_value = 0;

    volume_mode = 0;
    err = softvol_control_with_streamtype(stype, &volume_value, volume_mode);
    if (err != 0) {
        _err("softvol(t:%d, m:%d), val:%u, control failed:%d\n", stype, volume_mode, volume_value, err);
        return err;
    }

    *value = volume_value & 0xffff;

    return 0;
}

int pcm_merge_hw_params(struct multi_pcm_attr *mpa)
{
	int ret = 0, i = 0;
	uint32_t len = 0;
	uint32_t chnum = 0;
	uint32_t src_len, dst_len;
	uint32_t frame_bytes = 0;
	audio_hw_t *ahw = mpa->ahw;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)mpa->handle;
	pcm_merge_hw_config_t *cards_config = NULL;
	pcm_merge_card_params_t *card_params = NULL;
	as_pcm_config_t *pcm_config = audio_hw_pcm_config(ahw);

	_debug("\n");
	card_info->bits = format_to_bits(pcm_config->format);
	card_info->period_size = pcm_config->period_frames;
	card_info->rate = pcm_config->rate;

	if (card_info->channels > 0 && card_info->channels != pcm_config->channels) {
		_err("card_info channels:%d, but channels=%d\n",
			card_info->channels, pcm_config->channels);
		return -1;
	}

	for (i = 0; i < card_info->card_num; i++) {
		cards_config = &card_info->cards_config[i];
		card_params = &card_info->cards_params[i];

		chnum += cards_config->chnum;

		if (cards_config->read_through == 0)
			memcpy(&card_params->slave_pcm, &mpa->card_pcm[i], sizeof(as_pcm_config_t));
		else {
			memcpy(&card_params->slave_pcm, pcm_config, sizeof(as_pcm_config_t));
			card_params->slave_pcm.channels = mpa->card_pcm[i].channels;
			card_params->slave_pcm.frame_bytes =
			format_to_bits(card_params->slave_pcm.format) / 8
			* card_params->slave_pcm.channels;
		}

		pcm_merge_config_adjust(card_params, pcm_config->rate, \
			cards_config->chnum, format_to_bits(pcm_config->format));

		frame_bytes += card_params->merge_pcm.frame_bytes;

		INIT_LIST_HEAD(&card_params->audio_plugin_list);

		if (card_params->slave_pcm.rate != card_params->merge_pcm.rate ||
			card_params->slave_pcm.channels != card_params->merge_pcm.channels ||
			card_params->slave_pcm.format != card_params->merge_pcm.format) {

			src_len = card_params->merge_pcm.period_frames * card_params->merge_pcm.frame_bytes;
			dst_len = card_params->slave_pcm.period_frames * card_params->slave_pcm.frame_bytes;
			/* max length */
			if (src_len < dst_len)
				len = dst_len;
			else
				len = src_len;

			len += 32;

			ap_add_default_plugin(&card_params->audio_plugin_list, 1);
			if (cards_config->chmap)
				pcm_merge_set_card_channel_map(card_params, cards_config->chmap, \
					ARRAY_SIZE(cards_config->chmap));

		} else {
			len = pcm_frames_to_bytes(card_params->pcm, pcm_config->period_frames);

			/* support soft volume only */
			extern const struct audio_plugin softvol_ap;
			struct audio_plugin *ap;
			ap = as_alloc(sizeof(struct audio_plugin));
			if (!ap)
				fatal("no memory");
			memcpy(ap, &softvol_ap, sizeof(struct audio_plugin));
			list_add_tail(&ap->list, &card_params->audio_plugin_list);
			ap->stream = 1;
		}

		/* setup softvol */
		if (cards_config->record_softvol)
			pcm_merge_setup_softvolume(card_info, i, AUDIO_STREAM_RECORD);

		if (card_params->tbuf != NULL && card_params->tbuf_len != len) {
			_info("tbuf_len=%u, len=%u, free it\n", card_params->tbuf_len, len);
			as_free(card_params->tbuf);
			card_params->tbuf = NULL;
		}
		if (!card_params->tbuf) {
			card_params->tbuf = as_alloc(len);
			card_params->tbuf_len = len;
			_info("create tbuf:%p, len=%u\n", card_params->tbuf, len);
		}
		if (!card_params->tbuf) {
			_err("no memory\n");
			return -1;
		}

	}

	card_info->frame_bytes = frame_bytes;

	if (chnum != pcm_config->channels) {
		_err("channels(%d) != main + sub (%u)\n",
			pcm_config->channels, chnum);
		return -1;
	}


	return ret;
}

int pcm_merge_prepare(void *handle)
{
	int ret = 0, i;
	struct audio_plugin *ap;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	pcm_merge_hw_config_t *cards_config = NULL;

	_debug("\n");
	
	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		cards_config = &card_info->cards_config[i];

		ret = pcm_prepare(card_params->pcm);
		if (ret != 0) {
			_err("prepare %s failed\n", cards_config->name);
		}

		list_for_each_entry(ap, &card_params->audio_plugin_list, list) {
			if (!ap->ap_update_mode)
				continue;
			ap->ap_update_mode(ap, &card_params->slave_pcm, &card_params->merge_pcm);
		}

		list_for_each_entry(ap, &card_params->audio_plugin_list, list) {
			if (ap->mode == AP_MODE_BYPASS)
				continue;
			ap->ap_init(ap);
		}

		if (cards_config->record_softvol)
			pcm_merge_set_softvolume(cards_config->record_value, AUDIO_STREAM_RECORD);
	}
	return ret;
}

int pcm_merge_start(void *handle)
{
	int ret = 0, i;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	pcm_merge_hw_config_t *cards_config = NULL;

	_debug("\n");

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		cards_config = &card_info->cards_config[i];
		ret = pcm_start(card_params->pcm);
		if (ret != 0) {
			_err("start %s failed\n", cards_config->name);
		}
	}
	return ret;
}

static void pcm_merge_reset(void *handle)
{
	int ret = 0, i;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	pcm_merge_hw_config_t *cards_config = NULL;

	_debug("\n");

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		cards_config = &card_info->cards_config[i];
		ret = pcm_stop(card_params->pcm);
		if (ret != 0) {
			_err("stop %s failed\n", cards_config->name);
		}

		ret = pcm_prepare(card_params->pcm);
		if (ret != 0) {
			_err("prepare %s failed\n", cards_config->name);
		}

		ret = pcm_start(card_params->pcm);
		if (ret != 0) {
			_err("start %s failed\n", cards_config->name);
		}
	}
}

static void pcm_merge_reset_buf(void *handle, uint32_t *offset, uint32_t silence_frames)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	int i;
	uint32_t msec = (silence_frames * 1000) / card_info->rate;
	uint32_t sframes = 0;
	as_pcm_config_t *pcm_config =NULL;

	_debug("\n");

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		pcm_config = &card_params->slave_pcm;

		sframes = msec * pcm_config->rate / 1000;
		memset(card_params->tbuf + offset[i], 0x0, pcm_frames_to_bytes(card_params->pcm, sframes));
	}
}

static void do_channel_map32(void *handle, uint32_t *buf, snd_pcm_uframes_t frames)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	int channels = card_info->channels;
	int mch = card_info->cards_config[0].chnum;
	int sch = card_info->cards_config[1].chnum;
	int i, j;
	uint32_t *buf1 = card_info->cards_params[0].tbuf;
	uint32_t *buf2 = card_info->cards_params[1].tbuf;
	uint32_t period_size = frames;


	for (i = 0; i < channels; i++) {
		for (j = 0; j < period_size; j++) {
			int index = card_info->chmap[i];
			if (index < mch)
				buf[i + channels * j] = buf1[index + j * mch];
			else
				buf[i + channels * j] = buf2[index - mch + j * sch];
		}
	}
}

static void do_channel_map16(void *handle, uint16_t *buf, snd_pcm_uframes_t frames)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;

	int channels = card_info->channels;
	int mch = card_info->cards_config[0].chnum;
	int sch = card_info->cards_config[1].chnum;
	int i, j;
	uint16_t *buf1 = card_info->cards_params[0].tbuf;
	uint16_t *buf2 = card_info->cards_params[1].tbuf;
	uint32_t period_size = frames;


	for (i = 0; i < channels; i++) {
		for (j = 0; j < period_size; j++) {
			int index = card_info->chmap[i];
			if (index < mch)
				buf[i + channels * j] = buf1[index + j * mch];
			else
				buf[i + channels * j] = buf2[index - mch + j * sch];
		}
	}

}

int _pcm_merge_read(void *handle, uint32_t *offset, unsigned int frame_count, uint32_t *rframes, bool *need_fill_silence)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;

	int ret = 0, i;
	as_pcm_config_t *pcm_config =NULL;
	uint32_t msec = 0;

	if (!frame_count)
		return 0;

	msec = (frame_count * 1000) / card_info->rate;

	for (i = 0; i < card_info->card_num; i++) {

		card_params = &card_info->cards_params[i];

		pcm_config = &card_params->slave_pcm;

		rframes[i] = msec * pcm_config->rate / 1000;
		if (rframes[i] > pcm_config->buffer_frames) {
			_err("read frame %u is large than buffer frames  %u", rframes[i], pcm_config->buffer_frames);
			goto err;
		}

		ret = pcm_readi(card_params->pcm, card_params->tbuf + offset[i], rframes[i]);
		if (ret != rframes[i]) {
			_info("pcm[%d] readi return %d frames %u\n",i, ret, rframes[i]);
			/*snd_pcm_dump(pcm);*/
			pcm_merge_reset(handle);
			*need_fill_silence = true;
			goto err;
		}
#ifdef MERGE_DEBUG
		ret = fwrite((char *)card_params->tbuf + offset[i], pcm_frames_to_bytes(card_params->pcm, 1), rframes[i], g_chfile[i]);
		if (ret != rframes[i]) {
			_err("-----fwrite failed!!, return %d\n", ret);
			goto err;
		}
#endif
	}
	ret = 0;
err:
	return ret;
}

/* Notice: bytes must be period_bytes*/
int pcm_merge_read(void *handle, void *buf, unsigned int bytes)
{
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;

	snd_pcm_sframes_t xfer = 0, total = bytes / card_info->frame_bytes;
	snd_pcm_uframes_t frames_loop = card_info->period_size;
	snd_pcm_sframes_t frames = total;
	snd_pcm_uframes_t size = 0;
	uint32_t offset[PCM_CARD_NUM_MAX] = {0};
	uint32_t rframes[PCM_CARD_NUM_MAX] = {0};
	int i, ret;
	bool need_fill_silence_frames = false;
	void *in_data = NULL;
	void *out_data = NULL;
	uint32_t out_size = 0, in_size = 0;
	int retry = 3;
	struct as_pcm_config *pcm_config = NULL;

#if 0
	int st;

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		st = pcm_state(card_params->pcm);
		if (st == 2) {
			pcm_merge_reset(handle);
			need_fill_silence_frames = true;
		} else if ((st != PCM_STATE_RUNNING && st != PCM_STATE_XRUN) ||
			(st !=PCM_STATE_RUNNING && st != PCM_STATE_XRUN)) {
			_info("unexpect st %d\n", st);
		}
	}
#endif

#ifdef MERGE_DEBUG
	struct timeval tv1, tv2;
	gettimeofday(&tv1, NULL);
#endif

	while (total > 0) {
		if (total < frames_loop)
			size = total;
		else
			size = frames_loop;

		ret = _pcm_merge_read(handle, offset, size, rframes, &need_fill_silence_frames);
		if (ret != 0) {
			_err("in_size=%lu, read_size=%d", size, ret);
			if (retry-- > 0)
				continue;
			break;
		}

		if (need_fill_silence_frames) {
			int silence_frames = card_info->period_size / 10;
			if (silence_frames > size)
				silence_frames = size;
			pcm_merge_reset_buf(handle, offset, silence_frames);
			need_fill_silence_frames = false;
		}

		for (i = 0; i < card_info->card_num; i++) {
			card_params = &card_info->cards_params[i];
			offset[i] += pcm_frames_to_bytes(card_params->pcm, rframes[i]);
		}
		total -= size;
		xfer += size;
	}

	if (xfer != frames) {
		_err("total[%ld] is not equal to read_size[%ld]", frames, xfer);
		xfer = -1;
		ret = -1;
		goto err;
	}

#ifdef MERGE_DEBUG
	gettimeofday(&tv2, NULL);
	printf("bytes=%u, frames=%ld, offset1=%u, offset2=%u ms=%ld\n", \
		bytes, frames, offset[0], offset[1], (tv2.tv_sec * 1000 + tv2.tv_usec / 1000) - (tv1.tv_sec * 1000 + tv1.tv_usec / 1000));
#endif
	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		pcm_config = &card_params->merge_pcm;
		if (need_audio_plugin(&card_params->audio_plugin_list)) {
			in_data = card_params->tbuf;
			in_size = rframes[i];
			do_audio_plugin(&card_params->audio_plugin_list, in_data, in_size, &out_data, &out_size);
			if (out_size != xfer) {
				_err("out_size[%u] is not equal to read_size[%ld]", out_size, xfer);
				xfer = -1;
				ret = -1;
				goto err;
			}
			memcpy(card_params->tbuf, out_data, pcm_config->frame_bytes * out_size);
		}
	}

	/*_info("bytes=%u, frames=%ld, offset1=%u, offset2=%u\n", bytes, frames, offset1, offset2);*/

	if (card_info->bits == 16) {
		do_channel_map16(handle, buf, xfer);
	} else if (card_info->bits == 32) {
		do_channel_map32(handle, buf, xfer);
	} else {
		fatal("unknown bits");
	}
err:
	return xfer > 0 ? (int)xfer : ret;
}

int pcm_merge_stop(void *handle)
{
	int ret = 0, i;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	pcm_merge_hw_config_t *cards_config = NULL;

	_debug("\n");

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		cards_config = &card_info->cards_config[i];
		ret = pcm_stop(card_params->pcm);
		if (ret != 0) {
			_err("stop %s failed\n", cards_config->name);
		}
	}
	return ret;

}

int pcm_merge_close(void *handle)
{
	int ret = 0, i;
	pcm_merge_card_t *card_info = (pcm_merge_card_t *)handle;
	pcm_merge_card_params_t *card_params = NULL;
	pcm_merge_hw_config_t *cards_config = NULL;

	_debug("\n");
	if (!handle)
		return -1;

	for (i = 0; i < card_info->card_num; i++) {
		card_params = &card_info->cards_params[i];
		cards_config = &card_info->cards_config[i];
		ret = pcm_close(card_params->pcm);
		if (ret != 0) {
			_err("close %s failed\n", cards_config->name);
		}
		card_params->pcm = NULL;
	}

#ifdef MERGE_DEBUG
	for (i = 0; i < card_info->card_num; i++) {
		if (g_chfile[i]) {
			fflush(g_chfile[i]);
			fsync(fileno(g_chfile[i]));
			fclose(g_chfile[i]);
			g_chfile[i] = NULL;
		}
	}
#endif
	card_info->in_use = false;

	return 0;
}
