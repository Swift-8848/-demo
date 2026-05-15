/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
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
#include <stdint.h>
#include <stdlib.h>

#include <sys/time.h>

#include "net_conf.h"
#include "wifimg.h"
#include <wifi_log.h>
#include "ap_config.h"
#include "task.h"
#include "log.h"

#define TASK_SLEEP_MS 10 //MS
#define LOOP_PRINT_PER 200

#define CONFIG_AP_SSID_DEFAULT "AW-PD2-WPA2-OPEN"
#define CONFIG_AP_PSK_DEFAULT  "Aa123456"

#define DEFAULT_AP_NAME "xiaozhi-ap-dev"
#define DEFAULT_AP_PSK  "Aa123456"
#define DEFAULT_AP_CHAN 9

#define DEFAULT_P2P_NAME "xiaozhi-p2p-dev-test"
#define P2P_INTENT 14
#define DISCOVER_TIME 120 //s
#define P2P_CONNECT_TIMEOUT (DISCOVER_TIME)

#define DEFAULT_P2P_NUM 5
#define P2P_NAME_MAX_LEN 32

#define RECONNECT 1

///////////////////////
enum p2p_role_type {
	P2P_GO = 0,
	P2P_GC
};

typedef struct {
	uint8_t name[32];
}wifi_p2p;

typedef struct {
	uint8_t ssid[32];
	uint8_t pwd[32];
	uint8_t channel;
} wifi_ap;
//////////////////////
static uint8_t p2p_gc_ip[64];
static uint8_t p2p_role = P2P_GC;
static uint8_t p2p_dev_buf[P2P_NAME_MAX_LEN + 1] = {DEFAULT_P2P_NAME};
/////////////////////

/* P2P FLAG */
static uint8_t p2p_flag = 0;
#define LOCK()
#define UNLOCK()
#define FLAG_P2P_RESTART ((uint8_t)1 << 0)

#define SET_P2P_FLAG(f) \
do { \
	LOCK(); \
	p2p_flag |= (f); \
	UNLOCK(); \
} while(0)

#define CHECK_P2P_FLAG(f) \
({ \
	uint8_t _ret = 0; \
	LOCK(); \
	_ret = (p2p_flag & (f) == (f))? 1:0; \
	UNLOCK(); \
	_ret; \
})

#define CLEAR_P2P_FLAG(f) \
do { \
	LOCK(); \
	p2p_flag &= ~(f); \
	UNLOCK(); \
} while(0)

/* WLAN MODE */
#define DEFAULT_MODE AP
static int wireless_mode = DEFAULT_MODE;
#define MODE wireless_mode
#define SET_MODE(m) \
do { \
	MODE = m; \
} while(0)

/* WLAN STATE */
enum {
	START_AP,
	START_AP_SUCCESS,
	START_AP_FAILED,
	WAIT_STA_CONNECT,
	STA_CONNECTED,
	STOP_AP,
	AP_PR_SUCCESS,
	AP_PR_FAILED,

	AP_STATE_MAX
};

enum {
	START_P2P,
	START_P2P_SUCCESS,
	START_P2P_FAILED,
	DEVICE_START_DISCOVERY,
	DEVICE_DISCOVERY,
	DEVICE_RESTART,
	DEVICE_CONNECT,
	DEVICE_CONNECT_SUCCESS,
	DEVICE_CONNECT_FAILED,
	DEVICE_CONNECTD_GC,
	DEVICE_CONNECTD_GO,
	DEVICE_DISCONNECT,
	STOP_P2P,
	P2P_PR_SUCCESS,
	P2P_PR_FAILED,

	P2P_STATE_MAX
};

static uint8_t wlan_state[MAX] = {START_AP, START_P2P};
static uint8_t wlan_state_max[MAX] = {AP_STATE_MAX, P2P_STATE_MAX};

char *wlan_state_str[MAX][(P2P_STATE_MAX-AP_STATE_MAX>0? P2P_STATE_MAX : AP_STATE_MAX)] =
{
	{
		"START_AP",
		"START_AP_SUCCESS",
		"START_AP_FAILED",
		"WAIT_STA_CONNECT",
		"STA_CONNECTED",
		"STOP_AP",
		"AP_PR_SUCCESS",
		"AP_PR_FAILED",
	},
	{
		"START_P2P",
		"START_P2P_SUCCESS",
		"START_P2P_FAILED",
		"DEVICE_START_DISCOVERY",
		"DEVICE_DISCOVERY",
		"DEVICE_RESTART",
		"DEVICE_CONNECT",
		"DEVICE_CONNECT_SUCCESS",
		"DEVICE_CONNECT_FAILED",
		"DEVICE_CONNECTD_GC",
		"DEVICE_CONNECTD_GO",
		"DEVICE_DISCONNECT",
		"STOP_P2P",
		"P2P_PR_SUCCESS",
		"P2P_PR_FAILED",
	}
};

#define GET_WLAN_STATE() \
({ \
	wlan_state[MODE]; \
})

#define CHANGE_WLAN_SATE(s, m) \
do { \
	uint8_t last_wlan_state = wlan_state[m]; \
	if (last_wlan_state != (s)) { \
		if ((s) >= wlan_state_max[m]) { \
			CHATBOX_INFO("UNKOWN STATE: %d, change to -> INIT\n", wlan_state[m]); \
			wlan_state[m] = INIT; \
			break; \
		} \
		wlan_state[m] = (s); \
		CHATBOX_INFO("%s -> %s\n", wlan_state_str[m][last_wlan_state], wlan_state_str[m][wlan_state[m]]); \
	} \
} while(0)

