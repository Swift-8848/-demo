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
#define TAG	"AP-MixerControl"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "audio_plugin/audio_plugin.h"
#include "AudioBase.h"
#include "local_audio_plugin.h"

#include <AudioSystem.h>

static LIST_HEAD(g_mixer_ctrl_stream_list);

static as_mutex_t g_mc_mutex;
#define mc_lock()	as_mutex_lock(g_mc_mutex)
#define mc_unlock()	as_mutex_unlock(g_mc_mutex)
static int g_pb_cnt;
static int g_rc_cnt;

struct controls_name {
	char **playback_name;
	int32_t *pb_val;
	uint16_t pb_num;
	char **record_name;
	int32_t *rc_val;
	uint16_t rc_num;
};

#ifndef ENABLE_PARSE_PARAMS

static char *g_normal_pb_card0[] = {
	"LINEOUT Switch",
	"SPK Switch"
};

static int g_normal_pb_val_card0[] = {
	1, 1,
};

static char *g_normal_rc_card0[] = {
	"MIC Switch",
	"rx sync mode"
};

static int g_normal_rc_val_card0[] = {
	1, 0,
};

static char *g_aec_pb_card0[] = {
	"LINEOUT Switch",
	"SPK Switch",
	"tx hub mode"
};

static int g_aec_pb_val_card0[] = {
	1, 1, 1,
};

static char *g_aec_rc_card0[] = {
	"MIC Switch",
	"rx sync mode"
};

static int g_aec_rc_val_card0[] = {
	1, 1,
};

static char *g_aec_pb_card1[] = {
	"loopback debug",
	"tx hub mode"
};

static int g_aec_pb_val_card1[] = {
	1, 1,
};

static char *g_aec_rc_card1[] = {
	"rx sync mode"
};

static int g_aec_rc_val_card1[] = {
	1,
};

static struct controls_name g_normal_controls_name[MIXER_CONTROL_CARD_NUM_MAX] = {
	{
		.playback_name		= g_normal_pb_card0,
		.pb_val				= g_normal_pb_val_card0,
		.pb_num				= ARRAY_SIZE(g_normal_pb_card0),
		.record_name		= g_normal_rc_card0,
		.rc_val				= g_normal_rc_val_card0,
		.rc_num 			= ARRAY_SIZE(g_normal_rc_card0),
	},
};

static struct controls_name g_aec_controls_name[MIXER_CONTROL_CARD_NUM_MAX] = {
	{
		.playback_name		= g_aec_pb_card0,
		.pb_val				= g_aec_pb_val_card0,
		.pb_num				= ARRAY_SIZE(g_aec_pb_card0),
		.record_name		= g_aec_rc_card0,
		.rc_val				= g_aec_rc_val_card0,
		.rc_num 			= ARRAY_SIZE(g_aec_rc_card0),
	},
	{
		.playback_name		= g_aec_pb_card1,
		.pb_val				= g_aec_pb_val_card1,
		.pb_num				= ARRAY_SIZE(g_aec_pb_card1),
		.record_name		= g_aec_rc_card1,
		.rc_val				= g_aec_rc_val_card1,
		.rc_num 			= ARRAY_SIZE(g_aec_rc_card1),
	},
};

#endif

struct mixer_ctl_config_params {
	struct list_head list;
	struct controls_name mixer_ctl_path[MIXER_CONTROL_CARD_NUM_MAX];
	int8_t use_default_pararms;
	enum AUDIO_CONTROL_TYPE control_type;
};

struct mixer_ctl_data {
	struct mixer_ctl_config_params *mc_params;
	struct mixer *mixer[MIXER_CONTROL_CARD_NUM_MAX];
	uint16_t card_num;
};

