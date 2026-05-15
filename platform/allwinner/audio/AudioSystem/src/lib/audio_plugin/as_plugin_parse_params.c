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

#define TAG	"AS-PLUGIN-PARSE"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "audio_plugin/audio_plugin.h"
#include "AudioBase.h"
#include "local_audio_plugin.h"

#include "AudioSystem.h"
#include <json-c/json.h>

static char g_json_path[32] = "/etc/as_config.json";

/* supported object types */
typedef enum plugin_config_type
{
	plugin_config_type_null,
	plugin_config_type_stream,
	plugin_config_type_mixer,
	plugin_config_type_int,
	hw_config_type_max
} plugin_config_type;

struct as_plugin_config_params g_as_plugin_config_params;

static int get_plugin_elem_val(struct json_object *child_obj, const char *val_name, void *val)
{
	struct json_object *obj = NULL;
	enum json_type obj_type;
	int i, ret = 0;
	int32_t tmp;

	if (val_name)
		obj = json_object_object_get(child_obj, val_name);
	else
		obj = child_obj;

	if (!obj) {
		_debug("unknowed obj:%s", val_name);
		ret = -1;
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
			strncpy((char *)val, json_object_get_string(obj), MIXER_CONTROL_NAME_MAX);
		break;

		default:
			_info("unsupported type:%d\n", obj_type);
		break;
	}

out:
	return ret;
}

static int get_plugin_mixer_cap_control_elems(struct json_object *child_obj,
		struct aplugin_mixer_control_params *mixer_control_params, int index ,int card_index)
{
	char value_name[64];
	int ret = 0;

	snprintf(value_name, sizeof(value_name), "capture_control_%d_name_card_%d", index, card_index);
	ret = get_plugin_elem_val(child_obj, value_name, mixer_control_params->capture_control_name[index]);
	if (ret != 0) {
		goto out;
	}

	snprintf(value_name, sizeof(value_name), "capture_control_%d_value_card_%d", index, card_index);
	ret = get_plugin_elem_val(child_obj, value_name, &mixer_control_params->cap_control_val[index]);
	if (ret == 0)
		mixer_control_params->cap_control_num++;

out:
	return 0;

}

static int get_plugin_mixer_pb_control_elems(struct json_object *child_obj,
		struct aplugin_mixer_control_params *mixer_control_params, int index ,int card_index)
{
	char value_name[64];
	int ret = 0;

	snprintf(value_name, sizeof(value_name), "playback_control_%d_name_card_%d", index, card_index);
	ret = get_plugin_elem_val(child_obj, value_name, mixer_control_params->playback_control_name[index]);
	if (ret != 0) {
		goto out;
	}

	snprintf(value_name, sizeof(value_name), "playback_control_%d_value_card_%d", index, card_index);
	ret = get_plugin_elem_val(child_obj, value_name, &mixer_control_params->pb_control_val[index]);
	if (ret == 0)
		mixer_control_params->pb_control_num++;

out:
	return 0;

}

static int get_plugin_softvol_elems(struct json_object *child_obj, struct aplugin_softvol_params *softvol_params, int index)
{
	char value_name[32];
	int ret1 = -1, ret2 = -1;

	if (index > SVP_STEP_MAX - 1) {
		_err("index:%d is large than MAX %d", index, SVP_STEP_MAX - 1);
		return -1;
	}

	snprintf(value_name, sizeof(value_name), "index_%d", index);
	ret1 = get_plugin_elem_val(child_obj, value_name, &softvol_params->softvol_point_params[index].index);
	if (ret1 != 0) {
		_info("get_plugin_elem_val %s failed %d", value_name, ret1);
	}

	snprintf(value_name, sizeof(value_name), "dB_%d", index);
	ret2 = get_plugin_elem_val(child_obj, value_name, &softvol_params->softvol_point_params[index].dB);
	if (ret2 != 0) {
		_info("get_plugin_elem_val %s failed %d", value_name, ret2);
	}

	if (ret1 == 0 && ret2 == 0)
		softvol_params->stream_num++;

	return 0;
}

static int get_plugin_array_val(struct json_object *key_obj, const char *prefix_name,
					struct as_plugin_config_params *params, int index)
{
	struct json_object *child_obj = NULL;
	int i = 0;
	int ret = 0;

	for(i = 0; i < json_object_array_length(key_obj); i++) {
		child_obj = json_object_array_get_idx(key_obj, i);
		if (child_obj == NULL) {
			_err("get child_obj %s failed", prefix_name);
			continue;
		}
		if (strstr(prefix_name, "softvol_stream")) {
			ret = get_plugin_softvol_elems(child_obj, params->softvol_params, i);
			if (ret != 0) {
				_err("get_plugin_softvol_elems failed");
				goto out;
			}
		}
		else if (strstr(prefix_name, "mixer_control_path_pb")) {
			ret = get_plugin_mixer_pb_control_elems(child_obj, params->mixer_control_params, i, index);
			if (ret != 0) {
				_err("get_plugin_mixer_pb_control_elems failed");
				goto out;
			}
		}
		else if (strstr(prefix_name, "mixer_control_path_cap")) {
			ret = get_plugin_mixer_cap_control_elems(child_obj, params->mixer_control_params, i, index);
			if (ret != 0) {
				_err("get_plugin_mixer_cap_control_elems failed");
				goto out;
			}
		}
	}

out:
	return ret;
}


