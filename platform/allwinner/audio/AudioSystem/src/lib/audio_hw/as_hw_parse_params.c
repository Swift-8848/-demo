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

#define TAG	"AS-HW-PARSE"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "audio_hw/audio_hw.h"
#include "AudioBase.h"
#include "local_audio_hw.h"

#include "AudioSystem.h"
#include <json-c/json.h>

static char g_json_path[32] = "/etc/as_config.json";

/* supported object types */

typedef enum hw_config_type
{
	hw_config_type_null,
	hw_config_type_pcm,
	hw_config_type_multi_card,
	hw_config_type_multi_channel_map,
	hw_config_type_max
} hw_config_type;

static int get_hw_elem_array_val_int(struct json_object *child_obj, const char *val_name, int8_t *val, uint32_t *len)
{
	enum json_type obj_type;
	struct json_object *obj = NULL;
	struct json_object *int_obj = NULL;
	int i;

	if (val_name)
		obj = json_object_object_get(child_obj, val_name);
	else
		obj = child_obj;

	if (!obj) {
		_debug("unknowed obj:%s\n", val_name);
		goto out;
	}

	if (len)
		*len = json_object_array_length(obj);

	for(i = 0; i < json_object_array_length(obj); i++) {
		int_obj = json_object_array_get_idx(obj, i);
		obj_type = json_object_get_type(int_obj);
		if (obj_type != json_type_int) {
			_err("It is must be int type\n");
			goto out;
		}
		val[i] = json_object_get_int(int_obj);
	}

out:
	return 0;

}

static int get_hw_elem_val(struct json_object *child_obj, const char *val_name, void *val)
{
	struct json_object *obj = NULL;
	enum json_type obj_type;
	int i;
	int32_t tmp;

	obj = json_object_object_get(child_obj, val_name);
	if (!obj) {
		_debug("unknowed obj:%s", val_name);
		goto out;
	}

	obj_type = json_object_get_type(obj);

	switch(obj_type)
	{
		case json_type_int:
			tmp = json_object_get_int(obj);
			*(int32_t *)val = tmp;
		break;

		case json_type_string:
			snprintf((char *)val, AS_HW_NAME_MAX , "hw:%s", json_object_get_string(obj));
		break;

		default:
		_info("unsupported type:%d\n", obj_type);
		break;
	}

out:
	return 0;
}

static void get_pcm_hw_multi_card_elems(struct json_object *child_obj, const char *prefix_name,
		struct ahw_multi_card_params *ahw_mc_params, int index, int card_index)
{
	char value_name[64];