static void mixer_ctl_free_path_params(struct controls_name *mixer_ctl_path)
{
	int i = 0;

	for (i = 0; i < MIXER_CONTROL_CARD_NUM_MAX; i++) {
		if (mixer_ctl_path[i].playback_name) {
			as_free(mixer_ctl_path[i].playback_name);
			mixer_ctl_path[i].playback_name = NULL;
		}

		if (mixer_ctl_path[i].pb_val) {
			as_free(mixer_ctl_path[i].pb_val);
			mixer_ctl_path[i].pb_val = NULL;
		}

		if (mixer_ctl_path[i].record_name) {
			as_free(mixer_ctl_path[i].record_name);
			mixer_ctl_path[i].record_name = NULL;
		}

		if (mixer_ctl_path[i].rc_val) {
			as_free(mixer_ctl_path[i].rc_val);
			mixer_ctl_path[i].rc_val = NULL;
		}
	}
}

static void mixer_ctl_remove_params(void)
{
	struct mixer_ctl_config_params *mixer_params = NULL, *tmp = NULL;

	list_for_each_entry_safe(mixer_params, tmp, &g_mixer_ctrl_stream_list, list) {
		if (mixer_params) {
			list_del(&mixer_params->list);
			if (!mixer_params->use_default_pararms)
				mixer_ctl_free_path_params(mixer_params->mixer_ctl_path);
			as_free(mixer_params);
		}
	}
}

int MixerControlDeInit(void)
{
	if (g_mc_mutex == NULL)
		return 0;

	as_mutex_destroy(g_mc_mutex);
	g_mc_mutex = NULL;

	mixer_ctl_remove_params();

	return 0;
}

static void mixer_ctl_add_params(struct aplugin_mixer_control_params *mixer_ctl_params,
			struct controls_name *default_params, int index, enum AUDIO_CONTROL_TYPE type)
{
	struct mixer_ctl_config_params *mixer_params = NULL;

	list_for_each_entry(mixer_params, &g_mixer_ctrl_stream_list, list) {
		if (mixer_params->control_type == type) {
			goto mc_already_create;
		}
	}

	_debug("type:%d init", type);
	mixer_params = as_alloc(sizeof(struct mixer_ctl_config_params));
	if (!mixer_params) {
		_err("malloc failed");
		goto err;
	}

	INIT_LIST_HEAD(&mixer_params->list);

	mixer_params->control_type = type;

	if (mixer_ctl_params)
		mixer_params->use_default_pararms = 0;
	else if (default_params)
		mixer_params->use_default_pararms = 1;

	list_add_tail(&mixer_params->list, &g_mixer_ctrl_stream_list);

mc_already_create:

#ifdef ENABLE_PARSE_PARAMS

