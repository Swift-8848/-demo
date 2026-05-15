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
#ifndef __TRANS_H
#define __TRANS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "log.h"
#include "websocket.h"

/**************************/
#define TRANS_DEBUG  0
#define TRANS_INFO   0

#if TRANS_DEBUG > 0
#define TRANS_LOGD(fmt, arg...) printf("[TRANS][DEBUG]"fmt, ##arg)
#else
#define TRANS_LOGD(fmt, arg...)
#endif

#if TRANS_INFO > 0
#define TRANS_LOGI(fmt, arg...) printf("[TRANS][INFO]"fmt, ##arg)
#else
#define TRANS_LOGI(fmt, arg...)
#endif

#define TRANS_LOGE(fmt, arg...) printf("[TRANS][ERROR]"fmt, ##arg)
/*************************/

/************************/
#define trans_malloc malloc
#define trans_free free
#define trans_memset memset
#define trans_memcpy memcpy
/************************/

enum trans_ret_code {
	TRANS_SUCCESS = 0,
	TRANS_ERROR = -1,
	TRANS_ERROR_MEM = -2,
};

typedef websocket_ctx_t ctx_t;
typedef websocket_session_t ses_t;

#ifndef NETWORK_PROTOCOL_TYPE
#define NETWORK_PROTOCOL_TYPE
typedef enum {
	WEBSOCKET,
	MQTT
} network_protocol_type;
#endif /* NETWORK_PROTOCOL_TYPE */

typedef struct {
	ctx_t *(*init)(void);
	int (*deinit)(ctx_t *ctx);
	ses_t *(*open)(ctx_t *ctx, const char *url, const char *ext_h, cb_set_t *cb_set, void *usr_data);
	int (*close)(ses_t *session);
	int (*write_text)(ses_t *session, const char *message);
	int (*write_bin)(ses_t *session, const uint8_t *data, size_t size);
	int (*read)(ses_t *session, uint8_t *recv_buffer, size_t read_bytes, uint8_t *type);
} trans_inf_t;

typedef struct {
	ctx_t *inf_ctx;
	trans_inf_t *inf;
	uint32_t reserve;
} trans_context_t;

typedef struct {
	trans_context_t *trans_ctx;
	ses_t *inf_sess;
	void *user_obj;
} trans_session_t;

trans_context_t *trans_init(network_protocol_type type);

int trans_deinit(trans_context_t *trans_ctx);

trans_session_t *trans_open(trans_context_t *trans_ctx, const char *url, const char *ext_h,
		cb_set_t *cb_set, void *usr_data);

int trans_close(trans_session_t *trans_sess);

int trans_write_text(trans_session_t *trans_sess, const char *message);

int trans_write_bin(trans_session_t *trans_sess, const uint8_t *data, size_t size);

int trans_read(trans_session_t *trans_sess, uint8_t *recv_buffer, size_t read_bytes, uint8_t *type);

int trans_set_userobj(trans_session_t *trans_sess, void *user_obj);

void *trans_get_userobj(trans_session_t *trans_sess);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __TRANS_H */