/* NETWORK_CONFIG STATE */
enum net_conf_state {
	INIT = 0,
	CONFIG_START,
	CONFIG_FAILED,
	CONFIG_SUCCESS,
	CONNECT_AP_START,
	CONNECT_AP_FAILED,
	CONNECT_AP_SUCCESS,
	OBTAINING_IP,
	NETWORK_CONNECTED,
	DISCONNECT_AP,
	FAILED,
	SUCCESS
};

const char *state_str[] = {
	"INIT",
	"CONFIG_START",
	"CONFIG_FAILED",
	"CONFIG_SUCCESS",
	"CONNECT_AP_START",
	"CONNECT_AP_FAILED",
	"CONNECT_AP_SUCCESS",
	"OBTAINING_IP",
	"NETWORK_CONNECTED",
	"DISCONNECT_AP",
	"FAILED",
	"SUCCESS"
};

static uint8_t state = INIT;

#define SET_STATE(ns) \
do { \
	if (state != ns) { \
		CHATBOX_INFO("NET_CONF STATE: %s -> %s\n", state_str[state], state_str[ns]); \
		state = ns;\
	} \
} while (0)

#define GET_STATE() \
({ \
	state; \
})

#define RESET_STATE() \
do { \
	CHATBOX_INFO("NET_CONF STATE: %s -> INIT\n", state_str[state]); \
	state = INIT; \
} while (0)

/* NETWORK_CONFIG RESULT */
enum {
	RESULT_SUCCESS = 0,
	RESULT_FAILED,

	RESULT_UNKOWN
};

static uint8_t  network_config_result = RESULT_UNKOWN;

/* NETWORK_CONFIG PARAM */
net_conf_param_t g_net_conf_param = {"NULL", "NULL"};

static uint8_t to_connect_ap_flag = 0;
/*****************/

/* wlan msg notify */
static void wifi_msg_cb(wifi_msg_data_t *msg)
{
	if(msg->id == WIFI_MSG_ID_STA_STATE_CHANGE) {
		WMG_DEBUG("get sta state:(%d) ", msg->data.state);
		switch(msg->data.state) {
			case WIFI_STA_CONNECTING:
			WMG_INFO("Connecting......\n");
			break;
			case WIFI_STA_CONNECTED:
			WMG_INFO("Connected to the AP\n");
			SET_STATE(CONNECT_AP_SUCCESS);
			break;
			case WIFI_STA_OBTAINING_IP:
			WMG_INFO("Obtaining ip address......\n");
			SET_STATE(OBTAINING_IP);
			break;
			case WIFI_STA_NET_CONNECTED:
			WMG_DEBUG("Successful net connected\n");
			SET_STATE(NETWORK_CONNECTED);
			break;
			case WIFI_STA_DISCONNECTED:
			WMG_INFO("Disconnected\n");
			SET_STATE(DISCONNECT_AP);
			break;
			default:
			WMG_INFO("unknown event\n");
			break;
		}
	}

	if(msg->id == WIFI_MSG_ID_AP_STATE_CHANGE) {
		WMG_DEBUG("get ap state:(%d) ", msg->data.ap_state);
		switch(msg->data.ap_event) {
			case WIFI_AP_DISABLED:
			WMG_INFO("ap disable\n");
			break;
			case WIFI_AP_ENABLED:
			WMG_INFO("ap enable\n");
			break;
			case WIFI_AP_STA_DISCONNECTED:
			WMG_INFO("one sta disconnected\n");
			break;
			case WIFI_AP_STA_CONNECTED:
			WMG_INFO("one sta connected\n");
			break;
			default:
			WMG_INFO("unknown event\n");
			break;
		}
	}

	if(msg->id == WIFI_MSG_ID_P2P_STATE_CHANGE) {
		WMG_DEBUG("get p2p state:(%d) ", msg->data.p2p_state);
		switch(msg->data.p2p_state) {
			case WIFI_P2P_ENABLE:
			WMG_INFO("p2p state: enable\n");
			break;
			case WIFI_P2P_DISABLE:
			WMG_INFO("p2p state: disable\n");
			break;
			case WIFI_P2P_DISCOVER:
			WMG_INFO("p2p state: discovering...\n");
			break;
			case WIFI_P2P_CONNECTD_GC:
			CHANGE_WLAN_SATE(DEVICE_CONNECTD_GC, P2P);
			WMG_INFO("p2p state: connectd gc\n");
			break;
			case WIFI_P2P_CONNECTD_GO:
			CHANGE_WLAN_SATE(DEVICE_CONNECTD_GO, P2P);
			WMG_INFO("p2p state: connectd go\n");
			break;
			case WIFI_P2P_DISCONNECTD:
			CHANGE_WLAN_SATE(DEVICE_DISCONNECT, P2P);
			WMG_INFO("p2p state: disconnected\n");
			break;
			default:
			WMG_INFO("unknown event\n");
			break;
		}
	}

	if (msg->id == WIFI_MSG_ID_P2P_CN_EVENT) {
		WMG_DEBUG("get p2p event:(%d) ", msg->data.p2p_event);
		switch(msg->data.p2p_event) {
			case WIFI_P2P_GROUP_REMOVED:
			CHANGE_WLAN_SATE(DEVICE_DISCONNECT, P2P);
			WMG_INFO("p2p event: disconnected\n");
			break;
		}
	}
}

