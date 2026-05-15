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
#include "http.h"

static char *parse_url_host(char *url)
{
	static char host[64] = {0};

	char *a, *b;

	a = strstr(url, "://");

	if (a) a += strlen("://");
	else return NULL;

	b = strchr(a, '/');

	if (b) ;
	else return NULL;

	http_memset(host, 0, sizeof(host));
	http_memcpy(host, a, b - a);

	return host;
}

static char *parse_url_path(char *url)
{
	static char path[256] = {0};

	char *a, *b;

	a = strstr(url, "://");

	if (a) a += strlen("://");
	else return NULL;

	b = strchr(a, '/');

	if (b) ;
	else return NULL;

	http_memcpy(path, b, strlen(b));

	return path;
}

static session_t *network_open(char *url)
{
	int use_ssl = 0;

	HTTP_LOGI("%s url: %s.\n", __func__, url);
	if (strstr(url, "https") || strstr(url, "HTTPS")) {
		use_ssl = 1;
	} else {
		use_ssl = 0;
	}

	session_t *session = http_malloc(sizeof(session_t));

	if (session == NULL) {
		HTTP_LOGE("malloc failed.\n");
		goto exit0;
	}

	NetworkContext_t *pNetworkContext = http_malloc(sizeof(NetworkContext_t));

	if (pNetworkContext == NULL) {
		HTTP_LOGE("malloc failed.\n");
		goto exit1;
	}

	http_memset(pNetworkContext, 0, sizeof(NetworkContext_t));

	if (portNetworkInit(pNetworkContext, use_ssl)) {
		HTTP_LOGE("network init failed.\n");
		goto exit2;
	}

	ServerInfo_t pServerInfo = {
		.pHostName = parse_url_host(url),
		.port = use_ssl? 443:80,
	};

	if (portConnectServer(pNetworkContext, &pServerInfo, 5000, 5000)) {
		HTTP_LOGE("network connect server failed.\n");
		goto exit2;
	}

	session->network_ctx = pNetworkContext;

	return session;

exit2:
	http_free(pNetworkContext);
exit1:
	http_free(session);
exit0:
	return NULL;
}

static int network_close(session_t *session)
{
	if (session)
		portDisconnectServer(session->network_ctx);
	else return -1;

	http_free(session->network_ctx);

	http_free(session);

	return 0;
}

static int network_write(session_t *session, char *data, size_t size)
{
	if (session == NULL || data == NULL)
		return -1;

	int bytes_sent = portTransportSend(session->network_ctx, data, size);

	return bytes_sent;
}

static int network_read(session_t *session, char *recv_buf, size_t read_bytes)
{
	if (session == NULL || recv_buf == NULL)
		return -1;

	int bytes_received = portTransportRecv(session->network_ctx, recv_buf, read_bytes);

	return bytes_received;
}

static int http_read_header(void *session, char *buf, int buf_size)
{
	int ret = -1;
	int bytes_received = 0;
	char *ptr = buf;

_recv_one_byte:
	ret = network_read(session, ptr, 1);
	if (ret > 0 && bytes_received < (buf_size - 1)) {
		ptr ++;
		bytes_received ++;
		if (bytes_received > 4 && (http_memcmp(ptr - 4, "\r\n\r\n", 4) == 0)) {
			HTTP_LOGD("recv response header over.\n");
			return 0;
		}
		goto _recv_one_byte;
	} else {
		if (ret == 0)
			goto _recv_one_byte; // retry
		HTTP_LOGE("recv response failed! bytes_received: %d, buf_size: %d\n", \
				bytes_received, buf_size);
		return -1;
	}
}

static inline int is_http_head_contained(char *response)
{
	HTTP_LOGD("is http header? ");
	if (strstr(response, "HTTP") != NULL && \
			strstr(response, "\r\n\r\n") != NULL) {
		HTTP_LOGD("yes\n");
		return 1;
	}
	HTTP_LOGD("no\n");
	return 0;
}

static inline int is_chunked_transfer_encoding(char *response)
{
    const char *transfer_encoding_key[2] = {"transfer-encoding: ", \
		"Transfer-Encoding: "};
    const char *chunked = "chunked";

	char *start = NULL;
	int i = 0;
    /* find Transfer-Encoding */
	for (i = 0; i < 2; i ++) {
		start = strstr(response, transfer_encoding_key[i]);
		if (start) {
			break;
		}
	}
	if (i == 2) {
		/* can not find Transfer-Encoding, return false */
		return 0;
	}
	HTTP_LOGD("find %s\n", transfer_encoding_key[i]);

    /* find Transfer-Encoding, and find  "chunked" */
	/* skip Transfer-Encoding: " */
    start += strlen(transfer_encoding_key[0]);

    /* checking if Transfer-Encoding contains "chunked" */
    return (strstr(start, chunked) != NULL);
}

static inline int parse_content_length(char *response)
{
    const char *content_length_key[2] = {"Content-Length: ", \
		"content-length: "};
	int content_length = -1;

	char *start = NULL;
	int i = 0;
	for (i = 0; i < 2; i ++) {
		start = strstr(response, content_length_key[i]);
		if (start) {
			break;
		}
	}
	if (i == 2) {
		return -1;
	}

	start += strlen(content_length_key[0]);
	content_length = atoi(start);

	HTTP_LOGD("content_length: %d\n", content_length);

	return content_length;
}

static int http_parse_header(char *buf, response_t *response)
{
    HTTP_LOGD("\nRAW Response header:\n %s\n", buf);

	if (is_http_head_contained(buf)) {
		if (is_chunked_transfer_encoding(buf)) {
			response->is_chunked = 1;
			HTTP_LOGD("Response is chunked transfer encoding\n");
		} else {
			response->is_chunked = 0;
			response->content_length = parse_content_length(buf);
			HTTP_LOGI("Response is not chunked transfer encoding\n");
		}
	}

	return 0;
}

