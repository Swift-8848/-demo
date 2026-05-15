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
#include <unistd.h>
#include <getopt.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <poll.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <pthread.h>

#include <librpmsg.h>

#define REMOTEPROC_NAME "e907_rproc@1a00000"
#define SYSCTRL_RPMSG_SERVICE_NAME "sunxi,rpmsg_sysctrl"

#define POLL_RECV

enum {
	CMD_REBOOT_RISCV = 0x1,
	CMD_REBOOT_ARM = 0x2,
	CMD_SHUTDOWN_ARM_APP = 0x3,
	ACK_SHUTDOWN_ARM_APP = 0xf3,
};

struct rpmsg_ept_instance *eptdev;

struct rpmsg_ept_instance {
	int ept_id;
	int ept_fd;

	pthread_t recv_thread;
	volatile int should_exit;
	volatile int is_paused;
};

static void delay_ms(uint32_t t)
{
	struct timeval d;

	d.tv_sec = t / 1000;
	d.tv_usec = (t % 1000) * 1000;

	select(0, NULL, NULL, NULL, &d);
}

static int sysctrl_rpmsg_rx_cmd_handle(uint8_t *data, int data_length)
{
	int ret = 0;
	char name[64];
	int count = 0;

	/* data[0]: cmd */
	switch(data[0]) {
		case CMD_REBOOT_RISCV:
			/* free ept */
			close(eptdev->ept_fd);
			rpmsg_free_ept(REMOTEPROC_NAME, eptdev->ept_id);
			delay_ms(100);
			ret = system("echo stop > /sys/class/remoteproc/remoteproc0/state");
			delay_ms(200);
			ret = system("echo start > /sys/class/remoteproc/remoteproc0/state");
			delay_ms(200);
			/* wait for riscv boot complete */
			snprintf(name, sizeof(name), "/dev/rpmsg_ctrl-%s", REMOTEPROC_NAME);
			count = 0;
			while(1) {
				if (access(name, F_OK) == 0)
					break;
				count++;
				delay_ms(200);
				if (count > 10) {
					ret = -1;
					break;
				}
			}
			if (ret == 0) {
				eptdev->ept_id = rpmsg_alloc_ept(REMOTEPROC_NAME, SYSCTRL_RPMSG_SERVICE_NAME);
				if (eptdev->ept_id < 0) {
					printf("rpmsg_alloc_ept for ept %s (%s) failed\n", SYSCTRL_RPMSG_SERVICE_NAME, REMOTEPROC_NAME);
				}
				snprintf(name, sizeof(name), "/dev/rpmsg%d", eptdev->ept_id);
				count = 0;
				ret = 0;
				while(1) {
					if (access(name, F_OK) == 0)
						break;
					count++;
					delay_ms(200);
					if (count > 10) {
						ret = -1;
						break;
					}
				}
				if (ret == 0) {
					eptdev->ept_fd = open(name, O_RDWR | O_CLOEXEC);
					if (eptdev->ept_fd < 0) {
						printf(" %s open %s failed\n", __func__, name);
					}
				} else
					printf(" %s there is no %s\n", __func__, name);
			} else
				printf(" reboot riscv failed\n");
			break;
		case CMD_REBOOT_ARM:
			ret = system("reboot");
			break;
		case CMD_SHUTDOWN_ARM_APP:
			break;
		default:
			break;
	}

	return ret;
}