/* timeout check */
static struct timeval g_p2p_discover_start_time;
static struct timeval g_network_config_start_time;

static inline void check_timeout_start(struct timeval *start_time)
{
	gettimeofday(start_time, NULL);
}

static int check_timeout(struct timeval *start_time, long timeout_s)
{
	struct timeval current_time;
	long elapsed_time_s = 0;

	gettimeofday(&current_time, NULL);

	elapsed_time_s = (current_time.tv_sec - start_time->tv_sec);

	/* timeout */
	if (elapsed_time_s >= timeout_s) {
		return -1;
	}

	return 0;
}

/* p2p */
static inline void p2p_start_discover(int discover_time)
{
	check_timeout_start(&g_p2p_discover_start_time);
	//wifi_p2p_find(discover_time);
	CLEAR_P2P_FLAG(FLAG_P2P_RESTART);
}

static int stop_p2p(void)
{
	wifi_p2p_disconnect(NULL);

	wifi_off(WIFI_MODE_UNKNOWN);
	wifimanager_deinit();

	return 0;
}

static int start_p2p(wifi_p2p *data)
{
	if (data && data->name[0] != 0) {
		uint8_t name_len = P2P_NAME_MAX_LEN > sizeof(data->name)? \
						   sizeof(data->name) : P2P_NAME_MAX_LEN;
		memcpy(p2p_dev_buf, data->name, name_len);
	}

	wifi_p2p_config_t p2p_config;
	memset(&p2p_config, 0, sizeof(wifi_p2p_config_t));
	p2p_config.dev_name = p2p_dev_buf; // use default dev name
	/* listen xxx second to connect */
	p2p_config.discover_time = DISCOVER_TIME;
	p2p_config.p2p_go_intent = P2P_INTENT;
	p2p_config.auto_connect = WMG_TRUE;

	CHATBOX_INFO("Start p2p....\n");
	CHATBOX_INFO("P2P info: \n");
	CHATBOX_INFO(" dev_name:%s\n", p2p_config.dev_name);
	CHATBOX_INFO(" discover_time:%d\n", p2p_config.discover_time);
	CHATBOX_INFO(" p2p_go_intent:%d\n", p2p_config.p2p_go_intent);

	/* wifimanager init */
	wifimanager_init();
	/* register callback function */
	if(wifi_register_msg_cb(wifi_msg_cb, NULL)) {
		WMG_ERROR("register msg cb failed\n");
	}

	/* open p2p mode */
	if(wifi_on(WIFI_P2P)) {
		WMG_ERROR("p2p mode: open p2p mode failed.\n");
		goto exit;
	}

	/* enable p2p mode */
	if(wifi_p2p_enable(&p2p_config)) {
		WMG_ERROR("p2p mode: p2p mode enable failed.\n");
		wifi_off(WIFI_MODE_UNKNOWN);
		goto exit;
	}

	return 0;

exit:
	wifimanager_deinit();

	return -1;
}

static int restart_p2p(void)
{
	/* close p2p mode */
	wifi_off(WIFI_MODE_UNKNOWN);

	wifi_p2p_config_t p2p_config;

	memset(&p2p_config, 0, sizeof(wifi_p2p_config_t));

	p2p_config.dev_name = p2p_dev_buf;
	/* listen xxx second to connect */
	p2p_config.discover_time = DISCOVER_TIME;
	p2p_config.p2p_go_intent = P2P_INTENT;
	p2p_config.auto_connect = WMG_TRUE;

	/* open p2p mode */
	if(wifi_on(WIFI_P2P)) {
		WMG_ERROR("p2p mode: open p2p mode failed.\n");
		goto exit;
	}

	/* enable p2p mode */
	if(wifi_p2p_enable(&p2p_config)) {
		WMG_ERROR("p2p mode: p2p mode enable failed.\n");
		wifi_off(WIFI_MODE_UNKNOWN);
		goto exit;
	}

	return 0;

exit:
	wifimanager_deinit();

	return -1;
}

