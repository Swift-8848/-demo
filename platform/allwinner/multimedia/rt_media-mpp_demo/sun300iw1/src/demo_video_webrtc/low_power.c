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
#include <unistd.h>
#include <getopt.h>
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
#include <low_power.h>

const char *ctrl_name = "e907_rproc@43030000";
const char *ept_name = "rpmsg_lp";

struct rpmsg_ept_instance {
	int ept_id;
	int ept_fd;

	pthread_t heart_thread;
	int heart_thread_should_exit;
	uint32_t tx_seq;  // 消息序列号
};

struct rpmsg_ept_instance *eptdev = NULL;

// 发送通用消息
static int send_rpmsg_msg(uint8_t type, void *data, uint16_t data_len, uint32_t *seq)
{
	if (eptdev == NULL || eptdev->ept_fd < 0) {
		printf("[lp_rpmsg]: send_rpmsg_msg: eptdev not init\n");
		return -1;
	}

	struct lp_rpmsg_msg msg;
	memset(&msg, 0, sizeof(msg));

	// 填充消息头
	msg.header.type = type;
	msg.header.len = data_len < MAX_MSG_BODY_SIZE ? data_len : MAX_MSG_BODY_SIZE;
	msg.header.seq = ++eptdev->tx_seq;

	// 复制数据
	if (data != NULL && data_len > 0) {
		memcpy(msg.body.raw_data, data, msg.header.len);
	}

	// 保存序列号（如果需要）
	if (seq != NULL) {
		*seq = msg.header.seq;
	}

	printf("[lp_rpmsg]: send message: type=0x%x, len=%d, seq=%u\n",
		type, msg.header.len, msg.header.seq);

	// 发送消息
	int ret = write(eptdev->ept_fd, &msg, sizeof(msg.header) + msg.header.len);
	if (ret < 0) {
		printf("[lp_rpmsg]: %s:%d write file error=%s\n", __FUNCTION__, __LINE__, strerror(errno));
		if (errno == EPIPE) {
			printf("[lp_rpmsg]: %s ept has been removed\r\n", ept_name);
		}
		return -1;
	}
	return 0;
}

// 接收消息
static int recv_rpmsg_msg(struct lp_rpmsg_msg *msg, int timeout_ms)
{
	if (eptdev == NULL || eptdev->ept_fd < 0) {
		printf("[lp_rpmsg]: recv_rpmsg_msg: eptdev not init\n");
		return -1;
	}

	if (msg == NULL) {
		return -1;
	}

	// 设置超时
	struct pollfd fds;
	fds.fd = eptdev->ept_fd;
	fds.events = POLLIN;

	int ret = poll(&fds, 1, timeout_ms);
	if (ret < 0) {
		printf("[lp_rpmsg]: poll error: %s\n", strerror(errno));
		return -1;
	} else if (ret == 0) {
		printf("[lp_rpmsg]: poll timeout\n");
		return 0;
	}

	// 接收消息
	memset(msg, 0, sizeof(*msg));
	ret = read(eptdev->ept_fd, msg, sizeof(*msg));
	if (ret < 0) {
		printf("[lp_rpmsg]: %s read file error=%s.\r\n", __FUNCTION__, strerror(errno));
		if (errno == EPIPE) {
			printf("[lp_rpmsg]: %s ept has been removed\r\n", __FUNCTION__);
		}
		return -1;
	} else if (ret == 0) {
		// 连接关闭
		return 0;
	}

	// 检查消息长度
	if (ret < sizeof(struct msg_header)) {
		printf("[lp_rpmsg]: Received message too short: %d bytes\n", ret);
		return -1;
	}

	printf("[lp_rpmsg]: Received message: type=0x%x, len=%d, seq=%u\n",
		msg->header.type, msg->header.len, msg->header.seq);

	return ret;
}

// 等待指定序列号的确认消息
static int wait_for_ack(uint32_t seq, int timeout_ms)
{
	struct lp_rpmsg_msg msg;
	int ret;
	int start_time = time(NULL);
	int remaining_time = timeout_ms;

	while (remaining_time > 0) {
		ret = recv_rpmsg_msg(&msg, remaining_time);
		if (ret < 0) {
			return -1;
		} else if (ret == 0) {
			printf("[lp_rpmsg]: recv_rpmsg_msg timeout\n");
			return 0;
		}

		// 检查是否是确认消息且序列号匹配
		if (msg.header.type == MSG_TYPE_ACK && msg.header.seq == seq) {
			printf("[lp_rpmsg]: Received ACK for seq=%u, data=%u\n", seq, msg.body.ack_data);
			return msg.body.ack_data;  // 返回确认数据
		}

		// 更新剩余超时时间
		remaining_time = timeout_ms - (time(NULL) - start_time) * 1000;
		if (remaining_time < 0) remaining_time = 0;
	}

	return 0;  // 超时
}

