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
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>
#include "peer.h"
#include "wifi.h"
#include "fast_ipc.h"
#include "aw_log.h"
#include "low_power.h"

volatile int g_interrupted = 0;
PeerConnection *g_pc = NULL;
volatile PeerConnectionState g_state;

extern int low_power_is_keep_alive(void);
extern int fast_ipc_rpmsg_deinit(void);
extern void enter_ultra_standby(void);
extern int low_power_wifi_get_mac(char *mac);

#ifdef WEBRTC_AI_LM
int fast_ipc_ai_lm_output_handle(char *token, void *user_data)
{
	printf("%s", token);
	peer_connection_datachannel_send(g_pc, token, strlen(token));
	fflush(stdout);
	return 0;
}
#endif /* WEBRTC_AI_LM */

static void onconnectionstatechange(PeerConnectionState state, void *data)
{
	printf("state is changed: %s\n", peer_connection_state_to_string(state));
	if (g_state == PEER_CONNECTION_COMPLETED && state == PEER_CONNECTION_CLOSED)
		g_interrupted = 1;  //goto ultra stadby when web close
	g_state = state;

}

static void onopen(void *user_data)
{
}

static void onclose(void *user_data)
{
}

static void onmessage(char *msg, size_t len, void *user_data, uint16_t sid)
{
	printf("on message: %d %.*s", sid, (int)len, msg);

	if (strncmp(msg, "ping", 4) == 0) {
		printf(", send pong\n");
		peer_connection_datachannel_send(g_pc, "pong", 4);
	}
#ifdef WEBRTC_AI_LM
	else if (strstr(msg, "ai_message")) {
		if (fast_ipc_ai_lm_proc(msg)) printf("fast_ipc_ai_lm_proc error\n");
	}
#endif /* WEBRTC_AI_LM */
}

static void signal_handler(int signal)
{
	printf("signal_handler get %d\n", signal);
	switch (signal) {
	case SIGTERM:
	case SIGKILL:
	case SIGINT:
	case SIGSEGV:
		printf("STOP program now!\n");
		g_interrupted = 1;
		break;
	default:
		printf("Signal %d occurred, do nothing\n", signal);
		break;
	}
}

#if 0
static void *peer_singaling_task(void *data)
{
	pthread_setname_np(pthread_self(), "singaling");
	while (!g_interrupted) {
		peer_signaling_loop();
		usleep(1000);
	}

	pthread_exit(NULL);
}
#endif
static void *peer_connection_task(void *data)
{
	pthread_setname_np(pthread_self(), "peer connection");
	while (!g_interrupted) {
		peer_connection_loop(g_pc);
		usleep(1000);
	}

	pthread_exit(NULL);
}

static uint64_t get_timestamp()
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

int fast_push_stream_cb(unsigned char *buffer, unsigned int len)
{
	if (g_state == PEER_CONNECTION_COMPLETED) {
		peer_connection_send_video(g_pc, buffer, len);
	}
	return 0;
}

AW_LOG_LEVEL_TYPE gAWGlobalLogLevel = AW_LOG_LEVEL_WARN;

void demo_SetLogLevel(AW_LOG_LEVEL_TYPE elogLevel)
{
	gAWGlobalLogLevel = elogLevel;
}

int main(int argc, char *argv[])
{
	demo_SetLogLevel(AW_LOG_LEVEL_WARN);
	uint64_t curr_time, video_time, audio_time;
	uint8_t buf[102400];
	int size;

	pthread_t peer_singaling_thread;
	pthread_t peer_connection_thread;

	if (argc < 2) {
		printf("Usage: %s <device_id> -path <mpp config>\n", argv[0]);
		return -1;
	}

	struct sigaction act;
	act.sa_handler = signal_handler;
	sigemptyset(&act.sa_mask);
	act.sa_flags = 0;

	if (sigaction(SIGTERM, &act, NULL) < 0)
		printf("install SIGTERM signal error\n");
	if (sigaction(SIGKILL, &act, NULL) < 0)
		printf("install SIGKILL signal error\n");
	if (sigaction(SIGINT, &act, NULL) < 0)
		printf("install SIGINT signal error\n");
	if (sigaction(SIGABRT, &act, NULL) < 0)
		printf("install SIGABRT signal error\n");
	if (sigaction(SIGSEGV, &act, NULL) < 0)
		printf("install SIGSEGV signal error\n");

	char *tmp_client_id = argv[1];

	if (argc > 1) {
		for (int i = 1; i < argc; i++) {
			argv[i] = argv[i + 1];
		}
		argc--;
	}

	if (fast_ipc_init(argc, argv)) {
		printf("smart mpp init failed\n");
		return -1;
	}

	if (wifi_auto_connect() != 0) {
		printf("Not network, fast ipc deinit.\n");
		fast_ipc_deinit();
		return -1;
	}

	/* NTP time */
	extern int get_ntp_time(void);
	if (!get_ntp_time()) {
		printf("Update NTP time success\n");
	} else {
		printf("Update NTP time error, use default time\n");
	}

	PeerConfiguration config = {
		.ice_servers = {
			{
				.urls = "stun:rtpeer.allwinnertech.com:3478",
			},
		},
		.datachannel = DATA_CHANNEL_STRING,
		.video_codec = CODEC_H264,
		.audio_codec = CODEC_PCMA
	};

	char mac_addr[32] = { 0 };
	if (low_power_wifi_get_mac(mac_addr) != 0) {
		printf("Can't get mac, use default username\n");
		sprintf(mac_addr, "default_username");
	}
	ServiceConfiguration service_config = {
		.mqtt_url = "rtpeer.allwinnertech.com",
		.mqtt_port = 8883,
		.client_id = tmp_client_id,
		.http_url = "",
		.http_port = 443,
		.username = mac_addr,
		.password = "Aa123456",
		.pc = NULL
	};
	printf("open ./demo_video_webrtc.html, use deviceId:%s\n",
		service_config.client_id);

	peer_init();
	g_pc = peer_connection_create(&config);
	peer_connection_oniceconnectionstatechange(g_pc, onconnectionstatechange);
	peer_connection_ondatachannel(g_pc, onmessage, onopen, onclose);

	service_config.pc = g_pc;
	peer_signaling_set_config(&service_config);
	peer_signaling_join_channel();

	fast_ipc_register_stream_cb(fast_push_stream_cb);

	pthread_create(&peer_connection_thread, NULL, peer_connection_task, NULL);

	while (!g_interrupted) {
		peer_signaling_loop();
		usleep(100000);
	}

	peer_signaling_leave_channel();

	pthread_join(peer_connection_thread, NULL);

	fast_ipc_deinit();
	peer_connection_destroy(g_pc);

	peer_deinit();
	low_power_wifi_deinit();

	/* Only for tcp low power keepalive demo
	 * 1. Use `mrtos menuconfig` and open CONFIG_COMPONENTS_LOW_POWER_APP_WITH_CPUX
	 * 2. Uncomment the following
	 */
	/* struct server_info server_info_msg = {
		.port = 3001,
		.extra_info = "rtpeer.allwinnertech.com",
	};
	prepare_for_sleep(&server_info_msg); */

	while (low_power_is_keep_alive() <= 0) {
		sleep(1);
	}

	fast_ipc_rpmsg_deinit();
	enter_ultra_standby();
	return 0;
}