static void p2p_newstate(int ns)
{
	switch (ns) {
		case START_P2P: {
			if (start_p2p(NULL)) {
				CHANGE_WLAN_SATE(START_P2P_FAILED, P2P);
				break;
			}
			CHANGE_WLAN_SATE(START_P2P_SUCCESS, P2P);
		} break;
		case START_P2P_SUCCESS: {
			CHANGE_WLAN_SATE(DEVICE_START_DISCOVERY, P2P);
		} break;
		case START_P2P_FAILED: {
			CHATBOX_INFO("start p2p failed!!! restart.\n");
			CHANGE_WLAN_SATE(P2P_PR_FAILED, P2P);
		} break;
		case DEVICE_START_DISCOVERY: {
			p2p_start_discover(DISCOVER_TIME);
			CHANGE_WLAN_SATE(DEVICE_DISCOVERY, P2P);
		} break;
		case DEVICE_DISCOVERY: {
			static int loop_cnt = 0; int p2p_num = 0;
			wifi_p2p_peers_t p2p_peers[DEFAULT_P2P_NUM] = {0};
			if (!(loop_cnt ++ % LOOP_PRINT_PER)) {
				loop_cnt = 1;
				CHATBOX_INFO("device discover.....\n");
				wifi_p2p_get_peers(p2p_peers, &p2p_num, DEFAULT_P2P_NUM);
				if (p2p_num > 0) {
					CHATBOX_INFO("get %d p2p peers\n", p2p_num);
					for (int i = 0; i < p2p_num; i++) {
						CHATBOX_INFO("p2p dev name: %s mac: %02x:%02x:%02x:%02x:%02x:%02x\n", \
							p2p_peers[i].dev_name, \
							p2p_peers[i].mac_addr[0], p2p_peers[i].mac_addr[1], \
							p2p_peers[i].mac_addr[2], p2p_peers[i].mac_addr[3], \
							p2p_peers[i].mac_addr[4] ,p2p_peers[i].mac_addr[5]);
					}
				}
			}
			/* check restart */
			if (CHECK_P2P_FLAG(FLAG_P2P_RESTART)) {
				CLEAR_P2P_FLAG(FLAG_P2P_RESTART);
				CHANGE_WLAN_SATE(DEVICE_RESTART, P2P);
			}
			/* check timeout */
			if (check_timeout(&g_p2p_discover_start_time, P2P_CONNECT_TIMEOUT)) {
				CHATBOX_INFO("discover timeout!\n");
				CHANGE_WLAN_SATE(STOP_P2P, P2P);
			}
		} break;
		case DEVICE_RESTART: {
			if (restart_p2p()) {
				CHATBOX_INFO("restart p2p failed!\n");
				CHANGE_WLAN_SATE(STOP_P2P, P2P);
				break;
			}
			/* set reconnect */
			CHANGE_WLAN_SATE(DEVICE_START_DISCOVERY, P2P);
		} break;
		case DEVICE_CONNECTD_GC: {
			CHATBOX_INFO("connected! is GC\n");
			p2p_role = P2P_GC;
			CHANGE_WLAN_SATE(P2P_PR_SUCCESS, P2P);
		} break;
		case DEVICE_CONNECTD_GO: {
			CHATBOX_INFO("connected! is GO\n");
			p2p_role = P2P_GO;
			CHANGE_WLAN_SATE(P2P_PR_SUCCESS, P2P);
		} break;
		case DEVICE_DISCONNECT: {
			CHATBOX_INFO("device disconnect!\n");
#if RECONNECT
			/* set reconnect */
			CHANGE_WLAN_SATE(DEVICE_RESTART, P2P);
#else
			CHANGE_WLAN_SATE(STOP_P2P, P2P);
#endif
		} break;
		case STOP_P2P: {
			stop_p2p();
			CHATBOX_INFO("stop p2p.\n");
		} break;
		case P2P_PR_FAILED:
			break;
		case P2P_PR_SUCCESS:
			break;
		default: CHATBOX_INFO("unkown state.\n");break;
	}
}

/* ap */
static int stop_ap(void)
{
	wifi_off(WIFI_MODE_UNKNOWN);
	wifimanager_deinit();

	return 0;
}

static int start_ap(wifi_ap *data)
{
	uint8_t ip_addr[4] = {192,168,31,1};
	uint8_t gw_addr[4] = {192,168,31,1};

	uint8_t ap_channel = DEFAULT_AP_CHAN;

	char ssid_buf[SSID_MAX_LEN + 1] = {0};
	char psk_buf[PSK_MAX_LEN + 1] = {0};

	if (data != NULL) {
		if (data->ssid[0] != 0) {
			uint8_t ssid_len = SSID_MAX_LEN > sizeof(data->ssid)? \
							   sizeof(data->ssid) : SSID_MAX_LEN;
			uint8_t pwd_len = PSK_MAX_LEN > sizeof(data->pwd)? \
							   sizeof(data->pwd) : PSK_MAX_LEN;
			memcpy(ssid_buf, data->ssid, ssid_len);
			memcpy(psk_buf, data->pwd, pwd_len);

			ap_channel = data->channel;
		}
	} else {
		memcpy(ssid_buf, DEFAULT_AP_NAME, strlen(DEFAULT_AP_NAME));
		memcpy(psk_buf, DEFAULT_AP_PSK, strlen(DEFAULT_AP_PSK));

		ap_channel = DEFAULT_AP_CHAN;
	}

	wifi_ap_config_t ap_config;
	memset(&ap_config, 0, sizeof(wifi_ap_config_t));
	ap_config.ssid = ssid_buf;
	ap_config.psk = psk_buf;
	ap_config.sec = WIFI_SEC_WPA2_PSK;
	ap_config.channel = ap_channel;
	memcpy(ap_config.ip_addr, ip_addr, 4);
	memcpy(ap_config.gw_addr, gw_addr, 4);

	CHATBOX_INFO("Start ap....\n");

	/* wifimanager init */
	wifimanager_init();

	/* register callback function */
	if(wifi_register_msg_cb(wifi_msg_cb, NULL)) {
		WMG_ERROR("register msg cb failed\n");
	}
	/* open ap mode */
	if(wifi_on(WIFI_AP) == 0) {
		if(wifi_ap_enable(&ap_config) == 0) {
			WMG_INFO("ap enable success, ssid=%s, psk=%s, sec=%d, channel=%d\n", ap_config.ssid,
					ap_config.psk, ap_config.sec, ap_config.channel);
		} else {
			WMG_ERROR("ap enable failed\n");
			goto exit;
		}
	} else {
		WMG_ERROR("wifi on ap failed\n");
		goto exit;
	}

	return 0;

exit:
	wifi_off(WIFI_MODE_UNKNOWN);
	wifimanager_deinit();

	return -1;
}

