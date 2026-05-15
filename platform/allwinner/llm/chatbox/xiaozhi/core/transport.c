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
#include "transport.h"

#define _weak __attribute__((weak))

_weak ctx_t *websocket_init(void) { return NULL;};
_weak int	websocket_deinit(ctx_t *ctx) { return 0;};
_weak ses_t *websocket_open(ctx_t *ctx, const char *url, const char *ext_h, cb_set_t *cb_set, void *usr_data) {return NULL;};
_weak int	websocket_close(ses_t *session) { return 0;};
_weak int	websocket_write_text(ses_t *session, const char *message) { return 0;};
_weak int	websocket_write_bin(ses_t *session, const uint8_t *data, size_t size) { return 0;};
_weak int	websocket_read(ses_t *session, uint8_t *recv_buffer, size_t read_bytes, uint8_t *type) { return 0;};

_weak ctx_t *mqtt_init(void) { return NULL;};
_weak int	mqtt_deinit(ctx_t *ctx) { return 0;};
_weak ses_t *mqtt_open(ctx_t *ctx, const char *url, const char *ext_h, cb_set_t *cb_set, void *usr_data) { return NULL;};
_weak int	mqtt_close(ses_t *session) { return 0;};
_weak int	mqtt_write_text(ses_t *session, const char *message) { return 0;};
_weak int	mqtt_write_bin(ses_t *session, const uint8_t *data, size_t size) { return 0;};
_weak int	mqtt_read(ses_t *session, uint8_t *recv_buffer, size_t read_bytes, uint8_t *type) { return 0;};

static trans_inf_t websocket_opts = {
	.init		=	websocket_init,
	.deinit		=	websocket_deinit,
	.open		=	websocket_open,
	.close		=	websocket_close,
	.read		=	websocket_read,
	.write_bin	=	websocket_write_bin,
	.write_text =	websocket_write_text,
};

static trans_inf_t mqtt_opts = {
	.init		=	mqtt_init,
	.deinit		=	mqtt_deinit,
	.open		=	mqtt_open,
	.close		=	mqtt_close,
	.read		=	mqtt_read,
	.write_bin	=	mqtt_write_bin,
	.write_text =	mqtt_write_text,
};

trans_context_t *trans_init(network_protocol_type type)
{
	trans_context_t *trans_ctx = 
		(trans_context_t *)trans_malloc(sizeof(trans_context_t));

	if (trans_ctx == NULL) {
		TRANS_LOGE("malloc(%d) failed.\n", sizeof(trans_context_t));
		return NULL;
	}

	trans_memset(trans_ctx, 0, sizeof(trans_context_t));

	switch (type) {
		case WEBSOCKET: trans_ctx->inf = &websocket_opts;	break;
		case MQTT:		trans_ctx->inf = &mqtt_opts;		break;
		default:		trans_ctx->inf = &websocket_opts;	break;
	}

	if (trans_ctx->inf->init) {
		ctx_t *ctx = trans_ctx->inf->init();

		if (ctx)
			trans_ctx->inf_ctx = ctx;
		else
			goto exit0;
	} else
		goto exit0;

	return trans_ctx;
exit0:
	trans_free(trans_ctx);
	return NULL;
}

int trans_deinit(trans_context_t *trans_ctx)
{
	if (trans_ctx == NULL)
		return TRANS_ERROR;

	if (trans_ctx->inf->deinit) {
		trans_ctx->inf->deinit(trans_ctx->inf_ctx);
		trans_ctx->inf_ctx = NULL;
	}

	trans_free(trans_ctx);

	return TRANS_SUCCESS;
}

trans_session_t *trans_open(trans_context_t *trans_ctx, const char *url, const char *ext_h,
		cb_set_t *cb_set, void *usr_data)
{
	if (trans_ctx == NULL || url == NULL)
		return NULL;

	trans_session_t *session = 
		(trans_session_t *)trans_malloc(sizeof(trans_session_t));

	if (session == NULL) {
		TRANS_LOGE("malloc(%d) failed.\n", sizeof(trans_session_t));
		return NULL;
	}

	trans_memset(session, 0, sizeof(trans_session_t));

	session->trans_ctx = trans_ctx;

	if (trans_ctx->inf->open) {
		session->inf_sess = trans_ctx->inf->open(trans_ctx->inf_ctx, url, ext_h, cb_set, usr_data);

		if (session->inf_sess == NULL) {
			trans_free(session);
			TRANS_LOGE("open failed.\n");
			return NULL;
		}
	}

	return session;
}

int trans_close(trans_session_t *trans_sess)
{
	if (trans_sess == NULL)
		return TRANS_ERROR;

	if (trans_sess->trans_ctx->inf->close) {
		trans_sess->trans_ctx->inf->close(trans_sess->inf_sess);
		trans_sess->inf_sess = NULL;
	}

	trans_free(trans_sess);

	return TRANS_SUCCESS;
}

int trans_write_text(trans_session_t *trans_sess, const char *message)
{
	int bytes_sent = 0;

	if (trans_sess == NULL)
		return TRANS_ERROR;

	if (trans_sess->trans_ctx->inf->write_text) {
		bytes_sent = trans_sess->trans_ctx->inf->write_text(trans_sess->inf_sess, message);
	}

	return bytes_sent;
}

int trans_write_bin(trans_session_t *trans_sess, const uint8_t *data, size_t size)
{
	int bytes_sent = 0;

	if (trans_sess == NULL)
		return TRANS_ERROR;

	if (trans_sess->trans_ctx->inf->write_bin) {
		bytes_sent = trans_sess->trans_ctx->inf->write_bin(trans_sess->inf_sess, data, size);
	}

	return bytes_sent;
}

int trans_read(trans_session_t *trans_sess, uint8_t *recv_buffer, size_t read_bytes, uint8_t *type)
{
	int bytes_received = 0;

	if (trans_sess == NULL)
		return TRANS_ERROR;

	if (trans_sess->trans_ctx->inf->read) {
		bytes_received = trans_sess->trans_ctx->inf->read(trans_sess->inf_sess, recv_buffer, read_bytes, type);
	}

	return bytes_received;
}

int trans_set_userobj(trans_session_t *trans_sess, void *user_obj)
{
	if(trans_sess) {
		trans_sess->user_obj = user_obj;
	} else {
		return TRANS_ERROR;
	}

	return TRANS_SUCCESS;
}

void *trans_get_userobj(trans_session_t *trans_sess)
{
	void *user_obj = NULL;

	if(trans_sess) {
		user_obj = trans_sess->user_obj;
	} else {
		return NULL;
	}

	return user_obj;
}