	if (mixer_ctl_params) {

		int i = 0;

		if (mixer_ctl_params->pb_control_num) {
			mixer_params->mixer_ctl_path[index].playback_name = (char **)as_alloc(mixer_ctl_params->pb_control_num * sizeof(char*));
			if (!mixer_params->mixer_ctl_path[index].playback_name) {
				_err("malloc failed");
				goto err;
			}

			mixer_params->mixer_ctl_path[index].playback_name[0] =
				(char *)as_alloc(sizeof(char) * MIXER_CONTROL_NAME_MAX * mixer_ctl_params->pb_control_num);
			if (!mixer_params->mixer_ctl_path[index].playback_name[0]) {
				_err("malloc failed");
				goto err;
			}

			for (i = 1; i< mixer_ctl_params->pb_control_num; i++) {
				mixer_params->mixer_ctl_path[index].playback_name[i] =
					mixer_params->mixer_ctl_path[index].playback_name[0] + i * MIXER_CONTROL_NAME_MAX;
			}

			mixer_params->mixer_ctl_path[index].pb_val = (int32_t *)as_alloc(mixer_ctl_params->pb_control_num * sizeof(int32_t));
			if (!mixer_params->mixer_ctl_path[index].pb_val) {
				_err("malloc failed");
				goto err;
			}

			mixer_params->mixer_ctl_path[index].pb_num = mixer_ctl_params->pb_control_num;

			for (i = 0; i < mixer_ctl_params->pb_control_num; i++) {
				strncpy(mixer_params->mixer_ctl_path[index].playback_name[i],
					mixer_ctl_params->playback_control_name[i], MIXER_CONTROL_NAME_MAX);
				mixer_params->mixer_ctl_path[index].pb_val[i] = mixer_ctl_params->pb_control_val[i];
			}
		}

		if (mixer_ctl_params->cap_control_num) {
			mixer_params->mixer_ctl_path[index].record_name = (char **)as_alloc(mixer_ctl_params->cap_control_num * sizeof(char*));
			if (!mixer_params->mixer_ctl_path[index].record_name) {
				_err("malloc failed");
				goto err;
			}

			mixer_params->mixer_ctl_path[index].record_name[0] =
				(char *)as_alloc(sizeof(char) * MIXER_CONTROL_NAME_MAX * mixer_ctl_params->cap_control_num);
			if (!mixer_params->mixer_ctl_path[index].record_name[0]) {
				_err("malloc failed");
				goto err;
			}

			for (i = 1; i< mixer_ctl_params->cap_control_num; i++) {
				mixer_params->mixer_ctl_path[index].record_name[i] =
					mixer_params->mixer_ctl_path[index].record_name[0] + i * MIXER_CONTROL_NAME_MAX;
			}

			mixer_params->mixer_ctl_path[index].rc_val = (int32_t *)as_alloc(mixer_ctl_params->cap_control_num * sizeof(int32_t));
			if (!mixer_params->mixer_ctl_path[index].rc_val) {
				_err("malloc failed");
				goto err;
			}

			mixer_params->mixer_ctl_path[index].rc_num = mixer_ctl_params->cap_control_num;

			for (i = 0; i < mixer_ctl_params->cap_control_num; i++) {
				strncpy(mixer_params->mixer_ctl_path[index].record_name[i],
					mixer_ctl_params->capture_control_name[i], MIXER_CONTROL_NAME_MAX);
				mixer_params->mixer_ctl_path[index].rc_val[i] = mixer_ctl_params->cap_control_val[i];
			}
		}

	}
#else
	if (default_params[index].pb_num || default_params[index].rc_num) {
		memcpy(&mixer_params->mixer_ctl_path[index], &default_params[index], sizeof(struct controls_name));
	}
#endif

	return;

err:
	if (mixer_params)
		as_free(mixer_params);
	if (mixer_params->mixer_ctl_path[index].playback_name) {
		as_free(mixer_params->mixer_ctl_path[index].playback_name);
		mixer_params->mixer_ctl_path[index].playback_name = NULL;
	}
	if (mixer_params->mixer_ctl_path[index].pb_val) {
		as_free(mixer_params->mixer_ctl_path[index].pb_val);
		mixer_params->mixer_ctl_path[index].pb_val = NULL;
	}
	if (mixer_params->mixer_ctl_path[index].record_name) {
		as_free(mixer_params->mixer_ctl_path[index].record_name);
		mixer_params->mixer_ctl_path[index].record_name = NULL;
	}
	if (mixer_params->mixer_ctl_path[index].rc_val) {
		as_free(mixer_params->mixer_ctl_path[index].rc_val);
		mixer_params->mixer_ctl_path[index].rc_val = NULL;
	}
	return;
}

