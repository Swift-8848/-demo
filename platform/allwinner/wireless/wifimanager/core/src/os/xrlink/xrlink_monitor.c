/*
 * Copyright (C) 2022 XRADIO TECHNOLOGY CO., LTD. All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions
 *  are met:
 *    1. Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *    2. Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the
 *       distribution.
 *    3. Neither the name of XRADIO TECHNOLOGY CO., LTD. nor the names of
 *       its contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 *  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 *  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 *  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 *  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */


#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ifaddrs.h>
#include <log_core.h>
#include <os_net_sync_notify.h>
#include <xr_proto.h>
#include <wifimg.h>
#include <xrlink_common.h>
#include <os_net_thread.h>
#include <api_action.h>
#include <wifimg_glue.h>
#include <wmg_monitor.h>
#include <wifi_log.h>

typedef struct {
	snfy_handle_t *monitor_status_snfy_handle;
	wmg_bool_t monitor_event_snfy_await_valid;
	wifi_monitor_state_t state;
	wifi_monitor_data_t frame;
	snfy_handle_t *dev_event_snfy_handle;
	wmg_bool_t dev_event_snfy_await_valid;
	wifi_vend_cb_t vend_cb;
} xrlink_monitor_private_data_t;

static wmg_monitor_inf_object_t monitor_inf_object;
static xrlink_monitor_private_data_t xrlink_monitor_private_data;

typedef void(*monitor_data_frame_cb_t)(wifi_monitor_data_t *frame);

static void data_frame_notify_to_monitor_dev(wifi_monitor_data_t *frame)
{
	if (monitor_inf_object.monitor_data_frame_cb) {
		monitor_inf_object.monitor_data_frame_cb(frame);
	}
}

