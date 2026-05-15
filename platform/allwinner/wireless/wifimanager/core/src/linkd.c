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
#include <wifimg.h>
#include <wifi_log.h>
#include <linkd.h>
#include <wmg_common.h>
#ifdef OS_NET_FREERTOS_OS
#include <os_net_thread.h>
#else
#include <signal.h>
#endif

static wmg_linkd_object_t wmg_linkd_object;

typedef struct {
	proto_main_loop main_loop;
	char name[10];
}main_loop_function_t;

/*
 * we need thread_num to synchronize thread data
 * 1.There may be multiple threads calling the callback function at the same time.
 * 2.Only the data of the current valid thread is necessary
 * 3.The data of non-current threads is invalid, but there is a situation where non-current threads call back this function
 * 4.thread_num is used to determine whether the current thread can modify the data and then pass it to the upper layer.
 */
static void linkd_mode_result_cb(wifi_linkd_result_t *linkd_result, pthread_t thread_num)
{
	int ssid_len, psk_len;

	if(thread_num == wmg_linkd_object.thread) {
		if(linkd_result == NULL){
			WMG_ERROR("get ssid and psk fail\n");
			wmg_linkd_object.result_state = WMG_LINKD_RESULT_FAIL;
			return;
		}

		ssid_len = strlen(linkd_result->ssid);
		psk_len = strlen(linkd_result->psk);
		if(((ssid_len < 0) || (ssid_len > SSID_MAX_LEN)) || ((psk_len < 0) || (psk_len > SSID_MAX_LEN))) {
			WMG_ERROR("get ssid and psk size larger than buff size\n");
			wmg_linkd_object.result_state = WMG_LINKD_RESULT_FAIL;
		} else {
			memset(wmg_linkd_object.ssid_result, '\0', sizeof(wmg_linkd_object.ssid_result));
			memset(wmg_linkd_object.psk_result, '\0', sizeof(wmg_linkd_object.psk_result));
			memcpy(wmg_linkd_object.ssid_result, linkd_result->ssid, ssid_len);
			memcpy(wmg_linkd_object.psk_result, linkd_result->psk, psk_len);
			wmg_linkd_object.result_state = WMG_LINKD_RESULT_SUCCESS;
			WMG_INFO("get ssid(%s) and psk(%s) success(%lu)\n", wmg_linkd_object.ssid_result,
					wmg_linkd_object.psk_result, thread_num);
		}
	} else {
		WMG_WARNG("thread(%lu) is diffrent now_thread, do not strcpy ssid and psk\n", thread_num,
				wmg_linkd_object.thread);
	}
}

void *__attribute__((weak)) _ble_mode_main_loop(void *arg)
{
	WMG_WARNG("wk: unspport ble config net\n");
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	main_loop_para->result_cb(NULL, 0);
	return NULL;
}

void *__attribute__((weak)) _ble_mode_ack(void *arg)
{
	WMG_WARNG("wk: unspport ble ack\n");
	return NULL;
}

void *__attribute__((weak)) _jl6328_mode_main_loop(void *arg)
{
	WMG_WARNG("wk: unspport ble config net\n");
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	main_loop_para->result_cb(NULL, 0);
	return NULL;
}

void *__attribute__((weak)) _jl6328_mode_ack(void *arg)
{
	WMG_WARNG("wk: unspport ble ack\n");
	return NULL;
}

void *__attribute__((weak)) _softap_mode_main_loop(void *arg)
{
	WMG_WARNG("wk: unsupport softap config net\n");
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	main_loop_para->result_cb(NULL, 0);
	return NULL;
}

void *__attribute__((weak)) _softap_mode_ack(void *arg)
{
	WMG_WARNG("wk: unsupport softap ack\n");
	return NULL;
}

void *__attribute__((weak)) _xconfig_mode_main_loop(void *arg)
{
	WMG_WARNG("wk: unsupport xconfig config net\n");
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	main_loop_para->result_cb(NULL, 0);
	return NULL;
}

void *__attribute__((weak)) _xconfig_mode_ack(void *arg)
{
	WMG_WARNG("wk: unsupport xconfig ack\n");
	return NULL;
}