int MixerControlInit(void)
{
	int i = 0;
	g_mc_mutex = as_mutex_init();

#ifdef ENABLE_PARSE_PARAMS
	int ret = 0;
	void *tmp_config;
	struct aplugin_mixer_control_params *mixer_ctl_params;

	ret = as_plugin_params_open(&g_as_plugin_config_params);
	if (ret != 0) {
		_err("as_plugin_params_open failed");
		return -1;
	}

	for (i = 0; i < MIXER_CONTROL_CARD_NUM_MAX; i++) {
		tmp_config = as_plugin_params_init("path_pb_normal", &g_as_plugin_config_params, i);
		if (tmp_config != NULL) {
			mixer_ctl_params = (struct aplugin_mixer_control_params *)tmp_config;
			mixer_ctl_add_params(mixer_ctl_params, NULL, i, AUDIO_CONTROL_NORMAL);
		} else {
			_debug("parse mixer params path_pb_normal null, use default config");
		}

		tmp_config = as_plugin_params_init("path_cap_normal", &g_as_plugin_config_params, i);
		if (tmp_config != NULL) {
			mixer_ctl_params = (struct aplugin_mixer_control_params *)tmp_config;
			mixer_ctl_add_params(mixer_ctl_params, NULL, i, AUDIO_CONTROL_NORMAL);
		} else {
			_debug("parse mixer params path_cap_normal null, use default config");
		}

		tmp_config = as_plugin_params_init("path_pb_aec", &g_as_plugin_config_params, i);
		if (tmp_config != NULL) {
			mixer_ctl_params = (struct aplugin_mixer_control_params *)tmp_config;
			mixer_ctl_add_params(mixer_ctl_params, NULL, i, AUDIO_CONTROL_AEC);
		} else {
			_debug("parse mixer params path_pb_aec null, use default config");
		}

		tmp_config = as_plugin_params_init("path_cap_aec", &g_as_plugin_config_params, i);
		if (tmp_config != NULL) {
			mixer_ctl_params = (struct aplugin_mixer_control_params *)tmp_config;
			mixer_ctl_add_params(mixer_ctl_params, NULL, i, AUDIO_CONTROL_AEC);
		} else {
			_debug("parse mixer params path_cap_aec null, use default config");
		}
	}

	as_plugin_params_close(&g_as_plugin_config_params);
#else
	for (i = 0; i < MIXER_CONTROL_CARD_NUM_MAX; i++) {
		mixer_ctl_add_params(NULL, g_normal_controls_name, i, AUDIO_CONTROL_NORMAL);
		mixer_ctl_add_params(NULL, g_aec_controls_name, i, AUDIO_CONTROL_AEC);
	}
#endif
	return 0;
}

static int mixerctl_init(struct audio_plugin *ap)
{
	struct mixer_ctl_data *mc = ap->private_data;

	if (mc != NULL)
		return 0;

	_debug("");
	mc = as_alloc(sizeof(struct mixer_ctl_data));
	ap->private_data = mc;

#ifdef ENABLE_PARSE_PARAMS
	int ret = 0;
	void *tmp_config;
	ret = as_plugin_params_open(&g_as_plugin_config_params);
	if (ret != 0) {
		_err("as_plugin_params_open failed");
		return -1;
	}

	tmp_config = as_plugin_params_init("card_num", &g_as_plugin_config_params, -1);
	if (tmp_config != NULL) {
		mc->card_num = *(int32_t *)tmp_config;
	} else {
		_debug("parse mixer params card_num null, use default config");
		mc->card_num = MIXER_CONTROL_CARD_NUM_MAX;
	}
	as_plugin_params_close(&g_as_plugin_config_params);
#else
	mc->card_num = MIXER_CONTROL_CARD_NUM_MAX;
#endif

	return 0;
}

static int mixerctl_ap_setup(struct audio_plugin *ap, void *para, uint32_t size)
{
	struct mixer_ctl_data *mc;
	enum AUDIO_CONTROL_TYPE type;
	struct mixer_ctl_config_params *mixer_params = NULL;

	if (size != sizeof(enum AUDIO_CONTROL_TYPE))
		return -1;

	type = *(enum AUDIO_CONTROL_TYPE *)para;

	if (!ap->private_data)
		mixerctl_init(ap);

	list_for_each_entry(mixer_params, &g_mixer_ctrl_stream_list, list) {
		if (mixer_params->control_type == type) {
			mc = ap->private_data;

			mc->mc_params = mixer_params;
			return 0;
		}
	}

	return -1;
}

static void mixerctl_set_val(struct mixer *mixer, char **controls, int num, int *val)
{
	struct mixer_ctl *ctl;
	enum mixer_ctl_type type;
	unsigned int num_ctl_values;
	int i,j;

	for (i = 0; i < num; i++) {
		ctl = mixer_get_ctl_by_name(mixer, controls[i]);
		type = mixer_ctl_get_type(ctl);
		if (type != MIXER_CTL_TYPE_BOOL && type != MIXER_CTL_TYPE_INT && type != MIXER_CTL_TYPE_ENUM) {
			_err("It's not support type %d", type);
			return;
		}
		num_ctl_values = mixer_ctl_get_num_values(ctl);
		for (j = 0; j < num_ctl_values; j++) {
			if (mixer_ctl_set_value(ctl, j, val[i])) {
				_err("Error: invalid value for index %u\n", j);
				return;
			}
		} 
	}
}

