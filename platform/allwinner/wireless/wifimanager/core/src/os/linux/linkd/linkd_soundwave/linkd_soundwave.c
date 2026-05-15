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
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <alsa/asoundlib.h>
#include <linkd.h>
#include <wifimg.h>
#include <wifi_log.h>
#include <adt.h>
#include <uci.h>

#define UCI_CONFIG_FILE "/etc/config/smartlinkd"

#define RECORDFILE "/tmp/smrecord.pcm"

/* this is for policy 2 */
/* decoded result length: [4, 13] */
#define SOUNDWAVE_RESULT_MAX_LEN   13
#define SOUNDWAVE_RESULT_MIN_LEN   4
/* max decoded result number */
#define SOUNDWAVE_RESULT_MAX_NUM   0x10

#define RET_DEC_ERROR   -1
#define RET_DEC_NORMAL   0
#define RET_DEC_NOTREADY 1
#define RET_DEC_END      2

#define PCM_DEVICE   "CaptureMic"
#define TIMEOUT      60

#ifdef RECORDFILE
static int recordfd;
#endif
/*wav Audio head format */
typedef struct _wave_pcm_hdr {
	char        riff[4];                // = "RIFF"
	int         size_8;                 // = FileSize - 8
	char        wave[4];                // = "WAVE"
	char        fmt[4];                 // = "fmt "
	int         fmt_size;               // = The size of the next structure : 16

	short int   format_tag;             // = PCM : 1
	short int   channels;               // = channels num : 1
	int         samples_per_sec;        // = Sampling Rate : 6000 | 8000 | 11025 | 16000
	int         avg_bytes_per_sec;      // = The number if bytes per second : samples_per_sec * bits_per_sample / 8
	short int   block_align;            // = Number if bytes per sample point : wBitsPerSample / 8
	short int   bits_per_sample;        // = Quantization bit number: 8 | 16

	char        data[4];                // = "data";
	int         data_size;              // = Pure data length : FileSize - 44
} wave_pcm_hdr;

/* default wav audio head data */
static wave_pcm_hdr default_wav_hdr =
{
	{ 'R', 'I', 'F', 'F' },
	0,
	{'W', 'A', 'V', 'E'},
	{'f', 'm', 't', ' '},
	.fmt_size = 16,
	.format_tag = 1,
	.channels = 1,
	.samples_per_sec = 0,  /* temp */
	.avg_bytes_per_sec = 0,  /* temp */
	.block_align = 2,
	.bits_per_sample = 16,
	{'d', 'a', 't', 'a'},
	0
};

typedef struct _sound_wave_resource {
	snd_pcm_t *capture_handle;
	void *decoder;
	short *pcm_buffer;
	int bsize;

	uint8_t data[SOUNDWAVE_RESULT_MAX_LEN + 1]; /* tmp for data process */
	uint8_t data_len;
	uint8_t result_total;
	uint8_t result_cnt;
	uint8_t result_len[SOUNDWAVE_RESULT_MAX_NUM];
	uint8_t result[SOUNDWAVE_RESULT_MAX_NUM][SOUNDWAVE_RESULT_MAX_LEN + 1];

	wifi_linkd_result_t linkd_result;
}sound_wave_resource;