static void ap_newstate(int ns)
{
	switch (ns) {
		case START_AP: {
			if (start_ap(NULL)) {
				CHANGE_WLAN_SATE(START_AP_FAILED, AP);
				break;
			}
			CHANGE_WLAN_SATE(START_AP_SUCCESS, AP);
		} break;
		case START_AP_SUCCESS: {
			CHANGE_WLAN_SATE(WAIT_STA_CONNECT, AP);
		} break;
		case START_AP_FAILED: {
			CHATBOX_INFO("start ap failed!!!\n");
			CHANGE_WLAN_SATE(AP_PR_FAILED, AP);
		} break;
		case WAIT_STA_CONNECT: {
			static int loop_cnt = 0;
			char ap_ssid[SSID_MAX_LEN + 1] = {0};
			char ap_psk[PSK_MAX_LEN + 1] = {0};
			wifi_ap_config_t ap_config;
			ap_config.ssid = ap_ssid;
			ap_config.psk = ap_psk;
			ap_config.dev_list = \
				(wifi_sta_dev_member_t *)malloc(sizeof(wifi_sta_dev_member_t) * STA_MAX_NUM);
			if (ap_config.dev_list != NULL) {
				ap_config.sta_dev_list_num = STA_MAX_NUM;
			} else {
				CHATBOX_INFO("ap config malloc failed\n");
			}

			wifi_ap_get_config(&ap_config);
			if (ap_config.sta_num > 0) {
				CHATBOX_INFO("sta num: %d\n", ap_config.sta_num);
				CHATBOX_INFO("ap ip_addr: %d.%d.%d.%d\n", \
					 ap_config.ip_addr[0],
					 ap_config.ip_addr[1],
					 ap_config.ip_addr[2],
					 ap_config.ip_addr[3]);
				CHATBOX_INFO("ap gw_addr: %d.%d.%d.%d\n", \
					 ap_config.gw_addr[0],
					 ap_config.gw_addr[1],
					 ap_config.gw_addr[2],
					 ap_config.gw_addr[3]);
				CHANGE_WLAN_SATE(STA_CONNECTED, AP);
			} else {
				if (!(loop_cnt ++ % LOOP_PRINT_PER)) {
					CHATBOX_INFO("waiting for sta to connect....\n");
					loop_cnt = 1;
				}
			}

			if (ap_config.dev_list != NULL) {
				free(ap_config.dev_list);
				ap_config.dev_list = NULL;
				ap_config.sta_dev_list_num = 0;
			}
		} break;
		case STA_CONNECTED: {
			CHATBOX_INFO("sta connected!\n");
			CHANGE_WLAN_SATE(AP_PR_SUCCESS, AP);
		} break;
		case STOP_AP: {
			stop_ap();
			CHATBOX_INFO("stop ap.\n");
		} break;
		case AP_PR_FAILED:
			break;
		case AP_PR_SUCCESS:
			break;
		default: CHATBOX_INFO("unkown state.\n");break;
	}
}
/**********************/
static void uint8tochar(char *mac_addr_char, uint8_t *mac_addr_uint8)
{
	sprintf(mac_addr_char,"%02x:%02x:%02x:%02x:%02x:%02x",
									(unsigned char)mac_addr_uint8[0],
									(unsigned char)mac_addr_uint8[1],
									(unsigned char)mac_addr_uint8[2],
									(unsigned char)mac_addr_uint8[3],
									(unsigned char)mac_addr_uint8[4],
									(unsigned char)mac_addr_uint8[5]);
	mac_addr_char[17] = '\0';
}

static char * key_mgmt_to_char(char *key_mgmt_buf, wifi_sec key_mgmt)
{
	if(key_mgmt & WIFI_SEC_WEP) {
		strcat(key_mgmt_buf, "[WEP]");
	}
	if(key_mgmt & WIFI_SEC_WPA_PSK) {
		strcat(key_mgmt_buf, "[WPA]");
	}
	if(key_mgmt & WIFI_SEC_WPA2_PSK) {
		strcat(key_mgmt_buf, "[WPA2]");
	}
	if(key_mgmt & WIFI_SEC_WPA2_PSK_SHA256) {
		strcat(key_mgmt_buf, "[WPA2-SHA]");
	}
	if(key_mgmt & WIFI_SEC_WPA3_PSK) {
		strcat(key_mgmt_buf, "[WPA3]");
	}
	if(key_mgmt & WIFI_SEC_EAP) {
		strcat(key_mgmt_buf, "[EAP]");
	}
	if(key_mgmt == WIFI_SEC_NONE) {
		strcat(key_mgmt_buf, "[NONE]");
	}

	return key_mgmt_buf;
}