http_ctx_t *http_open(char *url)
{
	if (url == NULL) {
		HTTP_LOGI("url is NULL.\n");
		goto exit0;
	}

	http_ctx_t *http_ctx = (http_ctx_t *)http_malloc(sizeof(http_ctx_t));

	if (http_ctx == NULL) {
		HTTP_LOGE("malloc failed.\n");
		goto exit0;
	}

	HTTP_LOGI("url is: %s\n", url);
	session_t *session = network_open(url);

	if (session == NULL) {
		HTTP_LOGE("network_open failed.\n");
		goto exit1;
	}

	http_ctx->session = session;

	return http_ctx;
exit1:
	http_free(http_ctx);
exit0:
	return NULL;
}

int http_write(http_ctx_t *ctx, char *data, int data_size)
{
	int bytes_sent = 0;

	HTTP_LOGD("%s to send bytes: %d.\n", __func__, data_size);

	int total_bytes_sent = 0, offset = 0;
	while (total_bytes_sent < data_size) {
		int left_data_size = data_size - total_bytes_sent;

		bytes_sent = network_write(ctx->session, data + offset, left_data_size);

		if (bytes_sent < 0) {
			HTTP_LOGE("%s error(%d: %s).\n", __func__, errno, strerror(errno));
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return HTTP_EAGAIN;
			else
				return HTTP_ERROR;
		}

		total_bytes_sent += bytes_sent;
		offset += bytes_sent;
	}

	HTTP_LOGD("%s bytes_sent: %d\n", __func__, total_bytes_sent);

	return total_bytes_sent;
}

int http_post(http_ctx_t *ctx, char *url, char *ext_h, char *post_data, size_t post_data_size)
{
	int bytes_sent = 0;

	if (ctx == NULL) {
		HTTP_LOGE("network not open.\n");
		return -1;
	}

	{
		static char http_header[1024] = {0};
		if (ext_h && strlen(ext_h) > (sizeof(http_header) - 128)) {
			HTTP_LOGE("ext_h is too long > %d\n", (sizeof(http_header) - 128));
			return -1;
		}
		size_t http_header_size = snprintf(http_header, sizeof(http_header),\
				"POST %s HTTP/1.1\r\n"
				"Host: %s\r\n"
				"Content-Length: %zu\r\n"
				"Connection: close\r\n"
				"%s"
				"\r\n",
				parse_url_path(url), parse_url_host(url),\
				post_data_size, (ext_h == NULL? "": ext_h));

		HTTP_LOGI("http post header:\n%s \n size: %d\n", http_header, http_header_size);

		bytes_sent = http_write(ctx, http_header, http_header_size);
		if (bytes_sent < 0) {
			HTTP_LOGE("%s bytes_sent: %d\n", __func__, bytes_sent);
			return -1;
		}
		HTTP_LOGI("%s bytes_sent: %d\n", __func__, bytes_sent);
	}

	if (post_data) {
		HTTP_LOGI("http post body:\n%s \n size: %d\n", post_data, post_data_size);
		bytes_sent = http_write(ctx, post_data, post_data_size);
		if (bytes_sent < 0) {
			HTTP_LOGE("%s bytes_sent: %d\n", __func__, bytes_sent);
			return -1;
		}
		HTTP_LOGI("%s bytes_sent: %d\n", __func__, bytes_sent);
	}

	return bytes_sent;
}

int http_sendfile(http_ctx_t *ctx, int file_fd, size_t file_size)
{
	int32_t sock_fd = ctx->session->network_ctx->Socket;

	if (sock_fd < 0) {
		HTTP_LOGE("%s sock fd(%d) is invailed.\n", __func__, sock_fd);
		return -1;
	}

	if (errno) errno = 0;

	off_t offset = 0;
	while (offset < file_size) {
		int ret = sendfile(sock_fd, file_fd, &offset, 1024 * 1024);
		HTTP_LOGI("sent .... %d errno: %d %s\n", ret, errno, strerror(errno));

		if (ret < 0) {
			/* conn is reseted, errno is EPIPE */
			if (errno) perror("errno");
			if (errno != EWOULDBLOCK && errno != EAGAIN) {
				return -1;
			}
		}

		if (ret == 0)
			break;
	}

	return file_size;
}

int http_recv_response(http_ctx_t *ctx, char **recv_buf)
{
	if (ctx == NULL)
		return -1;

	{
		char data[512] = {0};
		int ret = http_read_header(ctx->session, data, 512);
		if (ret) return -1;

		ret = http_parse_header(data, &ctx->response);
		if (ret) return -1;
	}

	char *buf = (char *)http_malloc(ctx->response.content_length);

	if (buf == NULL) {
		HTTP_LOGE("malloc failed.\n");
		return -1;
	}
	http_memset(buf, 0, ctx->response.content_length);

	{
		int left = ctx->response.content_length;
		char *ptr = buf;
		int bytes_received = 0;

		while (left > 0) {
			bytes_received = network_read(ctx->session, ptr, left);
			if (bytes_received > 0) {
				HTTP_LOGD("left: %d read: %d\n", left, bytes_received);
				left -= bytes_received;
				ptr += bytes_received;
			}
		}
	}
	ctx->response.buf = (void *)buf;

	if (recv_buf)
		*recv_buf = buf;

	HTTP_LOGI("Response body:\n %s\n", buf);

	return 0;
}

int http_close(http_ctx_t *ctx)
{
	if (ctx == NULL)
		return -1;

	network_close(ctx->session);

	if (ctx->response.buf)
		http_free(ctx->response.buf);

	http_free(ctx);

	return 0;
}