static bool mixerctl_update_mode(struct audio_plugin *ap, struct as_pcm_config *src_config, struct as_pcm_config *dst_config)
{
	struct mixer_ctl_data *mc;
	struct mixer_ctl_config_params *mixer_ctl_params = NULL;
	uint8_t stream = 0;
	int i = 0;
	struct controls_name *controls = NULL;

	if (!ap->private_data)
		mixerctl_init(ap);

	mc = ap->private_data;

	mc_lock();

	mixer_ctl_params = mc->mc_params;
	if (!mixer_ctl_params) {
		_info("please setup first");
		goto out;
	}

	stream = ap->stream;
	controls = mixer_ctl_params->mixer_ctl_path;

	if (stream == 0) {
		g_pb_cnt++;
		if (g_pb_cnt > 1) {
			goto out;
		}
	}
	else if (stream == 1) {
		g_rc_cnt++;
		if (g_rc_cnt > 1) {
			goto out;
		}
	}

	for (i = 0; i < mc->card_num; i++) {
		mc->mixer[i] = mixer_open(i);
		if (!mc->mixer[i]) {
			_err("Failed to open mixer\n");
			goto out;
		}
	}

	for (i = 0; i < mc->card_num; i++) {
		if (stream == 0) {
			if (controls[i].pb_num)
				mixerctl_set_val(mc->mixer[i], controls[i].playback_name, controls[i].pb_num, controls[i].pb_val);
		}
		else if (stream == 1) {
			if (controls[i].rc_num)
				mixerctl_set_val(mc->mixer[i], controls[i].record_name, controls[i].rc_num, controls[i].rc_val);
		}
	}

	for (i = 0; i < mc->card_num; i++) {
		if (mc->mixer[i]) {
			mixer_close(mc->mixer[i]);
			mc->mixer[i] = NULL;
		}
	}

	_info("set %s type %d mixer control", stream ? "Record" : "Playback", mixer_ctl_params->control_type);

out:
	mc_unlock();

	ap->mode = AP_MODE_BYPASS;
	return 0;
}

static int mixerctl_release(struct audio_plugin *ap)
{
	struct mixer_ctl_data *mc = ap->private_data;
	struct mixer_ctl_config_params *mixer_ctl_params = NULL;
	uint8_t stream = 0;
	int i = 0;

	if (!mc)
		return 0;

	mc_lock();

	mixer_ctl_params = mc->mc_params;
	if (!mixer_ctl_params) {
		_info("please setup first");
		goto out;
	}

	stream = ap->stream;

	if (stream == 0) {
		if (g_pb_cnt == 0) {
			_debug("g_pb_cnt already 0");
			mc_unlock();
			return 0;
		}
		g_pb_cnt--;
		if (g_pb_cnt != 0)
			goto out;
	} else if (stream == 1) {
		if (g_rc_cnt == 0) {
			_debug("g_rc_cnt already 0");
			mc_unlock();
			return 0;
		}
		g_rc_cnt--;
		if (g_rc_cnt != 0)
			goto out;
	}
out:
	mc_unlock();

	if (ap->private_data) {
		ap->private_data = NULL;
		as_free(mc);
	}
	return 0;
}

/*
 * 运行mixerctl会打开配置的control
 * 运行mixerctl插件
 */
const struct audio_plugin mixer_control = {
	.ap_name =		"mixerctl",
	.ap_init =		mixerctl_init,
	.ap_release =		mixerctl_release,
	.ap_update_mode =	mixerctl_update_mode,
	.ap_setup =		mixerctl_ap_setup,
	.mode =			AP_MODE_BYPASS,
};
