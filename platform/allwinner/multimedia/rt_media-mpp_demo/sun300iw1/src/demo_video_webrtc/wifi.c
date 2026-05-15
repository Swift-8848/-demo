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
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include "wifimg.h"
#include <wifi_log.h>
#include <semaphore.h>

static sem_t wifi_connected_sem;
static bool wifi_connected = false;

#define TIMEOUT_S     ( 10U )  /* connect wifi timeout time */

extern int fast_ipc_rpmsg_init(void);
//Callback functions cannot do high-load and blocking actions
void wifi_msg_cb(wifi_msg_data_t *msg)
{
	if (msg->id == WIFI_MSG_ID_STA_STATE_CHANGE) {
		WMG_DEBUG("get sta state:(%d) ", msg->data.state);
		switch (msg->data.state) {
		case WIFI_STA_CONNECTING:
			WMG_INFO("Connecting......\n");
			break;
		case WIFI_STA_CONNECTED:
			WMG_INFO("Connected to the AP\n");
			break;
		case WIFI_STA_OBTAINING_IP:
			WMG_INFO("Obtaining ip address......\n");
			break;
		case WIFI_STA_NET_CONNECTED:
			wifi_connected = true;
			sem_post(&wifi_connected_sem);
			WMG_DEBUG("Successful net connected================================\n");
			fast_ipc_rpmsg_init();
			WMG_DEBUG("fast_ipc_rpmsg_init================================\n");
			break;
		case WIFI_STA_DISCONNECTED:
			WMG_INFO("Disconnected\n");
			break;
		}
	}
}

int wifi_auto_connect(void)
{
	pid_t pc;
	wifi_sta_cn_para_t cn_para;

	if (sem_init(&wifi_connected_sem, 0, 0) != 0) {
		WMG_ERROR("Failed to initialize semaphore\n");
		return -1;
	}

	/* wifimanager init */
	wifimanager_init();

	//wmg_set_debug_level(5);

	/* register callback function */
	if (wifi_register_msg_cb(wifi_msg_cb, NULL)) {
		WMG_ERROR("register msg cb failed\n");
	}

	/* open sta mode */
	if (wifi_on(WIFI_STATION)) {
		WMG_ERROR("sta mode simple demo: open sta mode failed, exit now\n");
		goto exit;
	}
	struct timespec timeout = { time(NULL) + TIMEOUT_S, 0 };
	if (sem_timedwait(&wifi_connected_sem, &timeout) == 0) {
		if (wifi_connected) {
			WMG_INFO("Network connected successfully.\n");
			return 0;
		} else {
			WMG_ERROR("Failed to connect to the network.\n");
		}
	} else {
		WMG_ERROR("Timeout: Failed to connect to the network within %d seconds.\n", TIMEOUT_S);
	}

exit:
	wifimanager_deinit();
	WMG_INFO("Exit sta mode simple demo\n");
	return -1;
}

/* get the mac for username */
int low_power_wifi_get_mac(char *mac)
{
	wmg_status_t state= WMG_STATUS_FAIL;
	wifi_sta_info_t sta_info;
	state = wifi_sta_get_info(&sta_info);
	if (state == WMG_STATUS_SUCCESS) {
		sprintf(mac, "%02X:%02X:%02X:%02X:%02X:%02X",
			sta_info.mac_addr[0], sta_info.mac_addr[1],
			sta_info.mac_addr[2], sta_info.mac_addr[3],
			sta_info.mac_addr[4], sta_info.mac_addr[5]);
		WMG_INFO("%s get mac success: %s\n", __FUNCTION__, mac);

	} else {
		WMG_ERROR("%s get mac error\n", __FUNCTION__);
	}
	return state;
}

int low_power_wifi_deinit(void)
{
	WMG_INFO("%s\n", __FUNCTION__);
	wifimanager_deinit();
	return 0;
}
