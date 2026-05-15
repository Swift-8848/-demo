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
#ifndef __HTTP_H
#define __HTTP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/sendfile.h>
#include <errno.h>

#include "port_network.h"

/**************************/
#define HTTP_DEBUG  0
#define HTTP_INFO   0
#if HTTP_DEBUG > 0
#define HTTP_LOGD(fmt, arg...) printf("[HTTP][DEBUG]"fmt, ##arg)
#else
#define HTTP_LOGD(fmt, arg...)
#endif

#if HTTP_INFO > 0
#define HTTP_LOGI(fmt, arg...) printf("[HTTP][INFO]"fmt, ##arg)
#else
#define HTTP_LOGI(fmt, arg...)
#endif

#define HTTP_LOGE(fmt, arg...) printf("[HTTP][ERROR]"fmt, ##arg)
/*************************/

/************************/
#define http_malloc malloc
#define http_free free
#define http_memset memset
#define http_memcpy memcpy
#define http_memcmp memcmp
/************************/

#define HTTP_HEADER_LEN 256

enum http_ret_code {
	HTTP_SUCCESS = 0,
	HTTP_ERROR = -1,
	HTTP_MEM_ERROR = -2,
	HTTP_EAGAIN = -3,
};

typedef struct {
	int is_chunked;
	size_t content_length;
	void *buf;
} response_t;

typedef struct {
	NetworkContext_t *network_ctx;
} session_t;

typedef struct {
	session_t *session;
	response_t response;
} http_ctx_t;

http_ctx_t *http_open(char *url);

int http_write(http_ctx_t *ctx, char *data, int data_size);

int http_post(http_ctx_t *ctx, char *url, char *ext_h, char *post_data, size_t post_data_size);

int http_sendfile(http_ctx_t *ctx, int file_fd, size_t file_size);

int http_recv_response(http_ctx_t *ctx, char **recv_buf);

int http_close(http_ctx_t *ctx);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __HTTP_H */
