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
#ifndef __WEBSOCK_H
#define __WEBSOCK_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "librws.h"
#include "queue.h"
#include "log.h"

#define WEBS_QUEUE_SIZE 256

/**************************/
#define WEBS_DEBUG  0
#define WEBS_INFO   0

#if WEBS_DEBUG > 0
#define WEBS_LOGD(fmt, arg...) printf("[WEBSOCKET][DEBUG]"fmt, ##arg)
#else
#define WEBS_LOGD(fmt, arg...)
#endif

#if WEBS_INFO > 0
#define WEBS_LOGI(fmt, arg...) printf("[WEBSOCKET][INFO]"fmt, ##arg)
#else
#define WEBS_LOGI(fmt, arg...)
#endif

#define WEBS_LOGE(fmt, arg...) printf("[WEBSOCKET][ERROR]"fmt, ##arg)
/*************************/

/************************/
#define websocket_malloc malloc
#define websocket_free free
#define websocket_memset memset
#define websocket_memcpy memcpy
/************************/

enum websocket_ret_code {
	WEBS_SUCCESS = 0,
	WEBS_ERROR = -1,
	WEBS_ERROR_MEM = -2,
};

enum websocket_data_type {
	TEXT,
	BIN
};

typedef struct {
	void (*recvd_cb)(void *usr_data, const uint8_t *data, size_t size, uint8_t type, int is_finished);
	void (*connected_cb)(void *usr_data);
	void (*disconnected_cb)(void *usr_data);
} cb_set_t;

typedef struct {
	char type;
	char *data_ptr;
	size_t data_size;
	size_t offset;
	char *copy_ptr;
} data_t;

typedef struct {
	uint32_t reserve;
} websocket_ctx_t;

typedef struct {
	websocket_ctx_t *ctx;
	void *net_conn;
	cb_set_t *cb_set;
	void *usr_data;
	struct queue *webs_queue;
	char url[128];
	char ext_head[256];
} websocket_session_t;

websocket_ctx_t *websocket_init(void);

int websocket_deinit(websocket_ctx_t *ctx);

websocket_session_t *websocket_open(websocket_ctx_t *webs_ctx, const char *url, 
		const char *ext_h, cb_set_t *cb_set, void *usr_data);

int websocket_close(websocket_session_t *session);

int websocket_write_text(websocket_session_t *session, const char *message);

int websocket_write_bin(websocket_session_t *session, const uint8_t *data, size_t size);

int websocket_read(websocket_session_t *webs_sess, uint8_t *recv_buffer, size_t read_bytes, uint8_t *type);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __WEBSOCK_H */