// 发送心跳包
int send_heartbeat(void)
{
	uint8_t heart_data = 1;  // 心跳数据
	uint32_t seq;

	int ret = send_rpmsg_msg(MSG_TYPE_HEARTBEAT, &heart_data, sizeof(heart_data), &seq);
	if (ret < 0) {
		return -1;
	}

	// 等待确认
	return wait_for_ack(seq, 1000);
}

// 发送休眠前通知（包含服务器信息）
int send_pre_sleep_notification(struct server_info *info)
{
	if (info == NULL) {
		printf("[lp_rpmsg]: send_pre_sleep_notification: info is NULL\n");
		return -1;
	}

	uint32_t seq;
	int ret = send_rpmsg_msg(MSG_TYPE_PRE_SLEEP, info, sizeof(*info), &seq);
	if (ret < 0) {
		return -1;
	}

	// 等待确认
	return wait_for_ack(seq, 1000);
}

// 发送唤醒确认请求
int send_wakeup_confirm(void)
{
	uint32_t seq;
	int ret = send_rpmsg_msg(MSG_TYPE_WAKEUP_CONFIRM, NULL, 0, &seq);
	if (ret < 0) {
		return -1;
	}

	// 等待确认
	return wait_for_ack(seq, 1000);
}

// 请求保活状态
int request_keepalive_status(void)
{
	uint32_t seq;
	int ret = send_rpmsg_msg(MSG_TYPE_KEEPALIVE_STATUS, NULL, 0, &seq);
	if (ret < 0) {
		return -1;
	}

	// 等待保活状态响应
	struct lp_rpmsg_msg msg;
	ret = recv_rpmsg_msg(&msg, 1000);
	if (ret < 0) {
		return -1;
	} else if (ret == 0) {
		return -1;
	}

	// 检查是否是保活状态消息
	if (msg.header.type == MSG_TYPE_KEEPALIVE_STATUS) {
		return msg.body.keepalive_status;
	}

	return -1;
}

static void *rpmsg_heart_thread(void *arg)
{
	printf("Run rpmsg_heart_thread\n");
	struct rpmsg_ept_instance *eptdev = (struct rpmsg_ept_instance *)arg;
	int ret = -1;

	while (1) {
		// 使用 poll 监听 ept_fd 的关闭事件，实现快速退出
		struct pollfd pfd = {
			.fd     = eptdev->ept_fd,
			.events = POLLERR | POLLHUP,
		};

		// 10 秒超时，期间若收到退出标志或 fd 异常则立即跳出
		int poll_ret = poll(&pfd, 1, 10000);
		if (poll_ret < 0) {
			printf("[lp_rpmsg]: heart thread poll error: %s\n", strerror(errno));
			break;
		}
		if (eptdev->heart_thread_should_exit || (pfd.revents & (POLLERR | POLLHUP))) {
			printf("[lp_rpmsg]: heart thread break now\n");
			break;
		}

		ret = send_heartbeat();
		if (ret > 0) {
			printf("send_heartbeat success\n");
		} else if (ret == 0) {
			printf("send_heartbeat timeout\n");
		} else {
			printf("send_heartbeat failed\n");
		}
	}
	printf("[lp_rpmsg]: heart thread pthread_exit\n");
	pthread_exit(NULL);
}
int fast_ipc_rpmsg_init(void)
{
	int ept_id = -1;
	int ept_fd = -1;
	int ret = 0;
	char ept_file_path[64];

	ret = rpmsg_alloc_ept(ctrl_name, ept_name);
	if (ret < 0) {
		printf("[lp_rpmsg]: rpmsg_alloc_ept for ept %s (%s) failed\n", ept_name, ctrl_name);
		ret = -1;
		goto out;
	}
	ept_id = ret;

	snprintf(ept_file_path, sizeof(ept_file_path),
		"/dev/rpmsg%d", ept_id);
	ept_fd = open(ept_file_path, O_RDWR);
	if (ept_fd < 0) {
		printf("[lp_rpmsg]: open %s failed\r\n", ept_file_path);
		goto free_ept;
	}

	eptdev = malloc(sizeof(*eptdev));
	if (!eptdev) {
		printf("[lp_rpmsg]: malloc eptdev for rpmsg%d failed\r\n", ept_id);
		ret = -ENOMEM;
		goto close_ept;
	}
	memset(eptdev, 0, sizeof(*eptdev));

	eptdev->ept_id = ept_id;
	eptdev->ept_fd = ept_fd;
	eptdev->tx_seq = 0;  // 初始化序列号

	ret = pthread_create(&eptdev->heart_thread, NULL,
		rpmsg_heart_thread, eptdev);
	if (ret != 0) {
		printf("rpmsg%d rpmsg_heart_thread create failed\n", ept_id);
		ret = -1;
		goto free_eptdev;
	}

	ret = send_wakeup_confirm();  //应用一起来先发一包表示已唤醒
	if (ret < 0) {
		printf("[lp_rpmsg]: send MSG_TYPE_WAKEUP_CONFIRM failed\n");
	}
	return 0;

free_eptdev:
	free(eptdev);
close_ept:
	close(ept_fd);
free_ept:
	ret = rpmsg_free_ept(ctrl_name, ept_id);
	if (ret) {
		printf("[lp_rpmsg]: rpmsg_free_ept for /dev/rpmsg%d (%s) failed\n", ept_id, ctrl_name);
		ret = -1;
	}
out:
	return ret;
}