static void *rpmsg_recv_thread(void *arg)
{
	struct rpmsg_ept_instance *eptdev = arg;
	uint8_t rx_buf[RPMSG_DELIVERY_PERF_DATA_LEN + RPMSG_DATA_MAX_LEN];
	char name[64];
	int ret;

#ifdef POLL_RECV
	struct pollfd poll_fds[1] = {
		{
			.fd = eptdev->ept_fd,
			.events = POLLIN,
		}
	};
#endif

	snprintf(name, sizeof(name), "rpmsg%d", eptdev->ept_id);
	printf("%s recv_thread start.\r\n", name);

	while (1) {
		if (eptdev->should_exit)
			break;

#ifdef POLL_RECV
		poll_fds[0].fd = eptdev->ept_fd;
		poll_fds[0].events = POLLIN;
		ret = poll(poll_fds, 1, 1000);
		if (ret < 0) {
			if (errno == EINTR) {
				printf("ept %s: signal occurred\n", name);
				break;
			} else {
				printf("ept %s: poll error (%s)\n", name, strerror(errno));
				continue;
			}
		} else if (ret == 0) { /* timeout */
			if (eptdev->should_exit) {
				break;
			} else {
				//printf("polling /dev/%s timeout.\r\n", name);
				continue;
			}
		}
#endif

		ret = read(eptdev->ept_fd, rx_buf, sizeof(rx_buf));
		if (ret < 0) {
			printf("%s read file error=%s.\r\n", name, strerror(errno));
			if (errno == EPIPE) {
				printf("%s ept has been removed\r\n", name);
				break;
			}
			continue;
		}

		sysctrl_rpmsg_rx_cmd_handle(rx_buf, ret);
	}

	printf("%s recv_thread exit.\r\n", name);
	pthread_exit(NULL);
}

static void when_signal(int sig)
{
	switch (sig) {
	case SIGINT:
		printf("SIGIN occurred, stop\n");
		eptdev->should_exit = 1;
		break;
	default:
		printf("Signal %d occurred, do nothing\n", sig);
		break;
	}
}

int main(int argc, char *argv[])
{
	int ret = 0;
	const char *ept_name = NULL;
	int ept_id = -1;
	long tx_len = 32;
	char ept_file_path[64];
	uint8_t send_buf[RPMSG_DATA_MAX_LEN];
	unsigned long send_cnt = 0;
	unsigned long send_bytes = 0;

	ret = rpmsg_alloc_ept(REMOTEPROC_NAME, SYSCTRL_RPMSG_SERVICE_NAME);
	if (ret < 0) {
		printf("rpmsg_alloc_ept for ept %s (%s) failed\n", SYSCTRL_RPMSG_SERVICE_NAME, REMOTEPROC_NAME);
		ret = -1;
		goto out;
	}
	ept_id = ret;

	eptdev = malloc(sizeof(*eptdev));
	if (!eptdev) {
		printf("malloc eptdev for rpmsg%d(%s) failed\r\n", ept_id, SYSCTRL_RPMSG_SERVICE_NAME);
		ret = -ENOMEM;
		goto free_ept;
	}
	memset(eptdev, 0, sizeof(*eptdev));
	eptdev->ept_id = ept_id;

	snprintf(ept_file_path, sizeof(ept_file_path),
				"/dev/rpmsg%d", ept_id);
	if (access(ept_file_path, F_OK) != 0)
		delay_ms(200);
	eptdev->ept_fd = open(ept_file_path, O_RDWR | O_CLOEXEC);
	if (eptdev->ept_fd < 0) {
		printf("open %s failed\r\n", ept_file_path);
		goto free_eptdev;
	}

	ret = pthread_create(&eptdev->recv_thread, NULL,
			rpmsg_recv_thread, eptdev);
	if (ret != 0) {
		printf("rpmsg%d recv_thread create failed\n", ept_id);
		ret = -1;
		goto close_ept;
	}

	signal(SIGINT, when_signal);

	while (1) {
		if (eptdev->should_exit)
			break;
		delay_ms(1000);
#if 0
		ret = write(eptdev->ept_fd, send_buf, tx_len);
		if (ret < 0) {
			printf("%s write file error=%s\n", &ept_file_path[5], strerror(errno));
			if (errno == EPIPE) {
				printf("%s ept has been removed\r\n", &ept_file_path[5]);
				break;
			}
			goto close_thread;
		}

		send_cnt++;
		send_bytes += ret;


		if (eptdev->should_exit)
			break;
#endif
	}

close_thread:
	eptdev->should_exit = 1;
	pthread_join(eptdev->recv_thread, NULL);
close_ept:
	close(eptdev->ept_fd);
free_eptdev:
	free(eptdev);
free_ept:
	ret = rpmsg_free_ept(REMOTEPROC_NAME, ept_id);
	if (ret) {
		printf("rpmsg_free_ept for /dev/rpmsg%d (%s) failed\n", ept_id, REMOTEPROC_NAME);
		ret = -1;
		goto out;
	}
	ret = 0;
	printf("Delete rpmsg endpoint file: /dev/rpmsg%d\n", ept_id);
out:
	return ret;
}
