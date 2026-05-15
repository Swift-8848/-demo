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
#include <pthread.h>
#include <wifimg.h>
#include <wifi_log.h>
#include <linkd.h>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include "scan.h"
#include <signal.h>

#define PORT_DEFAULT 8066

struct soft_ap_resource {
	int fd;
	char ssid[SSID_MAX_LEN];
	char psk[PSK_MAX_LEN];
};

void thread_softap_signal_handler(int sig)
{
	WMG_INFO("--- get softap sig ---\n");
}

void *_softap_mode_main_loop(void *arg)
{
	pthread_detach(pthread_self());
	WMG_INFO("support softap mode config net(%lu)\n", pthread_self());

	/* The network distribution mode is turned on to respond to the SIGUSR1 signal */
	sigset_t set;
	sigemptyset(&set);
	sigaddset(&set, SIGUSR1);
	pthread_sigmask(SIG_UNBLOCK, &set, NULL);
	signal(SIGUSR1, thread_softap_signal_handler);

	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	int wait_second = main_loop_para->wait_second;

	// char ssid_buf[SSID_MAX_LEN] = "Aw-wifimg-Test";
	// char psk_buf[PSK_MAX_LEN] = "aw123456";
	wifi_linkd_result_t linkd_result;

	struct soft_ap_resource resource = {
		.fd = -1,
		.ssid = {0},
		.psk = {0},
	};

	int port = PORT_DEFAULT;

	struct sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);

	addr.sin_addr.s_addr = htonl(INADDR_ANY);

	int sock;
	if((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
		WMG_ERROR("*****socket error!*****\n");
		WMG_ERROR("*****%s *****\n",strerror(errno));
		main_loop_para->result_cb(NULL, pthread_self());
		return NULL;
	}else{
		WMG_INFO("*****socket success port:%d.*****\n", port);
		resource.fd = sock;
	}

	if(bind(sock, (struct sockaddr *)&addr, sizeof(addr))< 0){
		WMG_ERROR("*****bind error!*****\n");
		WMG_ERROR("*****%s *****\n", strerror(errno));
		main_loop_para->result_cb(NULL, pthread_self());
		goto soket_end;
	}else{
		WMG_INFO("bind success.\n");
	}

	//receive usr app ssid information
	char buff[512];
	struct sockaddr_in clientAddr;
	int len = sizeof(clientAddr);
	int sock_ret;
	struct timeval tv;

	if(wait_second <= 0) {
		wait_second = DEFAULT_SECOND;
	}
	tv.tv_sec = wait_second;
	tv.tv_usec = 0;
	if(setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
		WMG_ERROR("setsockopt failed");
		main_loop_para->result_cb(NULL, pthread_self());
		goto soket_end;
	} else {
		WMG_INFO("set sockopt timeout %d second\n",wait_second);
	}

	while(1) {
		WMG_INFO("recvfrom...\n");
		sock_ret = recvfrom(sock, buff, 511, 0, (struct sockaddr *)&clientAddr, (socklen_t *)&len);
		if(sock_ret > 0){
			WMG_INFO("*** recvfrom success: %s ***\n", buff);
			break;
		} else if(errno == EWOULDBLOCK || errno == EAGAIN) {
			WMG_WARNG("*** recvfrom timeout ***\n");
			main_loop_para->result_cb(NULL, pthread_self());
			goto soket_end;
		} else if(errno == EINTR) {
			WMG_WARNG("*** get EINTR, exit now ***\n");
			main_loop_para->result_cb(NULL, pthread_self());
			goto soket_end;
		} else {
			WMG_WARNG("*** recvfrom error:%d ***\n", errno);
			main_loop_para->result_cb(NULL, pthread_self());
			goto soket_end;
		}
	}

	//feedback message to usr app
	char buff_confirm[3];
	strcpy(buff_confirm,"OK");
	while(1) {
		sock_ret = sendto(sock, buff_confirm, sock_ret, 0, (struct sockaddr *)&clientAddr, sizeof(clientAddr));
		if(sock_ret > 0){
			WMG_DEBUG("sendto success.\n");
			break;
		}
	}

	//Analyze usr app information
	char *p =NULL;

	int ssid_len = strstr(buff, "::Password::")-buff-8;
	if(ssid_len > SSID_MAX_LEN){
		WMG_ERROR("ssid_len(%d) is longer than ssid_buf(%d)\n", ssid_len, SSID_MAX_LEN);
		main_loop_para->result_cb(NULL, pthread_self());
		goto soket_end;
	}
	if((p = strstr(buff, "::SSID::")) != NULL){
		p += strlen("::SSID::");
		if(*p){
			if(strstr(p, "::Password::") != NULL){
				strncpy(resource.ssid, p, ssid_len);
			}
		}
	}
	WMG_INFO("softap get ssid:%s\n",resource.ssid);

	int password_len = strstr(buff, "::End::") - strstr(buff, "::Password::") - 12;
	if(password_len > PSK_MAX_LEN){
		WMG_ERROR("password_len(%d) is longer than psk_buf(%d)\n", password_len, PSK_MAX_LEN);
		main_loop_para->result_cb(NULL, pthread_self());
		goto soket_end;
	}
	if((p = strstr(buff, "::Password::")) != NULL){
		p += strlen("::Password::");
		if(*p){
			if(strstr(p, "::End::") != NULL){
				strncpy(resource.psk, p, password_len);
			}
		}
	}
	WMG_INFO("softap get psk:%s\n",resource.psk);

	linkd_result.ssid = resource.ssid;
	linkd_result.psk = resource.psk;
	main_loop_para->result_cb(&linkd_result, pthread_self());

soket_end:
	if(resource.fd != -1) {
		close(resource.fd);
		resource.fd = -1;
	}
	WMG_INFO("exit softap mode config net(%lu)\n", pthread_self());
	return NULL;
}