int low_power_is_keep_alive(void)
{
	if (eptdev == NULL) {
		printf("[lp_rpmsg]:%s eptdev is NULL\n", __FUNCTION__);
		return 0;
	}

	int status = request_keepalive_status();
	if (status >= 0) {
		return status;
	}
	return -1;
}

// 休眠前准备（发送服务器信息给小核）
int prepare_for_sleep(struct server_info *server_info)
{
	if (server_info == NULL) {
		printf("[lp_rpmsg]: prepare_for_sleep: server_info is NULL\n");
		return -1;
	}

	// 发送休眠前通知
	int ret = send_pre_sleep_notification(server_info);
	if (ret <= 0) {
		printf("[lp_rpmsg]: Failed to send pre-sleep notification\n");
		return -1;
	}

	printf("[lp_rpmsg]: Pre-sleep preparation completed\n");
	return 0;
}

// 唤醒后处理（发送心跳包给小核）
int handle_after_wakeup(void)
{
	// 发送心跳包
	int ret = send_heartbeat();
	if (ret <= 0) {
		printf("[lp_rpmsg]: Failed to send heartbeat after wakeup\n");
		return -1;
	}

	printf("[lp_rpmsg]: After-wakeup handling completed\n");
	return 0;
}

void enter_ultra_standby(void)
{
	// system("echo 8 > /proc/sys/kernel/printk;");
	// system("echo N > /sys/module/printk/parameters/console_suspend;");
	// system("echo Y > /sys/module/kernel/parameters/initcall_debug;");
	// system("echo 1 > /sys/power/pm_debug_messages;");
	// system("echo mem > /sys/power/state;");

	system("echo 1 > /sys/class/ae350_standby/use_ultra_standby;");
	// system("echo 5000 > /sys/class/ae350_standby/time_to_wakeup_ms;");
	system("poweroff;");
}

int fast_ipc_rpmsg_deinit(void)
{
	if (eptdev == NULL) {
		printf("[lp_rpmsg]:%s eptdev is NULL\n", __FUNCTION__);
		return 0;
	}
	eptdev->heart_thread_should_exit = 1;
	printf("close eptdev->ept_fd\n");
	close(eptdev->ept_fd);
	int ret = -1;
	ret = rpmsg_free_ept(ctrl_name, eptdev->ept_id);
	if (ret) {
		printf("[lp_rpmsg]: rpmsg_free_ept for /dev/rpmsg%d (%s) failed\n", eptdev->ept_id, ctrl_name);
		ret = -1;
	}
	free(eptdev);
	printf("[lp_rpmsg]: Delete rpmsg endpoint file: /dev/rpmsg%d\n", eptdev->ept_id);
	return ret;
}