void *as_plugin_params_init(const char *prefix, struct as_plugin_config_params *params, int index)
{
	int i = 0;
	char key_name[64];
	enum plugin_config_type plugin_type = plugin_config_type_null;

	struct json_object *pobj = (struct json_object *)params->root_params;
	struct json_object *key_obj = NULL;
	enum json_type obj_type = json_type_null;

	struct aplugin_softvol_params *softvol_params = NULL;
	struct aplugin_mixer_control_params *mixer_ctl_params = NULL;
	int32_t *int_tmp = NULL;

	if (pobj == NULL) {
		_err("please open root params first");
		return NULL;
	}

	if (strstr(prefix, "stream")) {

		if (index >= 0) {
			_err("index %d is invaild", index);
			return NULL;
		}

		plugin_type = plugin_config_type_stream;

		if (params->softvol_params == NULL) {
			params->softvol_params = as_alloc(sizeof(struct aplugin_softvol_params));
			if (!params->softvol_params) {
				_err("no memory");
				return NULL;
			}
		}
		softvol_params = params->softvol_params;

		memset(softvol_params, 0 , sizeof(struct aplugin_softvol_params));

		snprintf(key_name, sizeof(key_name), "softvol_%s", prefix);

	}
	else if (strstr(prefix, "path")) {

		if (index < 0 || index > MIXER_CONTROL_CARD_NUM_MAX - 1) {
			_err("index %d is invaild", index);
			return NULL;
		}

		plugin_type = plugin_config_type_mixer;
		if (params->mixer_control_params == NULL) {
			params->mixer_control_params = as_alloc(sizeof(struct aplugin_mixer_control_params));
			if (!params->mixer_control_params) {
				_err("no memory");
				return NULL;
			}
		}
		mixer_ctl_params = params->mixer_control_params;

		memset(mixer_ctl_params, 0 , sizeof(struct aplugin_mixer_control_params));

		snprintf(key_name, sizeof(key_name), "mixer_control_%s_card%d", prefix, index);
	}
	else if (strstr(prefix, "card_num")) {
		if (index >= 0) {
			_err("index %d is invaild", index);
			return NULL;
		}

		plugin_type = plugin_config_type_int;

		int_tmp = &params->mixer_ctl_card_num;

		snprintf(key_name, sizeof(key_name), "mixer_control_%s", prefix);
	}
	else {
		_info("prefix_name %s is invalid", prefix);
		return NULL;
	}

	key_obj = json_object_object_get(pobj, key_name);
	if (!key_obj) {
		_debug("get key %s failed", key_name);
		goto err_out;
	}

	/* _debug("key:%s val:%s\n",key_name, json_object_to_json_string(key_obj)); */

	obj_type = json_object_get_type(key_obj);
	switch(obj_type)
	{
		case json_type_int:
			switch(plugin_type)
			{
				case plugin_config_type_int:
					get_plugin_elem_val(key_obj, NULL, int_tmp);
				break;
				default:
					_info("unsupported plugin_type:%d\n", plugin_type);
				goto err_out;
			}
		break;

		case json_type_array:
			switch(plugin_type)
			{
				case plugin_config_type_stream:
				case plugin_config_type_mixer:
					get_plugin_array_val(key_obj, key_name, params, index);
					break;
				default:
					_info("unsupported plugin_type:%d\n", plugin_type);
				goto err_out;
			}
		break;

		default:
			_info("unsupported obj_type:%d\n", obj_type);
		goto err_out;
	}

	_debug("%s params:", key_name);
	if (softvol_params) {
		_debug("stream_num:%d", softvol_params->stream_num);
		for (i = 0; i < softvol_params->stream_num; i++) {
			_debug("index:%u db:%d", softvol_params->softvol_point_params[i].index,
				softvol_params->softvol_point_params[i].dB);
		}
	} else if (mixer_ctl_params) {
		for (i = 0; i < mixer_ctl_params->pb_control_num; i++) {
			_debug("pb_control_name:%s val %d", mixer_ctl_params->playback_control_name[i], mixer_ctl_params->pb_control_val[i]);
		}
		for (i = 0; i < mixer_ctl_params->cap_control_num; i++) {
			_debug("cap_control_name:%s val %d", mixer_ctl_params->capture_control_name[i], mixer_ctl_params->cap_control_val[i]);
		}
	} else if (int_tmp)
		_debug("int tmp:%d", *int_tmp);

	switch(plugin_type)
	{
		case plugin_config_type_stream:
			return softvol_params;

		case plugin_config_type_mixer:
			return mixer_ctl_params;

		case plugin_config_type_int:
			return int_tmp;

		default:
			_info("unsupported plugin_type:%d\n", plugin_type);
		goto err_out;
	}

err_out:

	return NULL;
}

int as_plugin_params_open(struct as_plugin_config_params *params)
{
	struct json_object *pobj = NULL;

	pobj = json_object_from_file(g_json_path);
	if (!pobj) {
		_err("failed: json_object_from_file(%s) returned: %s\n", g_json_path,
		       json_util_get_last_err());
		return -1;
	}

	params->root_params = pobj;

	return 0;
}

void as_plugin_params_close(struct as_plugin_config_params *params)
{
	struct json_object *pobj = (struct json_object *)params->root_params;

	if (pobj) {
		json_object_put(pobj);
		pobj = NULL;
	}

	params->root_params = NULL;

}