static int wifi_sta_scan_ap(void)
{
#define SCAN_RES_CHAR_LEN 32
	char scan_res_char[SCAN_RES_CHAR_LEN] = {0};
	char mac_addr_char[18] = {0};
	int get_scan_results_num = 0;
	int scan_max_num = 50;
	int bss_num = 0;
	wifi_scan_result_t *scan_res = NULL;

	/* wifimanager init */
	wifimanager_init();
	/* register callback function */
	if(wifi_register_msg_cb(wifi_msg_cb, NULL)) {
		WMG_ERROR("register msg cb failed\n");
		goto exit;
	}

	/* open sta mode */
	if(wifi_on(WIFI_STATION)) {
		WMG_ERROR("sta mode simple demo: open sta mode failed, exit now\n");
		goto exit;
	}

	/* scan ap */
	scan_res = (wifi_scan_result_t *)malloc(sizeof(wifi_scan_result_t) * scan_max_num);
	if(scan_res == NULL) {
		WMG_ERROR("malloc scan_res fail\n");
		goto exit;
	}
	scan_res->scan_action = true;
	{
		int ret = wifi_get_scan_results(scan_res, NULL, (uint32_t *)&bss_num, scan_max_num);
		if (ret == WMG_STATUS_SUCCESS) {
			get_scan_results_num = (scan_max_num > bss_num ? bss_num : scan_max_num);
			for (int i = 0; i < get_scan_results_num; i ++) {
				memset(scan_res_char, 0, SCAN_RES_CHAR_LEN);
				memset(mac_addr_char, 0, 18);
				uint8tochar(mac_addr_char, scan_res[i].bssid);
				WMG_INFO("[%02d]: bssid=%s freq=%d  rssi=%d  sec=%-15s  ssid=%s\n",
					i, mac_addr_char, scan_res[i].freq,
					scan_res[i].rssi, key_mgmt_to_char(scan_res_char, scan_res[i].key_mgmt), scan_res[i].ssid);
			}
			WMG_INFO("==Wi-Fi scan successful, total %d ap(scan_max_num: %d)==\n", \
					bss_num, scan_max_num);
		} else {
			goto exit;
		}
	}
	if(scan_res != NULL) {
		free(scan_res);
		scan_res = NULL;
	}

	return 0;
exit:
	if(scan_res != NULL) {
		free(scan_res);
		scan_res = NULL;
	}

	wifi_off(WIFI_MODE_UNKNOWN);
	wifimanager_deinit();

	return -1;
}

static int wifi_sta_connect_ap(const char *ssid, const char *psk)
{
	wifi_sta_cn_para_t cn_para;

	/* wifimanager init */
	wifimanager_init();
	/* register callback function */
	if(wifi_register_msg_cb(wifi_msg_cb, NULL)) {
		WMG_ERROR("register msg cb failed\n");
		goto exit;
	}

	/* open sta mode */
	if(wifi_on(WIFI_STATION)) {
		WMG_ERROR("open sta mode failed, exit now\n");
		goto exit;
	}

	/* connect ap */
	CHATBOX_INFO("connect ap (ssid: %s psk: %s)\n", ssid, psk);
	memset(&cn_para, 0, sizeof(wifi_sta_cn_para_t));
	cn_para.ssid = ssid;
	if (!strcmp(psk, "NULL") || psk[0] == 0) {
		cn_para.password = NULL;
		cn_para.sec = WIFI_SEC_NONE;
	} else {
		cn_para.password = psk;
		cn_para.sec = WIFI_SEC_WPA2_PSK;
	}
	if(wifi_sta_connect(&cn_para) == 0) {
		WMG_INFO("==Wi-Fi ssid: %s password: %s sec: %d connect successful==\n",
				cn_para.ssid, cn_para.password == NULL? "NULL":cn_para.password, cn_para.sec);
	} else {
		WMG_ERROR("==Wi-Fi connect failed==\n");
		goto exit;
	}

	return 0;
exit:
	wifi_off(WIFI_MODE_UNKNOWN);
	wifimanager_deinit();

	return -1;
}

static void wifi_sta_stop(void)
{
	wifi_off(WIFI_MODE_UNKNOWN);
	wifimanager_deinit();
}

static int conf_init(void)
{
	CHATBOX_INFO("network config init.\n");

	return 0;
}

static int conf_deinit(void)
{
	CHATBOX_INFO("network config deinit.\n");

	return 0;
}

static int conf_get_ssid_psk_by_default(net_conf_param_t *conf_param)
{
	if (conf_param->ssid[0] == 0 || strcmp(conf_param->ssid, "NULL")) {
		memset(conf_param->ssid, 0, sizeof(conf_param->ssid));
		memcpy(conf_param->ssid, CONFIG_AP_SSID_DEFAULT, strlen(CONFIG_AP_SSID_DEFAULT));
	}

	if (conf_param->psk[0] == 0 || strcmp(conf_param->psk, "NULL")) {
		memset(conf_param->psk, 0, sizeof(conf_param->psk));
		memcpy(conf_param->psk, CONFIG_AP_PSK_DEFAULT, strlen(CONFIG_AP_PSK_DEFAULT));
	}

	return 0;
}

