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
#ifndef __LM_UTILS_H
#define __LM_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <cjson/cJSON.h>

#define CONFIG_SUPPORT_STAT_TOKEN 1
#define CONFIG_SUPPORT_PICTURE 1
#define CONFIG_SUPPORT_MULTI   1
#define CONFIG_SUPPORT_SSL         1

#define DEBUG 0

#if DEBUG > 0
#define AI_LOGD(fmt, arg...) printf("[AI LOGD]"fmt, ##arg)
#else
#define AI_LOGD(fmt, arg...)
#endif
#define AI_LOGI(fmt, arg...) printf("[AI LOGI]"fmt, ##arg)
#define AI_LOGE(fmt, arg...) printf("[AI LOGE]"fmt, ##arg)

#define SUPPORT_SSL     CONFIG_SUPPORT_SSL
#define SUPPORT_PICTURE CONFIG_SUPPORT_PICTURE
#define SUPPORT_MULTI   CONFIG_SUPPORT_MULTI
#define SUPPORT_STAT_TOKEN CONFIG_SUPPORT_STAT_TOKEN

#if SUPPORT_SSL
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/x509.h>
#endif

#if SUPPORT_PICTURE
#include <openssl/bio.h>
#include <openssl/evp.h>
#endif

#if SUPPORT_MULTI
typedef struct {
	char *user_request;
	char *ai_response;
	unsigned int time;
	unsigned int len;
} history_entry_t;

typedef struct {
	int history_entry_num;
	int history_entry_index;
} history_info_t;
#define MAX_HISTORY_LEN (4)
#endif

#if SUPPORT_STAT_TOKEN
#include <time.h>
#endif

#define MAX_REQUEST_HEAD_LEN (1 * 1024)
#define MAX_JSON_LAST_LEN (1 * 1024)
#define MAX_RESPONE_HEAD_LEN (1 * 1024)
#define MAX_RESPONE_BODY_LEN (4 * 1024)
#define MAX_RESPONE_LEN (MAX_RESPONE_HEAD_LEN + MAX_RESPONE_BODY_LEN)
#define BASE64_BUF_SIZE(img_size) (((img_size) + 2) / 3 * 4 + 1)

typedef struct {
	char *header;
	int header_len;
	char *body;
	int body_len;
} request_t;

typedef struct {
	int is_chunked;
	int chunk_size;
	int content_length;
	char *buf;
} response_t;

#define assert_point(p) do { if ((p) == NULL) \
	{ printf("%s is NULL! abort!\n", #p); while(1);} } while(0)
typedef enum {
	TEXT,
	PICTURE
} mode_type_t;

typedef struct {
#if SUPPORT_SSL
	SSL *ssl;
	SSL_CTX *ctx;
#endif
	int sockfd;
	char is_https;
} network_t;

typedef enum {
	PROMPT_IMG_RAW,
	PROMPT_IMG_URL,
} prompt_img_data;

typedef enum {
	PROMPT_PNG,
	PROMPT_JPEG,
	PROMPT_WEBP,
} prompt_img_format;

typedef struct {
	union {
		unsigned char *raw;
		char *url;
	} data;
	int data_len;
	prompt_img_data type;
	prompt_img_format format;
} prompt_image_t;

typedef struct {
	char *content;
	prompt_image_t img;
} model_prompt_t;

typedef struct {
	char is_https;
	const char *host;
	const char *path;
	const char *model;
	const char *api_key;
} model_config_t;

typedef struct {
	void *cb;
	void *user_data;
} recv_cb_t;

typedef struct {
	model_config_t config;
	int (*init)(void *);
	int (*deinit)(void *);
	int (*connect)(const char *, void *);
	int (*disconnect)(void *);
	int (*process)(void *, void *, void * ,void *callback);
} model_handle_t;

static inline char parse_protocol(const char *url)
{
	char is_https = 0;

	if (strstr(url, "https") || strstr(url, "HTTPS")) {
		is_https = 1;
	}

	return is_https;
}

static inline const char *parse_host(const char *url, int *len)
{
	if (url == NULL) {
		AI_LOGE("can not parse server name. url is null, parse failed.\n");
		return NULL;
	}

	/* "https://server_name/" */
	char *host = NULL;
	host = strstr(url, "://") + strlen("://");
	if (host == NULL) {
		AI_LOGE("can not find host name in url.\n");
		return NULL;
	}

	*len = strchr(host, '/') - host;

	return (const char *)host;
}

static inline const char *parse_path(const char *url, int *len)
{
	if (url == NULL) {
		AI_LOGE("can not parse server name. url is null, parse failed.\n");
		return NULL;
	}

	/* "https://server_name/xxxx */
	char *host = NULL;
	host = strstr(url, "://") + strlen("://");
	if (host == NULL) {
		AI_LOGE("can not find host name in url.\n");
		return NULL;
	}

	char *path = NULL;
	path = strchr(host, '/');
	if (path == NULL) {
		AI_LOGE("can not find path in url.\n");
		return NULL;
	}

	*len = strlen(path);

	return (const char *)path;
}

static inline int is_http_head_contained(char *response)
{
	AI_LOGD("is http header? ");
	if (strstr(response, "HTTP") != NULL && \
			strstr(response, "\r\n\r\n") != NULL) {
		AI_LOGD("yes\n");
		return 1;
	}
	AI_LOGD("no\n");
	return 0;
}

/* Function to extract the body of the HTTP response */
static inline char *extract_body(char *response)
{
	/* search for the end of headers (double CRLF) */
    char *body_start = strstr(response, "\r\n\r\n");
    if (body_start != NULL) {
		/* skip the "\r\n\r\n" to get to the body */
		body_start += 4;
        AI_LOGD("Response Body:\n%s\n", body_start);
    } else {
        AI_LOGE("No body found in the response.\n");
    }

	return body_start;
}

static inline char *find_head_end(char *response)
{
	/* search for the end of headers (double CRLF) */
    char *head_end = strstr(response, "\r\n\r\n");

    if (head_end != NULL) {
        AI_LOGD("Response Head:\n%s\n", response);
    } else {
        AI_LOGE("No head found in the response.\n");
		return NULL;
    }

	return head_end;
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
	AI_LOGD("find %s\n", transfer_encoding_key[i]);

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
	AI_LOGD("content_length: %d\n", content_length);

	return content_length;
}

static inline void replace_newline(char *str)
{
    char *src = str;
    char *dst = str;

    while (*src) {
        if (src[0] == '\\' && src[1] == 'n') {
            *dst++ = '\n';
			/* skip \\n */
            src += 2;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

static inline int is_hex_char(char c)
{
	return (isdigit(c) ||\
			(c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'));
}

static inline int parse_chunk(char *data, size_t *chunk_size, char **chunk_data)
{
    char *ptr = data;

	while (!is_hex_char(*ptr)) {
		ptr ++;
	}

    *chunk_size = strtol(ptr, NULL, 16);

	*chunk_data = strstr(data, "\r\n") + strlen("\r\n");

    return 0;
}

static inline int print_char(char c)
{
	putchar(c);

	fflush(stdout);

	return 0;
}

static inline int print_str(char *str)
{
	int str_len = strlen(str);

	for (int i = 0; i < str_len; i ++) {
		print_char(str[i]);
	}

	return 0;
}
#endif /* __LM_UTILS_H */