static snd_pcm_t *alsa_init(char *device, int sample_rate)
{
	int err;

	WMG_DEBUG("device: %s sample_rate is %d\n", device, sample_rate);

	snd_pcm_t *capture_handle = NULL;
	snd_pcm_hw_params_t *hw_params = NULL;

	if ((err = snd_pcm_open(&capture_handle, device, SND_PCM_STREAM_CAPTURE, 0)) < 0) {
		WMG_DEBUG("cannot open audio device (%s)\n", snd_strerror(err));
		return NULL;
	}

	if ((err = snd_pcm_hw_params_malloc(&hw_params)) < 0) {
		WMG_DEBUG("cannot allocate hardware parameter structure (%s)\n", snd_strerror(err));
		goto fail;
	}

	if ((err = snd_pcm_hw_params_any(capture_handle, hw_params)) < 0) {
		WMG_DEBUG("cannot initialize hardware parameter structure (%s)\n", snd_strerror(err));
		goto fail;
	}

	if ((err = snd_pcm_hw_params_set_access(capture_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
		WMG_DEBUG("cannot allocate hardware parameter structure (%s)\n", snd_strerror(err));
		goto fail;
	}

	if ((err = snd_pcm_hw_params_set_format(capture_handle, hw_params, SND_PCM_FORMAT_S16_LE)) < 0) {
		WMG_DEBUG("cannot allocate hardware parameter structure (%s)\n", snd_strerror(err));
		goto fail;
	}

	if ((err = snd_pcm_hw_params_set_rate(capture_handle, hw_params, sample_rate, 0)) < 0) {
		WMG_DEBUG("cannot set sample rate (%s)\n", snd_strerror(err));
		goto fail;
	}

	if ((err = snd_pcm_hw_params_set_channels(capture_handle, hw_params, 1)) < 0) {
		WMG_DEBUG("cannot set channel count (%s)\n", snd_strerror(err));
		goto fail;
	}

	if ((err = snd_pcm_hw_params(capture_handle, hw_params)) < 0) {
		WMG_DEBUG("cannot set parameters (%s)\n", snd_strerror(err));
		goto fail;
	}

	snd_pcm_hw_params_free(hw_params);

	return capture_handle;
fail:
	WMG_DEBUG("close dev\n");
	snd_pcm_close(capture_handle);
	WMG_DEBUG("Fail\n");
	return NULL;
}

static void decoder_info(config_decoder_t config_decoder)
{
	WMG_INFO("---------------------------------------------------------------------------------\n");
	switch (config_decoder.freq_type) {
	case 0:WMG_INFO("frequency type:    \tFREQ_TYPE_LOW\n");break;
	case 1:WMG_INFO("frequency type:    \tFREQ_TYPE_MIDDLE\n");break;
	case 2:WMG_INFO("frequency type:    \tFREQ_TYPE_HIGH\n");break;
	default:WMG_INFO("frequency type:    \tERROR\n");break;
	}
	WMG_INFO("sample rate:      \t%d\n", config_decoder.sample_rate);
	WMG_INFO("max string length:\t%d\n", config_decoder.max_strlen);
	WMG_INFO("grounp symbol num:\t%d\n", config_decoder.group_symbol_num);
	if (config_decoder.error_correct == 1) {
		WMG_INFO("Error correction num:\t%d\n", config_decoder.error_correct_num);
	}
	WMG_INFO("---------------------------------------------------------------------------------\n");
}

static int alsa_record(snd_pcm_t *capture_handle, char *buf, int frames)
{
	int bufbyte;
	int r;
	r = snd_pcm_readi(capture_handle, buf, frames);
	if (r == -EPIPE) {
		WMG_DEBUG("overrun occurred\n");
		snd_pcm_prepare(capture_handle);
	} else if (r < 0) {
		WMG_DEBUG("error from read: %s\n", snd_strerror(r));
	} else if (r > 0) {
		// 2 bytes/sample, 1 or 2 channels, r: frames
	}
#ifdef RECORDFILE
	bufbyte = (default_wav_hdr.fmt_size / 8) * (default_wav_hdr.channels) * frames;
	if (write(recordfd, buf, bufbyte) != bufbyte) {
		WMG_ERROR("Error SNDWAV_Record[write]/n");
		exit(-1);
	}
#endif
	return r;
}

static void alsa_exit(snd_pcm_t *capture_handle)
{
	if (capture_handle) {
		int err;
		if ((err = snd_pcm_close(capture_handle)) < 0) {
			WMG_ERROR("snd pcm close fail:%s\n", snd_strerror(err));
			return;
		} else {
			WMG_DEBUG("snd pcm close success\n");
		}
	} else {
		WMG_DEBUG("snd_pcm_t capture handle is NULL\n");
	}
}

static int load_config(const char *section, const char *option, int value)
{
	struct uci_context *ctx = NULL;
	struct uci_package *pkg = NULL;
	struct uci_element *e = NULL;

	char cmd[100];
	ctx = uci_alloc_context(); //Allocate a new uci context
	if (UCI_OK != uci_load(ctx, UCI_CONFIG_FILE, &pkg)) {
		WMG_ERROR("opps!! uci_load error");
		goto cleanup;
	}

	uci_foreach_element(&pkg->sections, e) // loop through a list of uci elements
	{
		struct uci_section *s = uci_to_section(e);
		if (!strcmp(section, s->e.name)) {
			struct uci_option *o = uci_lookup_option(ctx, s, option);  //look up an option

			if ((NULL != o) && (UCI_TYPE_LIST == o->type)) {
				struct uci_element *e = NULL;
				uci_foreach_element(&o->v.list, e)
				{
					if (value >= 0) {
						sprintf(cmd, "%s %d", e->name, value);
					} else {
						sprintf(cmd, "%s", e->name);
					}
					wmg_system(cmd, NULL, 0);
				}

			}
		}
	}
	uci_unload(ctx, pkg);
cleanup:
	uci_free_context(ctx);
	ctx = NULL;
}

static uint8_t hex2num(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

static int8_t soundwave_process_result(sound_wave_resource *priv)
{
	int len, tmp, i, idx;
	char *data;
	uint8_t chksum;

	data = (char *)priv->data;
	len = priv->data_len;
	WMG_DEBUG("data (%d): %s\n", len, data);

	if (len < SOUNDWAVE_RESULT_MIN_LEN || len > SOUNDWAVE_RESULT_MAX_LEN) {
		WMG_DEBUG("invalid str len %d\n", len);
		return -1;
	}

	/* get checksum (last 2 byte) */
	tmp = hex2num(data[--len]);
	if (tmp < 0) {
		WMG_DEBUG("invalid chksum\n");
		return -1;
	}
	chksum = (uint8_t)tmp;

	tmp = hex2num(data[--len]);
	if (tmp < 0) {
		WMG_DEBUG("invalid chksum\n");
		return -1;
	}
	chksum += (uint8_t)tmp << 4;

	/* do checksum */
	tmp = 0;
	for (i = 0; i < len; ++i) {
		tmp += data[i];
	}
	if (((tmp + chksum) & 0xff) != 0xff) {
		WMG_DEBUG("chksum err, (0x%02x + 0x%02x) != 0xff\n", tmp, chksum);
		return -1;
	}

	WMG_DEBUG("result idx %c (%d)\n", *data, priv->result_total);
	idx = hex2num(*data);
	if (idx < 0 || idx >= SOUNDWAVE_RESULT_MAX_NUM) {
		return -1;
	}

	if (priv->result_len[idx] != 0) {
		return -1; /* get this result already, skip it */
	}

	++data; --len;
	if (idx == 0) {
		WMG_DEBUG("result max idx %c\n", *data);
		++data; --len; /* skip version, useless now */
		tmp = hex2num(*data);
		if (tmp < 0 || tmp >= SOUNDWAVE_RESULT_MAX_NUM) {
			return -1;
		}
		priv->result_total = tmp + 1;

		++data; --len;
		memcpy(priv->result[idx], data, len);
		priv->result_len[idx] = len;

		for (i = 0; i < priv->result_total; ++i) {
			if (priv->result_len[i] != 0) {
				++priv->result_cnt;
			}
		}
	} else {
		memcpy(priv->result[idx], data, len);
		priv->result_len[idx] = len;
		if (priv->result_total > 0) {
			++priv->result_cnt;
		}
	}

	WMG_DEBUG("result cnt %d (%d)\n", priv->result_cnt, priv->result_total);
	if (priv->result_total > 0 && priv->result_cnt == priv->result_total) {
		WMG_INFO("soundwave_process_result success, get all result: ");
		for (i = 0; i < priv->result_total; ++i) {
			printf("%s", priv->result[i]);
		}
		printf("\n");
		return 0;
	}
	return -1;
}

void *_soundwave_mode_main_loop(void *arg)
{
	pthread_detach(pthread_self());
	WMG_INFO("support soundwave mode config net(%lu)\n", pthread_self());
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;

	/* NOTE: can use main_loop_para->private to distinguish between soundwave and soundwave2 */
	printf("%s main_loop_para = %s\n", __func__, main_loop_para->private);

	sound_wave_resource *resource = NULL;

	int ret_dec = RET_DEC_NORMAL;
	int items, i;
	int _timeouts = TIMEOUT;
	char *token = NULL;
	bool is_receive = false;
	bool is_get_result = false;

	int soundwave_policy = 0; /* 1:policy 1, 2:policy 2 */
	if (!strncmp(main_loop_para->private, "soundwave2", 10)) {
		soundwave_policy = 2;
		WMG_DEBUG("run soundwave mode 1\n");
	} else {
		soundwave_policy = 1;
		WMG_DEBUG("run soundwave mode 1\n");
	}

	resource = malloc(sizeof(sound_wave_resource));
	if (resource == NULL) {
		WMG_ERROR("malloc fail\n");
		return -1;
	}
	memset(resource, 0, sizeof(sound_wave_resource));

	/* ADT param */
	config_decoder_t config_decoder;
	if (soundwave_policy == 1) {
		config_decoder.max_strlen = 101;  /* 2 + 32 + 2 + 63 + 2*/
		config_decoder.sample_rate = 16000;  /* FREQ_TYPE_LOW: 16000(default), FREQ_TYPE_MIDDLE:32000, FREQ_TYPE_HIGH:44100 */
		config_decoder.freq_type = FREQ_TYPE_LOW;
		config_decoder.group_symbol_num = 10;  /* group symbol number for decoder, MUST be the same as encoder */
		config_decoder.error_correct = 1;  /* use error correcting code function */
		config_decoder.error_correct_num = 4;  /* error correcting code capabilty */
	} else if (soundwave_policy == 2) {
		config_decoder.max_strlen = 13;  /* decoded result length: [4, 13]  max is 13 */
		config_decoder.sample_rate = 32000;  /* FREQ_TYPE_LOW: 16000, FREQ_TYPE_MIDDLE:32000(default), FREQ_TYPE_HIGH:44100 */
		config_decoder.freq_type = FREQ_TYPE_MIDDLE;
		config_decoder.group_symbol_num = 13;  /* group symbol number for decoder, MUST be the same as encoder */
		config_decoder.error_correct = 0;  /* use error correcting code function */
		config_decoder.error_correct_num = 0;  /* error correcting code capabilty */
	}

	default_wav_hdr.samples_per_sec = config_decoder.sample_rate;
	default_wav_hdr.avg_bytes_per_sec = config_decoder.sample_rate * 16 / 8;
	WMG_DEBUG("pcm device:%s,freq type:%d,Sampling:%d,timeout:%d\n",
		PCM_DEVICE, config_decoder.freq_type, config_decoder.sample_rate, _timeouts);
	decoder_info(config_decoder);
	load_config("record", "record_on", -1);   //open record device

#ifdef RECORDFILE
	if ((recordfd = open(RECORDFILE, O_WRONLY | O_CREAT, 0644)) == -1) {
		WMG_ERROR("Error open: [%s]/n", RECORDFILE);
		goto error;
	}
#endif

	/* create decoder handle */
	resource->decoder = decoder_create(&config_decoder);
	if (resource->decoder == NULL) {
		WMG_ERROR("allocate handle error !\n");
		goto error;
	}

	/* get buffer size and allocate buffer */
	resource->bsize = decoder_getbsize(resource->decoder);
	resource->pcm_buffer = (short *)malloc(sizeof(short) * resource->bsize);
	if (resource->pcm_buffer == NULL) {
		WMG_ERROR("allocate buffer error !\n");
		goto error;
	}
	WMG_DEBUG("bsize: %d\n", resource->bsize);
	resource->capture_handle = alsa_init(PCM_DEVICE, config_decoder.sample_rate);
	if (resource->capture_handle == NULL) {
		WMG_ERROR("alsa init fail!\n");
		goto error;
	}
	_timeouts = _timeouts * config_decoder.sample_rate / resource->bsize;
	pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
	if (soundwave_policy == 1) {
		while (ret_dec == RET_DEC_NORMAL && _timeouts--) {
			/*samples get from ADC */
			items = alsa_record(resource->capture_handle,
					    (char *)resource->pcm_buffer, resource->bsize);
			if (items < 0 && items != -EPIPE) {
				WMG_ERROR("alsa_record error\n");
			}

			/*padding with zeros if items is less than bsize samples*/
			for (i = items; i < resource->bsize; i++) {
				resource->pcm_buffer[i] = 0;
			}
			/* input the pcm data to decoder */
			ret_dec = decoder_fedpcm(resource->decoder, resource->pcm_buffer);
		}
		alsa_exit(resource->capture_handle);
		resource->capture_handle = NULL;
		/* check if we can get the output string */
		if (ret_dec != RET_DEC_ERROR) {
			/* get the decoder output */
			ret_dec = decoder_getstr(resource->decoder, resource->data);
			if (ret_dec == RET_DEC_NORMAL) {
				/* this is the final decoding output */
				WMG_DEBUG("recv outchar: %s\n", resource->data);
				token = strstr(resource->data, "::div::");
				if (token == NULL) {
					WMG_ERROR("get token NULL!\n");
					goto error;
				}
				*token = '\0';
				resource->linkd_result.ssid = resource->data;
				resource->linkd_result.psk = (token + 7);
				main_loop_para->result_cb(&resource->linkd_result, pthread_self());
				decoder_destroy(resource->decoder);
				resource->decoder = NULL;
				free(resource);
				return NULL;
			} else {
				/* decoding have not done, so nothing output */
				WMG_DEBUG("decoder output nothing!\n");
			}
		} else {
			WMG_DEBUG("decoder error\n");
		}
	} else if (soundwave_policy == 2) {
		while (is_get_result == false && _timeouts--) {
			/*samples get from ADC */
			items = alsa_record(resource->capture_handle,
					    (char *)resource->pcm_buffer, resource->bsize);
			if (items < 0 && items != -EPIPE) {
				WMG_ERROR("alsa_record error\n");
			}
			/*padding with zeros if items is less than bsize samples*/
			for (i = items; i < resource->bsize; i++) {
				resource->pcm_buffer[i] = 0;
			}
			/* input the pcm data to decoder */
			ret_dec = decoder_fedpcm(resource->decoder, resource->pcm_buffer);
			switch (ret_dec) {
			case RET_DEC_ERROR:
				WMG_DEBUG("decoder error\n");
				decoder_reset(resource->decoder);
				break;
			case RET_DEC_NORMAL:
				break;
			case RET_DEC_NOTREADY:
				WMG_DEBUG("decoder not ready\n");
				break;
			case RET_DEC_END:
				WMG_DEBUG("decoder end\n");
				memset(resource->data, '\0', sizeof(resource->data));
				ret_dec = decoder_getstr(resource->decoder, resource->data);
				if (ret_dec == RET_DEC_NOTREADY) {
					WMG_DEBUG("decoder result not ready\n");
				} else {
					decoder_reset(resource->decoder);
					/* process result */
					resource->data_len = strlen(resource->data);
					ret_dec = soundwave_process_result(resource);
					if (ret_dec == RET_DEC_NORMAL) {
						is_get_result = true;
						break;
					}
				}
				break;
			}

		}
		alsa_exit(resource->capture_handle);
		resource->capture_handle = NULL;
		/* check if we can get the output string */
		if (ret_dec == RET_DEC_NORMAL && is_get_result == true) {
			/* this is the final decoding output */
			char soundwave_result[128] = { 0 };
			char ssid_out[32] = { 0 };
			char psk_out[64] = { 0 };
			char *soundwave_result_p = &soundwave_result;
			for (int k = 0; k < resource->result_total; k++) {
				memcpy(soundwave_result_p,
				       resource->result[k], resource->result_len[k]);
				soundwave_result_p += resource->result_len[k];
			}
			int ssid_len = hex2num(soundwave_result[1]);
			ssid_len += hex2num(soundwave_result[0]) << 4;
			WMG_DEBUG("ssid_len = %d\n", ssid_len);
			memcpy(ssid_out, &soundwave_result[2], ssid_len);
			strcpy(psk_out, &soundwave_result[2 + ssid_len]);
			WMG_DEBUG("soundwave recv result: %s\n", soundwave_result);
			WMG_DEBUG("soundwave recv ssid_out: %s\n", ssid_out);
			WMG_DEBUG("soundwave recv psk_out: %s\n", psk_out);
			resource->linkd_result.ssid = ssid_out;
			resource->linkd_result.psk = psk_out;
			main_loop_para->result_cb(&resource->linkd_result, pthread_self());
			decoder_destroy(resource->decoder);
			resource->decoder = NULL;
			free(resource);
			return NULL;
		} else if (ret_dec == RET_DEC_ERROR) {
			WMG_DEBUG("decoder error\n");
		} else {
			/* decoding have not done, so nothing output */
			WMG_DEBUG("decoder output nothing!\n");
		}
	}
error:
	main_loop_para->result_cb(NULL, pthread_self());
	if (resource->decoder != NULL) {
		decoder_destroy(resource->decoder);
		resource->decoder = NULL;
	}
	WMG_INFO("exit soundwave mode config net(%lu)\n", pthread_self());
	free(resource);
	return NULL;
}