static void conf_newstate_default(void)
{
	switch (GET_STATE()) {
		case INIT:
			conf_init();
			SET_STATE(CONFIG_START);
			break;
		case CONFIG_START:
			if (conf_get_ssid_psk_by_default(&g_net_conf_param)) {
				CHATBOX_INFO("get <ssid> <psk> failed.\n");
				SET_STATE(CONFIG_FAILED);
				break;
			}
			SET_STATE(CONFIG_SUCCESS);
			break;
		case CONFIG_FAILED:
			conf_deinit();
			SET_STATE(FAILED);
			break;
		case CONFIG_SUCCESS:
			CHATBOX_INFO("get <ssid: %s> <psk: %s>.\n", g_net_conf_param.ssid, g_net_conf_param.psk);

			if (to_connect_ap_flag) {
				SET_STATE(CONNECT_AP_START);
			} else {
				SET_STATE(SUCCESS);
			}
			break;
		case CONNECT_AP_START:
			if (wifi_sta_connect_ap(g_net_conf_param.ssid, g_net_conf_param.psk)) {
				CHATBOX_INFO("connect ap(%s %s) failed.\n", g_net_conf_param.ssid, g_net_conf_param.psk);
				SET_STATE(CONNECT_AP_FAILED);
				break;
			}
			if (GET_STATE() == CONNECT_AP_START) {
				SET_STATE(CONNECT_AP_SUCCESS);
			}
			break;
		case CONNECT_AP_FAILED:
			SET_STATE(FAILED);
			break;
		case CONNECT_AP_SUCCESS:
			SET_STATE(OBTAINING_IP);
			break;
		case OBTAINING_IP:
			break;
		case NETWORK_CONNECTED:
			SET_STATE(SUCCESS);
			break;
		case DISCONNECT_AP:
			SET_STATE(FAILED);
			break;
		case SUCCESS:
			network_config_result = RESULT_SUCCESS;
			break;
		case FAILED:
			wifi_sta_stop();
			network_config_result = RESULT_FAILED;
			break;
	}
}

static int conf_get_ssid_psk_by_wlan(net_conf_param_t *conf_param)
{
	soft_ap_config_result result;

	soft_ap_config_start();

	while (soft_ap_config_get_result(&result)) {
		//CHATBOX_INFO("waiting ap config result...\n");
		thread_msleep(200);
	}

	memset(conf_param->ssid, 0, sizeof(conf_param->ssid));
	memcpy(conf_param->ssid, result.ssid, sizeof(result.ssid));

	memset(conf_param->psk, 0, sizeof(conf_param->psk));
	memcpy(conf_param->psk, result.psk, sizeof(result.psk));

	soft_ap_config_stop();

	return 0;
}

static void conf_newstate_softap(void)
{
	switch (GET_STATE()) {
		case INIT:
			conf_init();
			SET_STATE(CONFIG_START);
			break;
		case CONFIG_START:
			switch (MODE) {
				case AP:
					  ap_newstate(GET_WLAN_STATE());
				break;
				case P2P:
					  p2p_newstate(GET_WLAN_STATE());
				break;
				default:
					  CHATBOX_INFO("unkown wireless mode.\n");
				break;
			}
			if ((MODE == AP && GET_WLAN_STATE() == AP_PR_SUCCESS) || \
				(MODE == P2P && GET_WLAN_STATE() == P2P_PR_SUCCESS)) {
				if (conf_get_ssid_psk_by_wlan(&g_net_conf_param)) {
					CHATBOX_INFO("get <ssid> <psk> failed.\n");
					SET_STATE(CONFIG_FAILED);
					break;
				}
				SET_STATE(CONFIG_SUCCESS);
			} else if ((MODE == AP && GET_STATE() == AP_PR_FAILED) || \
				(MODE == P2P && GET_WLAN_STATE() == P2P_PR_FAILED)) {
				SET_STATE(CONFIG_FAILED);
				break;
			}
			break;
		case CONFIG_FAILED:
			conf_deinit();
			SET_STATE(FAILED);
			break;
		case CONFIG_SUCCESS:
			CHATBOX_INFO("get <ssid: %s> <psk: %s>.\n", g_net_conf_param.ssid, g_net_conf_param.psk);
			if (MODE == AP) stop_ap();
			else if (MODE == P2P) stop_p2p();

			if (to_connect_ap_flag) {
				SET_STATE(CONNECT_AP_START);
			} else {
				SET_STATE(SUCCESS);
			}
			break;
		case CONNECT_AP_START: {
				uint8_t retry_num = 0, retry_max = 5;
				retry:
				if (wifi_sta_connect_ap(g_net_conf_param.ssid, g_net_conf_param.psk)) {
					CHATBOX_INFO("connect ap(%s %s) failed.\n", g_net_conf_param.ssid, g_net_conf_param.psk);
					if (retry_num++ < retry_max) {
						thread_msleep(100);
						goto retry;
					} else SET_STATE(CONNECT_AP_FAILED);
					break;
				}
				if (GET_STATE() == CONNECT_AP_START) {
					SET_STATE(CONNECT_AP_SUCCESS);
				}
			} break;
		case CONNECT_AP_FAILED:
			SET_STATE(FAILED);
			break;
		case CONNECT_AP_SUCCESS:
			SET_STATE(OBTAINING_IP);
			break;
		case OBTAINING_IP:
			break;
		case NETWORK_CONNECTED:
			SET_STATE(SUCCESS);
			break;
		case DISCONNECT_AP:
			SET_STATE(FAILED);
			break;
		case SUCCESS:
			network_config_result = RESULT_SUCCESS;
			break;
		case FAILED:
			wifi_sta_stop();
			network_config_result = RESULT_FAILED;
			break;
	}
}

#define SAVE_AP_INFO_PATH "/mnt/UDISK/save_ap_info.txt"
static int conf_check_storage_ap_info_exit(void)
{
	FILE *file = fopen(SAVE_AP_INFO_PATH, "r");
	if (file == NULL) {
		perror("Error opening file");
		return 0;
	}

	char line[512] = {0};
	while (fgets(line, sizeof(line), file)) {
		if (strstr(line, "SSID:") != NULL) {
			fclose(file);
			return 1;
		}
	}

	fclose(file);

	return 0;
}