void *__attribute__((weak)) _soundwave_mode_main_loop(void *arg)
{
	WMG_WARNG("wk: unsupport sounddwave config net\n");
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	main_loop_para->result_cb(NULL, 0);
	return NULL;
}

void *__attribute__((weak)) _soundwave_mode_ack(void *arg)
{
	WMG_WARNG("wk: unsupport sounddwave ack\n");
	return NULL;
}

void *__attribute__((weak)) _qrcode_mode_main_loop(void *arg)
{
	WMG_WARNG("wk: unsupport qrcode config net\n");
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	main_loop_para->result_cb(NULL, 0);
	return NULL;
}

void *__attribute__((weak)) _qrcode_mode_ack(void *arg)
{
	WMG_WARNG("wk: unsupport qrcode ack\n");
	return NULL;
}

main_loop_function_t main_loop_function[WMG_LINKD_PROTO_MAX] = {
	{_ble_mode_main_loop, "ble"},
	{_jl6328_mode_main_loop, "jl6328"},
	{_softap_mode_main_loop, "softap"},
	{_xconfig_mode_main_loop, "xconfig"},
	{_soundwave_mode_main_loop, "soundwave"},
	{_qrcode_mode_main_loop, "qrcode"},
	{NULL, "mode_ack"},
	{_ble_mode_ack, "ble_ack"},
	{_jl6328_mode_ack, "jl6328_ack"},
	{_softap_mode_ack, "softap_ack"},
	{_xconfig_mode_ack, "xconfig_ack"},
	{_soundwave_mode_ack, "soundwave_ack"},
	{_qrcode_mode_ack, "qrcode"},
};

static wmg_status_t wmg_linkd_init(int wait_second, void *params)
{
	wmg_linkd_object.linkd_state = WMG_LINKD_IDEL;
	wmg_linkd_object.main_loop_para.result_cb = linkd_mode_result_cb;
	if(wait_second == 0) {
		wait_second = DEFAULT_SECOND;
	} else if(wait_second < 20 || wait_second > 600) {
		wait_second = 20;
	}
	wmg_linkd_object.main_loop_para.wait_second = (wait_second - 20);
	if(params != NULL) {
		wmg_linkd_object.main_loop_para.private = params;
	}
	WMG_INFO("linkd thread set wait_second: %d\n", wmg_linkd_object.main_loop_para.wait_second);
	return WMG_STATUS_SUCCESS;
}

static wmg_status_t wmg_linkd_protocol_enable(wifi_linkd_mode_t mode, void *proto_function_param)
{
	int main_loop_function_num = (int)mode;

	if(wmg_linkd_object.linkd_state != WMG_LINKD_IDEL) {
		WMG_ERROR("Wmg linkd busy, running %d mode now\n",wmg_linkd_object.linkd_mode_state);
		return WMG_STATUS_BUSY;
	}

	WMG_INFO("%s protocol linkd mode\n", main_loop_function[main_loop_function_num].name);

	if(!os_net_thread_create(&wmg_linkd_object.thread, main_loop_function[main_loop_function_num].name, main_loop_function[main_loop_function_num].main_loop, proto_function_param, 20, 4096)){
		WMG_DEBUG("create %s mode main loop pthread success\n", main_loop_function[main_loop_function_num].name);
		wmg_linkd_object.linkd_mode_state = mode;
		return WMG_STATUS_SUCCESS;
	} else {
		WMG_ERROR("create %s mode main loop pthread fail\n", main_loop_function[main_loop_function_num].name);
		wmg_linkd_object.linkd_state = WMG_LINKD_IDEL;
		wmg_linkd_object.linkd_mode_state = WMG_LINKD_MODE_NONE;
		return WMG_STATUS_FAIL;
	}
}

