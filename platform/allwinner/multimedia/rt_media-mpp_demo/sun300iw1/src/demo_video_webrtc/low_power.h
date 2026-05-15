/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY'S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS'SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY'S TECHNOLOGY.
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

#ifndef LOW_POWER_H
#define LOW_POWER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 消息类型定义 */
enum msg_type {
	MSG_TYPE_HEARTBEAT = 0,  // 心跳包
	MSG_TYPE_PRE_SLEEP,  // 休眠前通知
	MSG_TYPE_PRE_SLEEP_ACK,  // 允许休眠
	MSG_TYPE_WAKEUP_CONFIRM ,  // 唤醒确认
	MSG_TYPE_KEEPALIVE_STATUS,  // 保活状态
	MSG_TYPE_NORMAL_MSG,  // 通用信息
	MSG_TYPE_ERROR,  // 错误报告
	MSG_TYPE_ACK,  // 确认响应
	MSG_MAX
};

// 服务器信息结构体
#define MAX_SERVER_INFO_LEN 64
struct server_info {
    uint32_t ip;        // 服务器IP地址
    uint16_t port;      // 服务器端口
    uint8_t mac[6];     // MAC地址
    char extra_info[MAX_SERVER_INFO_LEN]; // 额外信息
};

// 消息头结构体
struct msg_header {
    uint8_t type;       // 消息类型
    uint16_t len;       // 消息体长度
    uint32_t seq;       // 消息序列号
};

// 通用消息结构体
#define MAX_MSG_BODY_SIZE 256
struct lp_rpmsg_msg {
    struct msg_header header;             // 消息头
    union {
        uint8_t heart_data;               // 心跳数据
        struct server_info server_info;   // 服务器信息
        uint8_t keepalive_status;         // 保活状态
        uint32_t error_code;              // 错误码
        uint8_t ack_data;                 // 确认数据
        uint8_t raw_data[MAX_MSG_BODY_SIZE]; // 原始数据缓冲区
    } body;
};

// 初始化RPMSG
int fast_ipc_rpmsg_init(void);

// 反初始化RPMSG
int fast_ipc_rpmsg_deinit(void);

// 检查保活状态
int low_power_is_keep_alive(void);

// 发送心跳包
int send_heartbeat(void);

// 发送休眠前通知（包含服务器信息）
int send_pre_sleep_notification(struct server_info *info);

// 发送唤醒确认请求
int send_wakeup_confirm(void);

// 请求保活状态
int request_keepalive_status(void);

// 休眠前准备（发送服务器信息给小核）
int prepare_for_sleep(struct server_info *server_info);

// 唤醒后处理（发送心跳包给小核）
int handle_after_wakeup(void);

// 进入超低待机
void enter_ultra_standby(void);

#ifdef __cplusplus
}
#endif

#endif /* LOW_POWER_H */