static int conf_read_storage_ap_info(net_conf_param_t *net_conf)
{
	FILE *file = fopen(SAVE_AP_INFO_PATH, "r");
	if (file == NULL) {
		perror("Error opening file");
		return -1;
	}

	char line[512] = {0};
	while (fgets(line, sizeof(line), file)) {
		if (strstr(line, "SSID:") != NULL) {
			line[strcspn(line, "\r")] = 0;
			line[strcspn(line, "\n")] = 0;
			char *ssid_p1 = strstr(line, "SSID:") + strlen("SSID:");
			memcpy(net_conf->ssid, ssid_p1, strlen(ssid_p1));
		}
		if (strstr(line, "PSK:") != NULL) {
			line[strcspn(line, "\r")] = 0;
			line[strcspn(line, "\n")] = 0;
			char *psk_p1 = strstr(line, "PSK:") + strlen("PSK:");
			memcpy(net_conf->psk, psk_p1, strlen(psk_p1));
		}
	}

	CHATBOX_INFO("read <ssid: %s> <psk: %s> from file\n", net_conf->ssid, net_conf->psk);

	fclose(file);

	return 0;
}

static int conf_save_ap_info(net_conf_param_t *net_conf)
{
	FILE *file = fopen(SAVE_AP_INFO_PATH, "w");
	if (file == NULL) {
		perror("Error opening file");
		return -1;
	}

	CHATBOX_INFO("save ap info: <ssid: %s> <psk: %s>\n", net_conf->ssid, net_conf->psk);

	char line[512] = {0};
	if (net_conf->ssid[0] != 0) {
		snprintf(line, sizeof(line), "%s%s", "SSID:", net_conf->ssid);
		fputs(line, file);
	} else {
		fputs("SSID:NULL", file);
	}
	fputs("\n", file);

	memset(line, 0, sizeof(line));
	if (net_conf->psk[0] != 0) {
		snprintf(line, sizeof(line), "%s%s", "PSK:", net_conf->psk);
		fputs(line, file);
	} else {
		fputs("PSK:NULL", file);
	}
	fputs("\n", file);

	fclose(file);

	return 0;
}

int net_conf_connect_ap(enum config_method m, long timeout_s, \
		enum WLAN_MODE wlan_mode, uint8_t force)
{
	check_timeout_start(&g_network_config_start_time);

	CHATBOX_INFO("network config: get ssid_psk and connect ap procedure start.\n");

	if (!force && conf_check_storage_ap_info_exit()) {
		conf_read_storage_ap_info(&g_net_conf_param);
	}

	if (!force && strcmp(g_net_conf_param.ssid, "NULL")) {
		CHATBOX_INFO("USE DEFAULT NETWORK_CONFIG\n");
		m = USE_DEFAULT;
	} else if (m == USE_SOFTAP_CONFIG) {
		CHATBOX_INFO("USE SOFTAP NETWORK_CONFIG\n");
		if (wlan_mode == P2P)
			SET_MODE(P2P);
		else
			SET_MODE(AP);

		CHANGE_WLAN_SATE(START_AP, AP);
		CHANGE_WLAN_SATE(START_P2P, P2P);
	}

	to_connect_ap_flag = 1;

	while (!(check_timeout(&g_network_config_start_time, timeout_s) || \
			network_config_result != RESULT_UNKOWN)) {
		switch (m) {
			case USE_DEFAULT:
				conf_newstate_default();
				break;
			case USE_SOFTAP_CONFIG:
				conf_newstate_softap();
				break;
			default:
				CHATBOX_INFO("not support method(%d)\n", m);
				break;
		}
		thread_msleep(TASK_SLEEP_MS);
	}

	if (network_config_result == RESULT_SUCCESS) {
		conf_save_ap_info(&g_net_conf_param);
		return 0;
	}

	return -1;
}

int net_conf_get_ssid_psk(enum config_method m, long timeout_s, \
		enum WLAN_MODE wlan_mode, net_conf_param_t *net_param)
{
	check_timeout_start(&g_network_config_start_time);

	CHATBOX_INFO("network config: get ssid_psk procedure start.\n");

	if (m == USE_SOFTAP_CONFIG) {
		CHATBOX_INFO("USE SOFTAP NETWORK_CONFIG\n");
		if (wlan_mode == P2P)
			SET_MODE(P2P);
		else
			SET_MODE(AP);

		CHANGE_WLAN_SATE(START_AP, AP);
		CHANGE_WLAN_SATE(START_P2P, P2P);
	}

	to_connect_ap_flag = 0;

	while (!(check_timeout(&g_network_config_start_time, timeout_s) || \
			network_config_result != RESULT_UNKOWN)) {
		switch (m) {
			case USE_DEFAULT:
				conf_newstate_default();
				break;
			case USE_SOFTAP_CONFIG:
				conf_newstate_softap();
				break;
			default:
				CHATBOX_INFO("not support method(%d)\n", m);
				break;
		}
		thread_msleep(TASK_SLEEP_MS);
	}

	if (network_config_result == RESULT_SUCCESS) {
		memcpy(net_param->ssid, g_net_conf_param.ssid, sizeof(g_net_conf_param.ssid));
		memcpy(net_param->psk, g_net_conf_param.psk, sizeof(g_net_conf_param.psk));
		return 0;
	}

	return -1;
}