	if (index >= 0 && index == card_index) {
		snprintf(value_name, sizeof(value_name), "%s_name_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, ahw_mc_params->card_name);
		snprintf(value_name, sizeof(value_name), "%s_num_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_mc_params->card_num);
		snprintf(value_name, sizeof(value_name), "%s_channel_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_mc_params->channels);
		snprintf(value_name, sizeof(value_name), "%s_read_through_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_mc_params->read_through);
		snprintf(value_name, sizeof(value_name), "%s_record_softvol_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_mc_params->record_softvol);
		snprintf(value_name, sizeof(value_name), "%s_record_value_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_mc_params->record_value);
		snprintf(value_name, sizeof(value_name), "%s_channle_map_%d", prefix_name, card_index);
		get_hw_elem_array_val_int(child_obj, value_name, ahw_mc_params->chmap, NULL);
	}
}

static void get_pcm_hw_multi_elems(struct json_object *child_obj, const char *prefix_name,
			struct ahw_params *ahw_params, int index, int card_index)
{
	char value_name[64];

	if (index >= 0 && index == card_index) {
		snprintf(value_name, sizeof(value_name), "%s_rate_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_params->rate);
		snprintf(value_name, sizeof(value_name), "%s_channels_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_params->channels);
		snprintf(value_name, sizeof(value_name), "%s_bits_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_params->bits);
		snprintf(value_name, sizeof(value_name), "%s_period_size_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_params->period_frames);
		snprintf(value_name, sizeof(value_name), "%s_periods_%d", prefix_name, card_index);
		get_hw_elem_val(child_obj, value_name, &ahw_params->periods);
	} else if (index < 0 && card_index < 0) {
		snprintf(value_name, sizeof(value_name), "%s_rate", prefix_name);
		get_hw_elem_val(child_obj, value_name, &ahw_params->rate);
		snprintf(value_name, sizeof(value_name), "%s_channels", prefix_name);
		get_hw_elem_val(child_obj, value_name, &ahw_params->channels);
		snprintf(value_name, sizeof(value_name), "%s_bits", prefix_name);
		get_hw_elem_val(child_obj, value_name, &ahw_params->bits);
		snprintf(value_name, sizeof(value_name), "%s_period_size", prefix_name);
		get_hw_elem_val(child_obj, value_name, &ahw_params->period_frames);
		snprintf(value_name, sizeof(value_name), "%s_periods", prefix_name);
		get_hw_elem_val(child_obj, value_name, &ahw_params->periods);
	}
}

static void get_pcm_hw_elems(struct json_object *child_obj, const char *prefix_name, struct ahw_params *ahw_params)
{
	char value_name[64];

	snprintf(value_name, sizeof(value_name), "%s_rate", prefix_name);
	get_hw_elem_val(child_obj, value_name, &ahw_params->rate);
	snprintf(value_name, sizeof(value_name), "%s_channels", prefix_name);
	get_hw_elem_val(child_obj, value_name, &ahw_params->channels);
	snprintf(value_name, sizeof(value_name), "%s_bits", prefix_name);
	get_hw_elem_val(child_obj, value_name, &ahw_params->bits);
	snprintf(value_name, sizeof(value_name), "%s_period_size", prefix_name);
	get_hw_elem_val(child_obj, value_name, &ahw_params->period_frames);
	snprintf(value_name, sizeof(value_name), "%s_periods", prefix_name);
	get_hw_elem_val(child_obj, value_name, &ahw_params->periods);
	snprintf(value_name, sizeof(value_name), "%s_card", prefix_name);
	get_hw_elem_val(child_obj, value_name, ahw_params->card_name);
	snprintf(value_name, sizeof(value_name), "%s_card_num", prefix_name);
	get_hw_elem_val(child_obj, value_name, &ahw_params->card_num);
}

static int get_hw_array_val(struct json_object *key_obj, const char *prefix_name, uint32_t prefix_len,
		struct as_hw_config_params *params, int index)
{
	struct json_object *child_obj = NULL;
	int i = 0;

	for(i = 0; i < json_object_array_length(key_obj); i++) {
		child_obj = json_object_array_get_idx(key_obj, i);
		if (child_obj == NULL) {
			_err("get child_obj %s failed", prefix_name);
			continue;
		}
		if (!strncmp(prefix_name, "pcm_pb", prefix_len + 1) ||
			!strncmp(prefix_name, "pcm_cap", prefix_len + 1))
			get_pcm_hw_elems(child_obj, prefix_name, params->pcm_params[index]);
		else if (!strncmp(prefix_name, "pcm_multi_cap", prefix_len + 1))
			get_pcm_hw_multi_elems(child_obj, prefix_name, params->pcm_multi_params[index], i, index);
		else if (!strncmp(prefix_name, "pcm_multi_card", prefix_len + 1))
			get_pcm_hw_multi_card_elems(child_obj, prefix_name, params->multi_card_params[index], i, index);

	}

	return 0;
}

static void as_init_hw_config_params(struct as_hw_config_params *params, const char *prefix, uint32_t prefix_len, int index)
{
	if ((prefix_len == strlen("pcm")) && !strncmp(prefix, "pcm", prefix_len + 1) ||
		(prefix_len == strlen("pcm_i2s0")) && !strncmp(prefix, "pcm_i2s0", prefix_len + 1) ||
		(prefix_len == strlen("pcm_uac")) && !strncmp(prefix, "pcm_uac", prefix_len + 1)) {
		if (!index) {
			params->pcm_params[index]->rate = AHW_DEFAULT_PB_RATE;
			params->pcm_params[index]->channels = AHW_DEFAULT_PB_CHANNELS;
			params->pcm_params[index]->bits = 16;
			params->pcm_params[index]->period_frames = AHW_DEFAULT_PB_PERIOD_SIZE;
			params->pcm_params[index]->periods = AHW_DEFAULT_PB_PERIODS;
			params->pcm_params[index]->card_num = AHW_DEFAULT_CARD_NUM;
			strncpy(params->pcm_params[index]->card_name, AHW_DEFAULT_CARD_NAME,
				sizeof(params->pcm_params[index]->card_name));
		} else {
			params->pcm_params[index]->rate = AHW_DEFAULT_CAP_RATE;
			params->pcm_params[index]->channels = AHW_DEFAULT_CAP_CHANNELS;
			params->pcm_params[index]->bits = 16;
			params->pcm_params[index]->period_frames = AHW_DEFAULT_CAP_PERIOD_SIZE;
			params->pcm_params[index]->periods = AHW_DEFAULT_CAP_PERIODS;
			params->pcm_params[index]->card_num = AHW_DEFAULT_CARD_NUM;
			strncpy(params->pcm_params[index]->card_name, AHW_DEFAULT_CARD_NAME,
				sizeof(params->pcm_params[index]->card_name));
		}
	}
	else if ((prefix_len == strlen("pcm_multihw")) &&
		!strncmp(prefix, "pcm_multihw", prefix_len + 1) && index < 0) {
		params->pcm_multihw_params->rate = AHW_MULTI_CAP_RATE;
		params->pcm_multihw_params->channels = AHW_MULTI_CAP_CHANNELS;
		params->pcm_multihw_params->bits = 16;
		params->pcm_multihw_params->period_frames = AHW_MULTI_CAP_PERIOD_SIZE;
		params->pcm_multihw_params->periods = AHW_MULTI_CAP_PERIODS;
	}
	else if ((prefix_len == strlen("pcm_multi")) && !strncmp(prefix, "pcm_multi", prefix_len + 1)) {
		if (index == 0) {
			params->pcm_multi_params[index]->rate = AHW_MULTI0_CAP_RATE;
			params->pcm_multi_params[index]->channels = AHW_MULTI0_CAP_CHANNELS;
			params->pcm_multi_params[index]->bits = 16;
			params->pcm_multi_params[index]->period_frames = AHW_MULTI0_CAP_PERIOD_SIZE;
			params->pcm_multi_params[index]->periods = AHW_MULTI0_CAP_PERIODS;
		} else if (index == 1) {
			params->pcm_multi_params[index]->rate = AHW_MULTI1_CAP_RATE;
			params->pcm_multi_params[index]->channels = AHW_MULTI1_CAP_CHANNELS;
			params->pcm_multi_params[index]->bits = 16;
			params->pcm_multi_params[index]->period_frames = AHW_MULTI1_CAP_PERIOD_SIZE;
			params->pcm_multi_params[index]->periods = AHW_MULTI1_CAP_PERIODS;
		}
	}
	else if ((prefix_len == strlen("pcm_multi_card")) &&
			!strncmp(prefix, "pcm_multi_card", prefix_len + 1)) {
		if (index == 0) {
			strncpy(params->multi_card_params[index]->card_name, AHW_MULTI0_CARD_NAME,
				sizeof(params->multi_card_params[index]->card_name));
			params->multi_card_params[index]->card_num = AHW_MULTI0_CARD_NUM;
			params->multi_card_params[index]->channels = AHW_MULTI0_CARD_CHANNELS;
			params->multi_card_params[index]->read_through = AHW_MULTI0_CAP_READ_THROUGH;
			params->multi_card_params[index]->record_softvol = AHW_MULTI0_CAP_REC_SOFTVOL;
			params->multi_card_params[index]->record_value = AHW_MULTI0_CAP_REC_SOFTVALUE;
			memset(params->multi_card_params[index]->chmap, -1 ,ARRAY_SIZE(params->multi_card_params[index]->chmap));
		} else if (index == 1) {
			strncpy(params->multi_card_params[index]->card_name, AHW_MULTI1_CARD_NAME,
				sizeof(params->multi_card_params[index]->card_name));
			params->multi_card_params[index]->card_num = AHW_MULTI1_CARD_NUM;
			params->multi_card_params[index]->channels = AHW_MULTI1_CARD_CHANNELS;
			params->multi_card_params[index]->read_through = AHW_MULTI1_CAP_READ_THROUGH;
			params->multi_card_params[index]->record_softvol = AHW_MULTI1_CAP_REC_SOFTVOL;
			params->multi_card_params[index]->record_value = AHW_MULTI1_CAP_REC_SOFTVALUE;
			memset(params->multi_card_params[index]->chmap, -1 ,ARRAY_SIZE(params->multi_card_params[index]->chmap));
		}
	}
	else if ((prefix_len == strlen("multi_card_channel_map")) &&
		!strncmp(prefix, "multi_card_channel_map", prefix_len + 1) && index < 0) {
		memset(params->multi_card_chmap->chmap, -1 ,ARRAY_SIZE(params->multi_card_chmap->chmap));
	}

	return;
}

void *as_hw_params_init(const char *prefix, uint32_t prefix_len,
		struct as_hw_config_params *params, int index)
{
	char key_name[32];
	char prefix_name[32];
	enum hw_config_type hw_type = hw_config_type_null;

	struct json_object *pobj = (struct json_object *)params->root_params;
	struct json_object *key_obj = NULL;
	enum json_type obj_type = json_type_null;

	struct ahw_params *ahw_params = NULL;
	struct ahw_multi_card_params *mc_params = NULL;
	struct ahw_multi_card_chmap *mc_chmap = NULL;

	if (pobj == NULL) {
		_err("please open root params first");
		return NULL;
	}

	if ((prefix_len == strlen("pcm")) && !strncmp(prefix, "pcm", prefix_len + 1) ||
		(prefix_len == strlen("pcm_i2s0")) && !strncmp(prefix, "pcm_i2s0", prefix_len + 1) ||
		(prefix_len == strlen("pcm_uac")) && !strncmp(prefix, "pcm_uac", prefix_len + 1)) {

		if (index < 0) {
			_err("index %d is invaild", index);
			return NULL;
		}

		hw_type = hw_config_type_pcm;

		if (params->pcm_params[index] == NULL) {
			params->pcm_params[index] = as_alloc(sizeof(struct ahw_params));
			if (!params->pcm_params[index]) {
				_err("no memory");
				return NULL;
			}
		}
		ahw_params = params->pcm_params[index];

		as_init_hw_config_params(params, prefix, prefix_len, index);

		if (!index)
			snprintf(prefix_name, sizeof(prefix_name), "%s_pb", "pcm");
		else
			snprintf(prefix_name, sizeof(prefix_name), "%s_cap", "pcm");

	}
	else if ((prefix_len == strlen("pcm_multihw")) && !strncmp(prefix, "pcm_multihw", prefix_len + 1)) {

		if (index >= 0) {
			_err("index %d is invaild", index);
			return NULL;
		}
		hw_type = hw_config_type_pcm;
		if (params->pcm_multihw_params == NULL) {
			params->pcm_multihw_params = as_alloc(sizeof(struct ahw_params));
			if (!params->pcm_multihw_params) {
				_err("no memory");
				return NULL;
			}
		}
		ahw_params = params->pcm_multihw_params;

		as_init_hw_config_params(params, prefix, prefix_len, index);

		snprintf(prefix_name, sizeof(prefix_name), "%s_cap", prefix);
	}
	else if ((prefix_len == strlen("pcm_multi")) && !strncmp(prefix, "pcm_multi", prefix_len + 1)) {

		if (index < 0) {
			_err("index %d is invaild", index);
			return NULL;
		}

		hw_type = hw_config_type_pcm;
		if (params->pcm_multi_params[index] == NULL) {
			params->pcm_multi_params[index] = as_alloc(sizeof(struct ahw_params));
			if (!params->pcm_multi_params[index]) {
				_err("no memory");
				return NULL;
			}
		}
		ahw_params = params->pcm_multi_params[index];

		as_init_hw_config_params(params, prefix, prefix_len, index);

		snprintf(prefix_name, sizeof(prefix_name), "%s_cap", prefix);
	}
	else if ((prefix_len == strlen("pcm_multi_card")) && !strncmp(prefix, "pcm_multi_card", prefix_len + 1)) {
		if (index < 0) {
			_err("index %d is invaild", index);
			return NULL;
		}

		hw_type = hw_config_type_multi_card;
		if (params->multi_card_params[index] == NULL) {
			params->multi_card_params[index] = as_alloc(sizeof(struct ahw_multi_card_params));
			if (!params->multi_card_params[index]) {
				_err("no memory");
				return NULL;
			}
		}
		mc_params = params->multi_card_params[index];

		as_init_hw_config_params(params, prefix, prefix_len, index);

		strncpy(prefix_name, prefix, sizeof(prefix_name));
	}
	else if ((prefix_len == strlen("multi_card_channel_map")) && !strncmp(prefix, "multi_card_channel_map", prefix_len + 1)) {
		if (index >= 0) {
			_err("index %d is invaild", index);
			return NULL;
		}

		hw_type = hw_config_type_multi_channel_map;
		if (params->multi_card_chmap == NULL) {
			params->multi_card_chmap = as_alloc(sizeof(struct ahw_multi_card_chmap));
			if (!params->multi_card_chmap) {
				_err("no memory");
				return NULL;
			}
		}
		mc_chmap = params->multi_card_chmap;
		as_init_hw_config_params(params, prefix, prefix_len, index);
	}
	else {
		_err("prefix_name %s is invalid", prefix);
		return NULL;
	}

	snprintf(key_name, sizeof(key_name), "audio_hw_%s", prefix);
	key_obj = json_object_object_get(pobj, key_name);
	if (!key_obj) {
		_err("get key %s failed", key_name);
		goto err_out;
	}

	/* _debug("key:%s val:%s\n",key_name, json_object_to_json_string(key_obj)); */

	obj_type = json_object_get_type(key_obj);
	switch(obj_type)
	{
		case json_type_object:

			switch(hw_type)
			{
				case hw_config_type_pcm:
					get_pcm_hw_multi_elems(key_obj, prefix_name, params->pcm_multihw_params, index, index);
				break;
				default:
					_info("unsupported hw_type:%d\n", hw_type);
				goto err_out;
			}
			break;

		case json_type_array:
			switch(hw_type)
			{
				case hw_config_type_pcm:
				case hw_config_type_multi_card:
					get_hw_array_val(key_obj, prefix_name, strlen(prefix_name), params, index);
					break;
				case hw_config_type_multi_channel_map:
					get_hw_elem_array_val_int(key_obj, NULL, mc_chmap->chmap, &mc_chmap->chmap_vaild_cnt);
					break;
				default:
					_info("unsupported hw_type:%d\n", hw_type);
				goto err_out;
			}
			break;

		default:
			_info("unsupported obj_type:%d\n", obj_type);
		goto err_out;
	}

	_debug("%s params:", key_name);
	if (ahw_params) {
		_debug("rate:%d", ahw_params->rate);
		_debug("channels:%d", ahw_params->channels);
		_debug("bits:%d", ahw_params->bits);
		_debug("period_size:%d", ahw_params->period_frames);
		_debug("periods:%d", ahw_params->periods);
		_debug("card_name:%s", ahw_params->card_name);
	} else if (mc_params) {
		_debug("card_name:%s", mc_params->card_name);
		_debug("card_num:%d", mc_params->card_num);
		_debug("channels:%d", mc_params->channels);
		_debug("read_through:%d", mc_params->read_through);
		_debug("record_softvol:%d", mc_params->record_softvol);
		_debug("record_value:%d", mc_params->record_value);
		_debug("chmap:%d %d", mc_params->chmap[0], mc_params->chmap[1]);
	} else if (mc_chmap) {
		_debug("chmap:%d %d", mc_chmap->chmap[0], mc_chmap->chmap[1]);
	}

	switch(hw_type)
	{
		case hw_config_type_pcm:
		{
			return ahw_params;
		}
		case hw_config_type_multi_card:
			return mc_params;

		case hw_config_type_multi_channel_map:
			return mc_chmap;

		default:
			_info("unsupported hw_type:%d\n", hw_type);
		goto err_out;
	}

err_out:
	return NULL;
}

int as_hw_params_open(struct as_hw_config_params *params)
{
	struct json_object *pobj = NULL;

	pobj = json_object_from_file(g_json_path);
	if (!pobj) {
		_err("open json file %s failed", g_json_path);
		return -1;
	}

	params->root_params = pobj;

	return 0;
}

void as_hw_params_close(struct as_hw_config_params *params)
{
	struct json_object *pobj = (struct json_object *)params->root_params;

	if (pobj) {
		json_object_put(pobj);
		pobj = NULL;
	}

	params->root_params = NULL;

}