static wmg_status_t wmg_linkd_protocol_get_results(wifi_linkd_result_t *linkd_result, int second)
{
	wmg_status_t ret = WMG_STATUS_FAIL;
	int wait_second = DEFAULT_SECOND + 5;
	if(second > 0) {
		wait_second = second + 5;
	}
	while((wait_second > 0) && (wmg_linkd_object.result_state == WMG_LINKD_RESULT_INVALIN)) {
		sleep(1);
		wait_second--;
	}
	if(wait_second < 0) {
		linkd_result->ssid = NULL;
		linkd_result->psk = NULL;
		WMG_ERROR("linkd protocol get results time out\n");
		ret = WMG_STATUS_TIMEOUT;
	} else if (wmg_linkd_object.result_state == WMG_LINKD_RESULT_SUCCESS) {
		memcpy(linkd_result->ssid, wmg_linkd_object.ssid_result, strlen(wmg_linkd_object.ssid_result));
		memcpy(linkd_result->psk, wmg_linkd_object.psk_result, strlen(wmg_linkd_object.psk_result));
		ret  = WMG_STATUS_SUCCESS;
	} else {
		linkd_result->ssid = NULL;
		linkd_result->psk = NULL;
		WMG_ERROR("linkd protocol can't get results\n");
		ret = WMG_STATUS_FAIL;
	}
	memset(wmg_linkd_object.ssid_result, 0, SSID_MAX_LEN);
	memset(wmg_linkd_object.psk_result, 0, PSK_MAX_LEN);
	wmg_linkd_object.result_state = WMG_LINKD_RESULT_INVALIN;

	return ret;
}

static void wmg_linkd_deinit(void)
{
	wmg_linkd_object.thread = 0;
	wmg_linkd_object.linkd_mode_state = WMG_LINKD_MODE_NONE;
	memset(wmg_linkd_object.ssid_result, 0, SSID_MAX_LEN);
	memset(wmg_linkd_object.psk_result, 0, PSK_MAX_LEN);
	wmg_linkd_object.result_state = WMG_LINKD_RESULT_INVALIN;
	wmg_linkd_object.linkd_state = WMG_LINKD_OFF;
}

static wmg_linkd_object_t wmg_linkd_object = {
	.ssid_result = {0},
	.psk_result = {0},
	.result_state = WMG_LINKD_RESULT_INVALIN,
	.thread = 0,
	.linkd_state = WMG_LINKD_OFF,
	.linkd_mode_state = WMG_LINKD_MODE_NONE,
	.linkd_init = wmg_linkd_init,
	.linkd_protocol_enable = wmg_linkd_protocol_enable,
	.linkd_protocol_get_results = wmg_linkd_protocol_get_results,
	.linkd_deinit = wmg_linkd_deinit,
};

static wmg_status_t wmg_linkd_protocol_ack(wifi_linkd_mode_t mode, void *mode_ack_param)
{
	int main_loop_function_num = (int)mode;

	WMG_DEBUG("%s\n", main_loop_function[main_loop_function_num].name);

	*(main_loop_function[main_loop_function_num].main_loop)(mode_ack_param);

	return WMG_STATUS_SUCCESS;
}

wmg_status_t wmg_linkd_protocol(wifi_linkd_mode_t mode, void *params, int second, wifi_linkd_result_t *linkd_result)
{
	wmg_status_t ret = WMG_STATUS_FAIL;

#ifndef OS_NET_FREERTOS_OS
	if(mode >= WMG_LINKD_MODE_NONE) {
		if(mode == WMG_LINKD_MODE_NONE) {
			if(wmg_linkd_object.thread != 0) {
				WMG_INFO("Send exit linkd signal to thread %lu\n", wmg_linkd_object.thread);
				pthread_kill(wmg_linkd_object.thread, SIGUSR1);
			}
			return WMG_STATUS_SUCCESS;
		} else {
			WMG_INFO("Unsupport protocol linkd mode\n");
			return WMG_STATUS_UNSUPPORTED;
		}
	}
#endif

	if(mode > WMG_LINKD_MODE_ACK) {
		wmg_linkd_protocol_ack(mode, params);
		return WMG_STATUS_SUCCESS;
	}

	if(wmg_linkd_object.linkd_state == WMG_LINKD_OFF) {
		WMG_DEBUG("Wmg link isn't init, init now\n");
		wmg_linkd_object.linkd_init(second, params);
	}

	if(!wmg_linkd_object.linkd_protocol_enable(mode, (void *)&wmg_linkd_object.main_loop_para)) {
		ret = wmg_linkd_object.linkd_protocol_get_results(linkd_result, wmg_linkd_object.main_loop_para.wait_second);
	}

	wmg_linkd_object.linkd_deinit();
	return ret;
}