static os_net_status_t xrlink_monitor_send_cmd(uint32_t len, cfg_host_op_t type, void *param, int dev_event_flag, int monitor_event_flag)
{
	if(dev_event_flag) {
		((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_await_valid = true;
	}
	if(monitor_event_flag) {
		((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_event_snfy_await_valid = true;
	}
	return xrlink_send_cmd(len, type, param);
}

static void monitor_event_notify(wifi_monitor_state_t state)
{
	if(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_event_snfy_await_valid) {
		WMG_DEBUG("** monitor: monitor event effective monitoring time period, generating snfy **\n");
		((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->state = state;
		snfy_ready(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_status_snfy_handle,
			&(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->state));
	}
}

static wifi_monitor_state_t get_monitor_status(void)
{
	wifi_monitor_state_t *monitor_state = NULL;
	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_event_snfy_await_valid = true;
	monitor_state = snfy_await(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_status_snfy_handle,
		WAIT_DEV_NORMOL_TO_MS);
	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_event_snfy_await_valid = false;
	if(monitor_state != NULL) {
		return *monitor_state;
	} else {
		return WIFI_MONITOR_UNKNOWN;
	}
}

static void dev_event_notify(char *data)
{
	if(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_await_valid) {
		WMG_DEBUG("** monitor: monitor event effective monitoring time period, generating snfy **\n");
		snfy_ready(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle, data);
	}
}

static void *get_dev_event(uint16_t *type)
{
	char *data = NULL;
	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_await_valid = true;
	data = snfy_await(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle,
		WAIT_DEV_NORMOL_TO_MS);
	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_await_valid = false;
	if(data != NULL) {
		xr_cfg_payload_t *payload = (xr_cfg_payload_t*) data;
		*type = payload->type;
		return payload->param;
	}
	return data;
}

static int xr_wifi_monitor_cb(char *data,uint32_t len)
{
	xr_cfg_payload_t *payload = (xr_cfg_payload_t*) data;
	xr_wifi_monitor_state_t *monitor_state;
	xr_wifi_monitor_data_t *xr_frame = NULL;
	xr_wifi_raw_data_t *raw_data;

	if(payload->type != XR_WIFI_DEV_MONITOR_DATA) {
		WMG_DEBUG("monitor: payload type:%d\n",payload->type);
	}
	if(payload->type == XR_WIFI_DEV_MONITOR_STATE) {
		monitor_state = (xr_wifi_monitor_state_t *)payload->param;
		WMG_DEBUG("wifi monitor state:%d\n", monitor_state->state);
		switch(monitor_state->state) {
			case XR_WIFI_MONITOR_ON:
				monitor_event_notify(WIFI_MONITOR_ENABLE);
				break;
			case XR_WIFI_MONITOR_OFF:
				monitor_event_notify(WIFI_MONITOR_DISABLE);
				break;
			default:
				monitor_event_notify(WIFI_MONITOR_UNKNOWN);
				break;
		}
	} else if(payload->type == XR_WIFI_DEV_MONITOR_DATA) {
		xr_frame = (xr_wifi_monitor_data_t *)payload->param;
		monitor_inf_object.monitor_data_count++;
		if((monitor_inf_object.monitor_data_count  % monitor_inf_object.printf_frame) == 1) {
			WMG_INFO("get wifi monitor %d frame data\n", monitor_inf_object.monitor_data_count);
		}
		((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->frame.len = xr_frame->len;
		((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->frame.data = xr_frame->data;
		((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->frame.channel = monitor_inf_object.monitor_channel;
		data_frame_notify_to_monitor_dev(&((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->frame);
	} else if(payload->type == XR_WIFI_DEV_IND_RAW_DATA) {
		raw_data = (xr_wifi_raw_data_t *) payload->param;
		if(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->vend_cb) {
			((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->vend_cb(raw_data->data, raw_data->len);
		}
	} else {
		dev_event_notify(data);
	}
	return WMG_STATUS_SUCCESS;
}

static wmg_status_t glue_monitor_inf_init(monitor_data_frame_cb_t monitor_data_frame_cb)
{
	wmg_status_t status = WMG_STATUS_SUCCESS;

	monitor_inf_object.monitor_data_frame_cb = monitor_data_frame_cb;

	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle = snfy_new();
	if(!(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle)) {
		WMG_ERROR("dev event snfy_new failed\n");
		return WMG_STATUS_FAIL;
	}

	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_status_snfy_handle = snfy_new();
	if(!(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_status_snfy_handle)) {
		snfy_free(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle);
		WMG_ERROR("dev status snfy_new failed\n");
		return WMG_STATUS_FAIL;
	}

	xr_wifi_init(xr_wifi_monitor_cb, WIFI_MONITOR);

	return status;
}

static wmg_status_t glue_monitor_inf_deinit(void)
{
	wmg_status_t status = WMG_STATUS_SUCCESS;

	xr_wifi_deinit();

	if(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle) {
		snfy_free(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->dev_event_snfy_handle);
	}
	if(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_status_snfy_handle) {
		snfy_free(((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->monitor_status_snfy_handle);
	}

	return WMG_STATUS_SUCCESS;
}

static wmg_status_t glue_monitor_inf_enable()
{
	if(xr_wifi_on(WIFI_MONITOR) == OS_NET_STATUS_OK) {
		return WMG_STATUS_SUCCESS;
	}

	return WMG_STATUS_FAIL;
}

static wmg_status_t glue_monitor_inf_disable()
{
	if(xr_wifi_off(WIFI_MONITOR) == OS_NET_STATUS_OK) {
		monitor_inf_object.monitor_channel = 255;
		monitor_inf_object.printf_frame = 500;
		monitor_inf_object.monitor_data_count = 0;
		return WMG_STATUS_SUCCESS;
	}

	return WMG_STATUS_FAIL;
}

static wmg_status_t glue_monitor_enable(wifi_monitor_config_t *monitor_config)
{
	wmg_status_t status = WMG_STATUS_FAIL;
	wifi_monitor_state_t monitor_state;
	xr_wifi_monitor_enable_t mon_arg;

	mon_arg.channel = monitor_config->channel;
	if(!xrlink_monitor_send_cmd(sizeof(xr_wifi_monitor_enable_t), XR_WIFI_HOST_MONITOR_ENABLE, &mon_arg, 0, 1)) {
		monitor_state = get_monitor_status();
		if(monitor_state == WIFI_MONITOR_ENABLE) {
			monitor_inf_object.monitor_channel = monitor_config->channel;
			if(monitor_config->printf_frame != 0) {
				monitor_inf_object.printf_frame = monitor_config->printf_frame;
			}
			status = WMG_STATUS_SUCCESS;
			WMG_DEBUG("xrlink monitor enable success\n");
		} else {
			status = WMG_STATUS_FAIL;
		}
	} else {
		WMG_ERROR("xrlink: monitor send enable cmd fail\n");
	}

	return status;
}

static wmg_status_t glue_monitor_disable()
{
	wmg_status_t status = WMG_STATUS_FAIL;
	wifi_monitor_state_t monitor_state;

	if(!xrlink_monitor_send_cmd(0, XR_WIFI_HOST_MONITOR_DISABLE, NULL, 0, 1)) {
		monitor_state = get_monitor_status();
		if(monitor_state == WIFI_MONITOR_DISABLE) {
			status = WMG_STATUS_SUCCESS;
			monitor_inf_object.monitor_channel = 255;
			monitor_inf_object.printf_frame = 500;
			monitor_inf_object.monitor_data_count = 0,
			WMG_DEBUG("xrlink monitor disable success\n");
		} else {
			status = WMG_STATUS_FAIL;
		}
	} else {
		WMG_ERROR("xrlink: monitor send disable cmd fail\n");
	}

	return status;
}

static wmg_status_t glue_monitor_set_channel(uint8_t channel)
{
	wmg_status_t status = WMG_STATUS_UNHANDLED;
	WMG_INFO("xrlink: dynamically setting channels is not supported");
	return status;
}

static int glue_monitor_vendor_send_data(uint8_t *data, uint32_t len)
{
	wmg_status_t status = WMG_STATUS_UNHANDLED;
	xr_wifi_raw_data_t *raw = (xr_wifi_raw_data_t *)malloc(sizeof(xr_wifi_raw_data_t) + len);
	if(NULL == raw) {
		status = WMG_STATUS_NOMEM;
		return status;
	}

	raw->len = len;

	memcpy(raw->data, data, len);

	status = xrlink_monitor_send_cmd(sizeof(xr_wifi_raw_data_t) + len, XR_WIFI_HOST_SEND_RAW, raw, 0, 0);

	free(raw);
	return status;
}

static int glue_monitor_vendor_register_rx_cb(wifi_vend_cb_t vend_cb)
{
	wmg_status_t status = WMG_STATUS_UNHANDLED;
	((xrlink_monitor_private_data_t *)monitor_inf_object.monitor_private_data)->vend_cb = vend_cb;
	if(vend_cb) {
		status = WMG_STATUS_SUCCESS;
	} else {
		status = WMG_STATUS_INVALID;
	}
	return status;
}

static wmg_status_t glue_platform_extension(int cmd, void* cmd_para,int *erro_code)
{
	switch (cmd) {
		case MONITOR_CMD_ENABLE:
			return glue_monitor_enable((wifi_monitor_config_t *)cmd_para);
		case MONITOR_CMD_DISABLE:
			return glue_monitor_disable();
		case MONITOR_CMD_SET_CHANNL:
			return glue_monitor_set_channel(*(uint8_t *)cmd_para);
		case MONITOR_CMD_VENDOR_SEND_DATA:
			{
				vendor_send_data_para_t *vendor_send_data_para = (vendor_send_data_para_t *)cmd_para;
				return glue_monitor_vendor_send_data(vendor_send_data_para->data, vendor_send_data_para->len);
			}
		case MONITOR_CMD_VENDOR_REGISTER_RX_CB:
				return glue_monitor_vendor_register_rx_cb((wifi_vend_cb_t)cmd_para);
		default:
		return WMG_STATUS_FAIL;
	}
	return WMG_STATUS_FAIL;
}

static xrlink_monitor_private_data_t xrlink_monitor_private_data = {
	.monitor_status_snfy_handle = NULL,
	.monitor_event_snfy_await_valid = false,
	.dev_event_snfy_handle = NULL,
	.dev_event_snfy_await_valid = false,
	.vend_cb = NULL,
};

static wmg_monitor_inf_object_t monitor_inf_object = {
	.monitor_init_flag = WMG_FALSE,
	.monitor_enable = WMG_FALSE,
	.monitor_state = NULL,
	.monitor_data_frame_cb = NULL,
	.monitor_channel = 255,
	.printf_frame = 500,
	.monitor_data_count = 0,
	.monitor_private_data = &xrlink_monitor_private_data,

	.monitor_inf_init = glue_monitor_inf_init,
	.monitor_inf_deinit = glue_monitor_inf_deinit,
	.monitor_inf_enable = glue_monitor_inf_enable,
	.monitor_inf_disable = glue_monitor_inf_disable,
	.monitor_platform_extension = glue_platform_extension,
};

wmg_monitor_inf_object_t* monitor_xrlink_inf_object_register(void)
{
	return &monitor_inf_object;
}
