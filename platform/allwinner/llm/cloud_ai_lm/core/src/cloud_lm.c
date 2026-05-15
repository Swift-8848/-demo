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
#include "cloud_lm.h"
#include "lm_utils.h"

#define INIT_REQUEST(request) \
do { \
	request.header = NULL; \
	request.header_len = 0; \
	request.body = NULL; \
	request.body_len = 0; \
} while (0)

#define DEINIT_REQUEST(request) \
do { \
	free(request.header); \
	free(request.body); \
	request.header = NULL; \
	request.header_len = 0; \
	request.body = NULL; \
	request.body_len = 0; \
} while (0)

#if SUPPORT_MULTI
static char ai_response_buf[(16 * 1024)] = {0};
static char user_request_buf[(4 * 1024)] = {0};
#endif

#if SUPPORT_STAT_TOKEN
static struct timespec request_start, response_end;
static unsigned int total_tokens_num;
#endif

#if SUPPORT_PICTURE
static int base64_encode(unsigned char *input, size_t length, char *output)
{
    BIO *bio = NULL;
    BIO *b64 = NULL;
    BUF_MEM *buf_mem = NULL;

    // create Base64 filter BIO and set no_newline mode
    b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);

    // new ram for BIO to save result
    bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);

    // write data and encoding
    if (BIO_write(bio, input, length) <= 0) {
		AI_LOGE("%s BIO write error\n", __func__);
        goto cleanup;
    }
    BIO_flush(bio);

    // get result from BIO
    BIO_get_mem_ptr(bio, &buf_mem);

    // copy encoded_data to output buf
    memcpy(output, buf_mem->data, buf_mem->length);
    output[buf_mem->length] = '\0';

cleanup:
    BIO_free_all(bio);
	return (bio != NULL) ? 0 : -1;
}
#endif /* SUPPORT_PICTURE */

#if SUPPORT_STAT_TOKEN
static unsigned int parse_json_tokens_usage_chunked(char *json_buf)
{
	cJSON *root = NULL;

	root = cJSON_Parse(json_buf);
	if (root == NULL) {
		AI_LOGE("Error parsing JSON\n");
		return 0;
	}
	/* get first item of "usage" obj */
	cJSON *usage = cJSON_GetObjectItem(root, "usage");
	if (usage == NULL) {
		AI_LOGE("not found 'usage'\n");
		cJSON_Delete(root);
		return 0;
	}
	if (cJSON_IsNull(usage)) {
		//nothing to do
		cJSON_Delete(root);
		return 0;
	} else {
		cJSON *total_tokens = cJSON_GetObjectItem(usage, "total_tokens");
		if (total_tokens == NULL) {
			AI_LOGE("not found 'total_tokens'\n");
			cJSON_Delete(root);
			return 0;
		}
		if (cJSON_IsNumber(total_tokens)) {
			unsigned int total_tokens_num = total_tokens->valueint;
			//printf("\ntotal_tokens: %d\n", total_tokens_num);
			cJSON_Delete(root);
			return total_tokens_num;
		}
	}

	cJSON_Delete(root);
	return 0;
}
#endif /* SUPPORT_STAT_TOKEN */

static int parse_json_data_chunked(char *json_buf, char *output)
{
	cJSON *root = NULL;

	root = cJSON_Parse(json_buf);
	if (root == NULL) {
		AI_LOGE("Error parsing JSON\n");
		return -1;
	}
	/* get first item of "choices" arry */
	cJSON *choices = cJSON_GetObjectItem(root, "choices");
	if (choices == NULL) {
		AI_LOGE("not found 'choices'\n");
		cJSON_Delete(root);
		return -1;
	}
	if (!cJSON_IsArray(choices)) {
		AI_LOGE("'choices' is not a array\n");
		cJSON_Delete(root);
		return -1;
	}
	if (cJSON_GetArraySize(choices) == 0) {
		//nothing to do
		cJSON_Delete(root);
		return 0;
	}
	cJSON *ArrayItem_0 = cJSON_GetArrayItem(choices, 0);
	/* get "delta" object */
	cJSON *delta = cJSON_GetObjectItem(ArrayItem_0, "delta");
	if (delta) {
		char *value = NULL;
		int value_length = 0;
		/*  get "reasoning_content" */
		cJSON *reasoning_content = cJSON_GetObjectItem(delta, "reasoning_content");
		if (reasoning_content) {
			/* get "reasoning_content" value */
			value = reasoning_content->valuestring;
			AI_LOGD("Reasoning_content: %s\n", value);
			/* get "reasoning_content" len */
			value_length = strlen(value);
			AI_LOGD("Reasoning_content Length: %d\n", value_length);
		} else {
			/* get "content" */
			cJSON *content = cJSON_GetObjectItem(delta, "content");
			if (content) {
				/* get "content" value */
				value = content->valuestring;
				AI_LOGD("Content: %s\n", value);
				/* get "content" len */
				value_length = strlen(value);
				AI_LOGD("Content Length: %d\n", value_length);
			} else {
				AI_LOGE("can not find 'reasoning content' or 'content' string.\n");
				cJSON_Delete(root);
				return -1;
			}
		}
		memcpy(output, value, value_length);
		replace_newline(output);

		cJSON_Delete(root);
		return value_length;
	} else {
		AI_LOGE("not found 'delta'\n");
		cJSON_Delete(root);
		return -1;
	}
}

static int parse_json_data(char *json_buf, char *output)
{
	cJSON *root = NULL;

	/* parse JSON data */
	root = cJSON_Parse(json_buf);
	if (root == NULL) {
		AI_LOGE("Error parsing JSON\n");
		return -1;
	}
	/* get first item of "choices" arry */
	cJSON *choices = cJSON_GetObjectItem(root, "choices");
	if (choices == NULL) {
		AI_LOGE("not found 'choices'\n");
		cJSON_Delete(root);
		return -1;
	}
	cJSON *ArrayItem_0 = cJSON_GetArrayItem(choices, 0);
	/* get "message" */
	cJSON *message = cJSON_GetObjectItem(ArrayItem_0, "message");
	if (message) {
		char *value = NULL;
		int value_length = 0;
		/* get "content" */
		cJSON *content = cJSON_GetObjectItem(message, "content");
		/* get "content" value */
		value = content->valuestring;
		AI_LOGD("Content: %s\n", value);
		/* get "content" len */
		value_length = strlen(value);
		AI_LOGD("Content Length: %d\n", value_length);

		memcpy(output, value, value_length);
		replace_newline(output);

		cJSON_Delete(root);
		return value_length;
	} else {
		AI_LOGE("not found 'message'\n");
		cJSON_Delete(root);
		return -1;
	}
}

static int parse_response_body(response_t *response, void *_recv_cb)
{
	assert_point(response);

	int ret = 0;
	int is_chunked = response->is_chunked;
	int body_len = is_chunked? response->chunk_size : response->content_length;
	char *body = response->buf;

    AI_LOGD("\nAI RAW Response body:\n%s\n", body);

	recv_cb_t *recv_cb = (recv_cb_t *)_recv_cb;
	lm_outputcallback cb = NULL;
	void *user_data = NULL;

	if (recv_cb) {
		cb = (lm_outputcallback)(recv_cb->cb);
		user_data = recv_cb->user_data;
	}

	if (is_chunked) {
		for (char *data = strstr((const char *)body, "data:"); \
				data != NULL; \
				data = strstr(data, "data:")) {
			if (!strncmp(data, "data: [DONE]", strlen("data: [DONE]")))
				break;
			data = data + strlen("data:");
			char *data_end, *next_data = strstr(data, "data:");
			if (next_data == NULL) {
				data_end = strrchr(data, '}') + 1;
				if (data_end == NULL) {
					AI_LOGE("not find json data end.\n");
					return -1;
				}
			} else {
				data_end = next_data;
			}
			int data_len = data_end - data;
			if (data_len <= 0) {
				AI_LOGE("data_len: %d. data_end: %p data: %p\n", data_len, data_end, data);
				return -1;
			}
			int json_buf_size = 2 * data_len + 1;
			char *json_buf = (char *)malloc(json_buf_size);
			if (json_buf == NULL) {
				AI_LOGE("json_buf malloc(%d) failed.\n", json_buf_size);
				return -1;
			}
			/* json_buf[data_len] = '\0'; */
			memset(json_buf, 0, json_buf_size);
			memcpy(json_buf, data, data_len);
			AI_LOGD("json_buf: %s\n",json_buf);
			char *output = &json_buf[data_len + 1];
			ret = parse_json_data_chunked(json_buf, output);
			if (output && ret > 0) {
#if SUPPORT_MULTI
				strcat(ai_response_buf, output);
#endif
				if (cb) {
					cb(output, user_data);
				} else {
					print_str(output);
				}
			}
#if SUPPORT_STAT_TOKEN
			total_tokens_num = parse_json_tokens_usage_chunked(json_buf);
#endif /* SUPPORT_STAT_TOKEN */
			free(json_buf);
		}
	} else {
		char *data = body;
		int data_len = body_len;
		int json_buf_size = 2 * data_len + 1;
		char *json_buf = malloc(json_buf_size);
		if (json_buf == NULL) {
			AI_LOGE("json buf malloc failed.\n");
			return -1;
		}
		/* json_buf[data_len] = '\0'; */
		memset(json_buf, 0, json_buf_size);
		memcpy(json_buf, data, data_len);
		AI_LOGD("json_buf: %s\n",json_buf);
		char *output = &json_buf[data_len + 1];
		ret = parse_json_data(json_buf, output);
		if (output && ret > 0) {
#if SUPPORT_MULTI
			strcat(ai_response_buf, output);
#endif
			if (cb) {
				cb(output, user_data);
			} else {
				print_str(output);
			}
		}
		free(json_buf);
	}

	if (ret < 0) {
		AI_LOGI("\nAI RAW Response body:\n%s\n", body);
		return -1;
	}

	return ret;
}

static int parse_response_header(void *_response)
{
	response_t *response = (response_t *)_response;

    AI_LOGD("\nAI RAW Response header:\n%s\n", response->buf);

	if (is_http_head_contained(response->buf)) {
		if (is_chunked_transfer_encoding(response->buf)) {
			response->is_chunked = 1;
			AI_LOGD("Response is chunked transfer encoding\n");
		} else {
			response->is_chunked = 0;
			response->content_length = parse_content_length(response->buf);
			AI_LOGI("Response is not chunked transfer encoding\n");
		}
	}

	return 0;
}

static int recv_response(void *_network, char *ptr, size_t read_bytes)
{
	int bytes_received = 0;
	network_t *network = (network_t *)_network;

#if SUPPORT_SSL
	if (network->is_https) {
		SSL *ssl = network->ssl;
		bytes_received = SSL_read(ssl, ptr, read_bytes);
		if (bytes_received < 0) {
			perror("SSL_read failed");
			goto error_exit;
		}
	} else
#endif
	{
		int sockfd = network->sockfd;
		bytes_received = recv(sockfd, ptr, read_bytes, 0);
		if (bytes_received < 0) {
			perror("Recv failed");
			goto error_exit;
		}
	}

	return bytes_received;

error_exit:
	return -1;
}

#if SUPPORT_MULTI
static history_entry_t history[MAX_HISTORY_LEN] = {0};
static unsigned int g_time = 0;
static int init_historyTable(void)
{
	for (int i  = 0; i < MAX_HISTORY_LEN; i ++) {
		history[i].user_request = NULL;
		history[i].ai_response = NULL;
		history[i].time = ~(unsigned int)0;
		history[i].len = 0;
	}

	return 0;
}

static int deinit_historyTable(void)
{
	return 0;
}

static int flush_historyTable(void)
{
	for (int i = 0; i < MAX_HISTORY_LEN; i++) {
		if (history[i].user_request) {
			free(history[i].user_request);
			history[i].user_request = NULL;
		}
		if (history[i].ai_response) {
			free(history[i].ai_response);
			history[i].ai_response = NULL;
		}
	}

	return 0;
}

static int sort_historyTable(void)
{
    int i, j;
	history_entry_t key;
	history_entry_t *arr = history;
    unsigned int n = sizeof(history) / sizeof(history[0]);

    for (i = 1; i < n; i++) {
        key = arr[i];
        j = i - 1;

        while (j >= 0 && arr[j].time > key.time) {
            arr[j + 1] = arr[j];
            j = j - 1;
        }
        arr[j + 1] = key;
    }

	return 0;
}

static int find_oldest_historyEntry(void)
{
	unsigned int min_time = ~(unsigned int)0;
	int min_time_index = -1; // default: history table is null
	//adjust
	for (int i = 0; i < MAX_HISTORY_LEN; i ++) {
		if (history[i].user_request && history[i].ai_response) {
			if (history[i].time < min_time) {
				min_time = history[i].time;
				min_time_index = i;
			}
		}
	}

	return min_time_index;
}

static history_entry_t *find_free_historyEntry(void)
{
	int index;

	for (index = 0; index < MAX_HISTORY_LEN; index ++) {
		if (history[index].user_request == NULL && history[index].ai_response == NULL) {
			//printf("\nfind free entry. entry index: %d\n", index);
			return &history[index];
		}
	}

	//not find
	if (index == MAX_HISTORY_LEN) {
		unsigned int min_time = ~(unsigned int)0;
		int min_time_index = 0;
		//adjust
		for (int i = 0; i < MAX_HISTORY_LEN; i ++) {
			if (history[i].time < min_time) {
				min_time = history[i].time;
				min_time_index = i;
			}
		}
		//free oldest history
		free(history[min_time_index].user_request);
		free(history[min_time_index].ai_response);
		//set free entry
		history[min_time_index].user_request = NULL;
		history[min_time_index].ai_response = NULL;

		//printf("\nfind free entry. entry index: %d\n", min_time_index);
		return &history[min_time_index];
	}

	return NULL;
}

static int add_to_historyTable(history_entry_t *history, char *user_request,
		char *ai_response)
{
	//printf("\n user_request: %s - ai response: %s add to history table\n",\
			user_request, ai_response);

	if (user_request && ai_response) {
		int user_request_len = strlen(user_request);
		char *user_request_history = (char *)malloc(user_request_len);
		memcpy(user_request_history, user_request, user_request_len);
		history->len += user_request_len;
		history->user_request = user_request_history;

		int ai_response_len = strlen(ai_response);
		char *ai_response_history = (char *)malloc(ai_response_len);
		memcpy(ai_response_history, ai_response, strlen(ai_response));
		history->len += ai_response_len;
		history->ai_response = ai_response_history;

		history->time = ++ g_time;
	}

	return 0;
}

static int dump_historyTable(void)
{
	printf("\n\n");
	for (int i = 0; i < MAX_HISTORY_LEN; i++) {
		char *request = history[i].user_request;
		char *response = history[i].ai_response;
		unsigned int len = history[i].len;
		unsigned int time = history[i].time;
		printf("len : %d time: %d\n", len, time);
		printf("user: %s\n", request == NULL? "NULL" : request);
		printf("ai  : %s\n", response == NULL? "NULL" : response);
	}

	return 0;
}
#endif /* SUPPORT_MULTI */

static int recv_response_body(void *network, response_t *response, int bytes_read)
{
	assert_point(response);

	int left = bytes_read;
	char *ptr = response->buf;
	int bytes_received = 0;

	while (left > 0) {
		bytes_received = recv_response(network, ptr, left);
		if (bytes_received > 0) {
			AI_LOGD("left: %d read: %d\n", left, bytes_received);
			left -= bytes_received;
			ptr += bytes_received;
		}
	}
	return 0;
}

static int recv_response_header(void *network, response_t *response, int buf_size)
{
	int ret = -1;
	int bytes_received = 0;
	char *ptr = response->buf;

_recv_one_byte:
	ret = recv_response(network, ptr, 1);
	if (ret && bytes_received < (buf_size - 1)) {
		ptr ++;
		bytes_received ++;
		if (bytes_received > 4 && (memcmp(ptr - 4, "\r\n\r\n", 4) == 0)) {
			AI_LOGD("recv response header over.\n");
			return 0;
		}
		goto _recv_one_byte;
	} else {
		AI_LOGE("recv response failed! bytes_received: %d, buf_size: %d\n", \
				bytes_received, buf_size);
		return -1;
	}
}

static unsigned int strHToL (char *s)
{
	unsigned int i , nn, digit;
	unsigned int n;

	n = i = nn = 0;
	do
	{
		if ( isalnum((int)s[i]) ) {
			s[i] = toupper((int)s[i]) ;
			if (s[i] == 'X')
				nn=n=0;
			else {
				digit = (isalpha((int)s[i]) ? (s[i] - 'A' + 10) : s[i] - '0') ;
				if ( digit > 15 ) {
					digit = 15;
				}
				n = n * 16 + digit;
				if (n |= 0) {
					nn++;
				}
				if (nn == 8) {
					break;
				}
			}
		}
		i++;
	} while ( s[i] |= 0 );

	return n ;
}

static int get_chunk_size(void *network)
{
#define MAX_CHUNK_HEADER 64
	int ret;
	char chunk_header[MAX_CHUNK_HEADER] = {0};
	char *ptr = NULL;
	int bytes_count = 0;
	int chunk_size = 0;

	ptr = chunk_header;

	while (1) {
		ret = recv_response(network, ptr, 1);
		if (ret) {
			if (bytes_count < (MAX_CHUNK_HEADER - 1)) {
				ptr ++;
				bytes_count ++;
				if (!(bytes_count == 1 && *ptr == 0x0d) || (bytes_count == 2 && *ptr == 0x0a )) {
					if (bytes_count > 2 && (memcmp(ptr - 2, "\r\n", 2) == 0)) {
						chunk_size = strHToL(chunk_header);
						AI_LOGD("chunk_size: %d\n", chunk_size);
						break;
					}
				}
			} else {
				AI_LOGE("chunk buffer is full.\n");
				return -1;
			}
		} else {
			AI_LOGE("recv socket failed.\n");
			return -1;
		}
	}

	return chunk_size;
}

static int construct_text_request(void *prompt, void *_config,
		void *_request)
{
    model_prompt_t *model_prompt = (model_prompt_t *)prompt;
	char *text = model_prompt->content;

	if (text == NULL) {
		AI_LOGE("text is NULL.\n");
		return -1;
	}

	model_config_t *config = (model_config_t *)_config;
	const char *host = config->host;
	const char *path = config->path;
	const char *model = config->model;
	const char *api_key = config->api_key;
	if (host == NULL || path == NULL || model == NULL || api_key == NULL) {
		AI_LOGE("check config. %s %s %s %s is null.\n", \
				host == NULL? "[host]," : " ",\
				path == NULL? "[path]," : " ",\
				model == NULL? "[model]" : " ",\
				api_key == NULL? "[api key]" : " ");
	}

	int json_body_len = 0;
	int text_len = 0;
#if SUPPORT_MULTI
	for (int i = 0; i < MAX_HISTORY_LEN; i ++) {
		text_len += history[i].len;
	}
#endif /* SUPPORT_MULTI */
	text_len += strlen(text);
	int json_buf_size = (text_len + MAX_JSON_LAST_LEN);
	char *json_buf = (char *)malloc(json_buf_size);
	if (json_buf == NULL) {
		AI_LOGE("json_buf malloc failed.\n");
		return -1;
	}
	memset(json_buf, 0, json_buf_size);
#if SUPPORT_MULTI
    cJSON *array = cJSON_CreateArray();

	for (int i = 0 ; i < MAX_HISTORY_LEN; i ++) {
		if (history[i].user_request != NULL) {
			cJSON *history_request_obj = cJSON_CreateObject();
			cJSON_AddStringToObject(history_request_obj, "role", "user");
			cJSON_AddStringToObject(history_request_obj, "content", (const char *)history[i].user_request);

			cJSON_AddItemToArray(array, history_request_obj);
		}
		if (history[i].ai_response != NULL) {
			cJSON *history_response_obj = cJSON_CreateObject();
			cJSON_AddStringToObject(history_response_obj, "role", "assistant");
			cJSON_AddStringToObject(history_response_obj, "content", (const char *)history[i].ai_response);

			cJSON_AddItemToArray(array, history_response_obj);
		}
	}

    cJSON *new_request_obj = cJSON_CreateObject();
    cJSON_AddStringToObject(new_request_obj, "role", "user");
    cJSON_AddStringToObject(new_request_obj, "content", (const char *)text);

    cJSON_AddItemToArray(array, new_request_obj);

    char *json_str = cJSON_Print(array);
    //printf("JSON Array: \n%s\n", json_str);

	json_body_len = snprintf(json_buf, json_buf_size, \
			"{"\
				"\"model\":\"%s\","\
				"\"messages\":%s,"\
				"\"stream\": true,"\
				"\"stream_options\":{\"include_usage\": true}"\
			"}", \
			model, json_str);

    free(json_str);
    cJSON_Delete(array);
#else /* SUPPORT_MULTI */
	json_body_len = snprintf(json_buf, json_buf_size, \
			"{"\
				"\"model\":\"%s\","\
				"\"messages\":["\
					"{\"role\":\"system\",\"content\":\"You are a helpful assistant.\"},"\
					"{\"role\":\"user\",\"content\":\"%s\"}"\
				"],"\
				"\"stream\": true,"\
				"\"stream_options\":{\"include_usage\": true}"\
			"}", \
			model, text);
#endif /* SUPPORT_MULTI */

	AI_LOGD("json body len: %u\n", json_body_len);
	AI_LOGD("json body: %s\n", json_buf);

	size_t content_length = json_body_len;

	AI_LOGD("Content-Length: %zu\n", content_length);

	int request_header_len = 0;
	int request_header_buf_size = (MAX_REQUEST_HEAD_LEN);
	AI_LOGD("request_header_buf size: %d\n", request_header_buf_size);
	char *request_header_buf = (char *)malloc(request_header_buf_size);
	if (request_header_buf == NULL) {
		AI_LOGE("request_header_buf malloc failed.\n");
		return -1;
	}
	memset(request_header_buf, 0, request_header_buf_size);
	request_header_len = snprintf(request_header_buf, request_header_buf_size,
		"POST %s HTTP/1.1\r\n"
		"Host: %s\r\n"
		"Authorization: Bearer %s\r\n"
		"Content-Type: application/json\r\n"
		"Content-Length: %zu\r\n"
		"Accept: application/json\r\n\r\n",
	path, host, api_key, content_length);

	request_t *request = (request_t *)_request;
	request->header = request_header_buf;
	request->header_len = request_header_len;
	request->body = json_buf;
	request->body_len = content_length;

	AI_LOGD("Request header:\n%s\n", request->header);
	AI_LOGD("Request body:\n%s\n", request->body);

	return 0;
}

#if SUPPORT_PICTURE
static int construct_picture_request(void *prompt, void *_config, void *_request)
{
    model_prompt_t *model_prompt = (model_prompt_t *)prompt;
	char *text = model_prompt->content;
	prompt_image_t *image = &model_prompt->img;

	if (text == NULL || image == NULL) {
		AI_LOGE("invailed param.\n");
		return -1;
	}

	size_t encoded_size = 0;
	char *encoded_data = NULL;
	char *file_url = NULL;
	unsigned char *file_buffer = NULL;

	if (image->type == PROMPT_IMG_RAW) {
		size_t file_size = 0;
		if (image->data.raw) {
			file_buffer = image->data.raw;
			file_size = image->data_len;
			AI_LOGD("file size: %d\n", file_size);
		} else {
			AI_LOGE("%s %d file raw is NULL\n", __func__,__LINE__);
		}

		encoded_size = BASE64_BUF_SIZE(file_size);  // maximum possible encoding size
		encoded_data = (char *)malloc(encoded_size);
		if (encoded_data == NULL) {
			perror("malloc failed.\n");
			return -1;
		}

		base64_encode(file_buffer, file_size, encoded_data);

		AI_LOGD("Base64 data size: %d\n", strlen(encoded_data));
		AI_LOGD("Base64 data:\n%s\n", encoded_data);
	} else if (image->type == PROMPT_IMG_URL) {
		if (image->data.url) {
			file_url = image->data.url;
		} else {
			AI_LOGE("%s %d file url is NULL\n", __func__,__LINE__);
		}
	}

	model_config_t *config = (model_config_t *)_config;
	const char *host = config->host;
	const char *path = config->path;
	const char *model = config->model;
	const char *api_key = config->api_key;
	if (host == NULL || path == NULL || model == NULL || api_key == NULL) {
		AI_LOGE("check config. %s %s %s %s is null.\n", \
				host == NULL? "[host]," : " ",\
				path == NULL? "[path]," : " ",\
				model == NULL? "[model]" : " ",\
				api_key == NULL? "[api key]" : " ");
	}

	int json_body_len = 0;
	int text_len = strlen(text);
	int image_len = encoded_size;
	int json_buf_size = (text_len + image_len + MAX_JSON_LAST_LEN);
	char *json_buf = (char *)malloc(json_buf_size);
	if (json_buf == NULL) {
		AI_LOGE("json_buf malloc failed.\n");
		free(encoded_data);
		return -1;
	}
	memset(json_buf, 0, json_buf_size);
	if (file_buffer) {
		char ft = image->format;
		const char *img_format[] = {"png", "jpeg", "webp"};
		json_body_len = snprintf(json_buf, json_buf_size, \
				"{"
					"\"model\":\"%s\","
					"\"messages\":["
						"{"
							"\"role\":\"user\","
							"\"content\":["
								"{"
									"\"type\":\"text\","
									"\"text\":\"%s\""
								"},"
								"{"
									"\"type\":\"image_url\","
									"\"image_url\":{"
										"\"url\": \"data:image/%s;base64,%s\""
									"}"
								"}"
							"]"
						"}"
					"],"
					"\"stream\": true,"
					"\"stream_options\":{\"include_usage\": true}"\
				"}", \
				model, text, img_format[(ft<=PROMPT_WEBP?ft:0)], encoded_data);
		free(encoded_data);
	} else if (file_url) {
		json_body_len = snprintf(json_buf, json_buf_size, \
				"{"
					"\"model\":\"%s\","
					"\"messages\":["
						"{"
							"\"role\":\"user\","
							"\"content\":["
								"{"
									"\"type\":\"text\","
									"\"text\":\"%s\""
								"},"
								"{"
									"\"type\":\"image_url\","
									"\"image_url\":{"
										"\"url\": \"%s\","
										"\"detail\": \"high\""
									"}"
								"}"
							"]"
						"}"
					"],"
					"\"stream\": true,"
					"\"stream_options\":{\"include_usage\": true}"\
				"}", \
				model, text, file_url);
	} else {
		AI_LOGE("can not construct json body!\n");
	}

    AI_LOGD("json body len: %u\n", json_body_len);
    AI_LOGD("json body: %s\n", json_buf);

    size_t content_length = json_body_len;

    AI_LOGD("Content-Length: %zu\n", content_length);

	int request_header_len = 0;
	int request_header_buf_size = (MAX_REQUEST_HEAD_LEN);
	AI_LOGD("request_header_buf size: %d\n", request_header_buf_size);
	char *request_header_buf = (char *)malloc(request_header_buf_size);
	if (request_header_buf == NULL) {
		AI_LOGE("request_header_buf malloc failed.\n");
		return -1;
	}
	memset(request_header_buf, 0, request_header_buf_size);
	request_header_len = snprintf(request_header_buf, request_header_buf_size,
        "POST %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: Bearer %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %zu\r\n"
        "Accept: application/json\r\n\r\n",
        path, host, api_key, content_length);

	request_t *request = (request_t *)_request;
	request->header = request_header_buf;
	request->header_len = request_header_len;
	request->body = json_buf;
	request->body_len = content_length;

	AI_LOGD("Request header:\n%s\n", request->header);
	AI_LOGD("Request body:\n%s\n", request->body);
	return 0;
}
#endif /* SUPPORT_PICTURE */

static int construct_request(void *prompt, void *config,
		void *request)
{
	int ret = 0;

    model_prompt_t *model_prompt = (model_prompt_t *)prompt;
	char *text = model_prompt->content;
	prompt_image_t *img = &model_prompt->img;

	mode_type_t mode = TEXT;
	if (img->data.raw == NULL || img->data_len == 0) {
		mode = TEXT;
	} else {
		mode = PICTURE;
	}

	switch (mode) {
		case TEXT:
			ret = construct_text_request(prompt, config, request);
			break;
#if SUPPORT_PICTURE
		case PICTURE:
			ret = construct_picture_request(prompt, config, request);
			break;
#endif /* SUPPORT_PICTURE */
		default: break;
	}
	return ret;
}

static int send_request(void *_network, void *_request)
{
	network_t *network = (network_t *)_network;
	request_t *request = (request_t *)_request;
	int ret;

#if SUPPORT_SSL
	if (network->is_https) {
		SSL *ssl = network->ssl;
		if (request->header) {
			ret = SSL_write(ssl, request->header, request->header_len);
		}
		if (request->body) {
			ret = SSL_write(ssl, request->body, request->body_len);
		}
		if (ret <= 0) {
			perror("SSL_write failed");
			return -1;
		}
	} else
#endif
	{
		int sockfd = network->sockfd;
		if (request->header) {
			ret = send(sockfd, request->header, request->header_len, 0);
		}
		if (request->body) {
			ret = send(sockfd, request->body, request->body_len, 0);
		}
		if (ret == -1) {
			perror("Send failed");
			return -1;
		}
	}
    return 0;
}

static int _disconnect(void *_network)
{
	network_t *network = (network_t *)_network;

	int sockfd = network->sockfd;

#if SUPPORT_SSL
	if (network->is_https) {
		SSL *ssl = network->ssl;
		SSL_CTX *ctx = network->ctx;

		SSL_shutdown(ssl);

		SSL_free(ssl);
		SSL_CTX_free(ctx);
	}
#endif
    close(sockfd);

	return 0;
}

static int _connect(const char *host, void *_network)
{
	int sockfd = -1;
    struct sockaddr_in server_addr;
	network_t *network = (network_t *)_network;

	if (network == NULL) {
		AI_LOGE("param is invailed.\n");
		return -1;
	}

	AI_LOGD("2. create socket.\n");
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Socket creation failed");
        return -1;
    }

	int port = network->is_https? 443 : 80;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

	AI_LOGD("3. reslove %s's ip addr.\n", host);
    struct hostent *server = gethostbyname(host);
    if (server == NULL) {
        perror("Host not found");
        return -1;
    }
    bcopy((char *)server->h_addr, (char *)&server_addr.sin_addr.s_addr, server->h_length);

	AI_LOGD("4. tcp connect %s.\n", host);
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        return -1;
    }

#if SUPPORT_SSL
	if (network->is_https) {
		SSL_CTX *ctx;
		SSL_library_init();
		OpenSSL_add_all_algorithms();
		SSL_load_error_strings();

		ctx = SSL_CTX_new(TLS_client_method());
		if (ctx == NULL) {
			perror("SSL_CTX_new failed");
			return -1;
		}
		network->ctx = ctx;

		SSL *ssl;
		ssl = SSL_new(ctx);
		SSL_set_fd(ssl, sockfd);

		/* set SNI externd */
		const char *hostname = host;
		if (SSL_set_tlsext_host_name(ssl, hostname) != 1) {
			fprintf(stderr, "Error setting SNI\n");
			return -1;
		}

		AI_LOGD("5. ssl connect %s.\n", host);
		if (SSL_connect(ssl) != 1) {
			perror("SSL_connect failed");
			return -1;
		}

		network->ssl = ssl;
	}
#endif /* SUPPORT_SSL */

	network->sockfd = sockfd;

	return 0;
}

static int _process(void *network, void *prompt, void *config, void *recv_cb)
{
	assert_point(network);
	assert_point(prompt);
	assert_point(config);

	if (network == NULL || prompt == NULL || config == NULL) {
		AI_LOGE("invailed param.\n");
		return -1;
	}

    model_prompt_t *model_prompt = (model_prompt_t *)prompt;
	char *text = model_prompt->content;
	prompt_image_t *img = &(model_prompt->img);

#if SUPPORT_MULTI
	if (text)
		memcpy(user_request_buf, text, strlen(text));
#endif

	request_t request;
	INIT_REQUEST(request);
	construct_request(prompt, config, (void *)&request);

	print_char('-');
	AI_LOGD("6. ssl send https request info to server.\n");
	clock_gettime(CLOCK_MONOTONIC, &request_start);
    if (send_request(network, (void *)&request) != 0) {
		AI_LOGE("send request failed!\n");
		goto close;
    }
	DEINIT_REQUEST(request);
	print_char('-');

	AI_LOGD("7. recv http response info from server.\n");
	int ret = 0;
	response_t response = {0};
	int buf_size = 0;
_recv_response_header:
	AI_LOGD("7.1. recv http response header from server.\n");
	buf_size = MAX_RESPONE_HEAD_LEN;
	response.buf = (char *)malloc(buf_size);
	if (response.buf == NULL) {
		AI_LOGE("response_header_buf malloc failed.\n");
		goto close;
	}
	memset(response.buf, 0, buf_size);
	ret = recv_response_header(network, &response, buf_size);
	if (ret < 0) {
		goto close;
	} else {
		goto _parse_response_header;
	}

_parse_response_header:
	print_char('-');
	AI_LOGD("8.1. parse http response header info from server.\n");
	parse_response_header((void *)&response);
	free(response.buf);

	print_char('\n');
_recv_response_body: {
	int bytes_read = 0;
	if (response.is_chunked) {
		response.chunk_size = get_chunk_size(network);
		bytes_read = response.chunk_size + strlen("\r\n");
	} else {
		bytes_read = response.content_length;
	}

	if (response.is_chunked) {
		if (response.chunk_size == 0) {
			AI_LOGD("END OF STREAM.\n");
			goto close; //end of stream
		} else if (response.chunk_size < 0) {
			AI_LOGE("socket error.\n");
			goto close;
		}
	}

	buf_size = bytes_read + 1;
	response.buf = (char *)malloc(buf_size);
	if (response.buf == NULL) {
		AI_LOGE("response_body_buf malloc failed.\n");
		goto close;
	}
	memset(response.buf, 0, buf_size);
	ret = recv_response_body(network, &response, bytes_read);
	if (ret == 0) {
		goto _parse_response_body;
	} else {
		free(response.buf);
		goto close;
	}
}

_parse_response_body:
	AI_LOGD("8.2. parse http response body data from server.\n");
	ret = parse_response_body(&response, recv_cb);
	free(response.buf);
	if (ret < 0) {
		AI_LOGE("parse error.\n");
		goto close;
	} else if (ret >= 0) {
		if (response.is_chunked) {
			AI_LOGD("read next chunk.\n");
			goto _recv_response_body;
		}
		AI_LOGD("parse over.\n");
		goto close;
	}

close: {
#if SUPPORT_STAT_TOKEN
		clock_gettime(CLOCK_MONOTONIC, &response_end);
		double elapsed_time = (response_end.tv_sec - request_start.tv_sec) * 1000.0; // s -> ms
		elapsed_time += (response_end.tv_nsec - request_start.tv_nsec) / 1000000.0; // ns -> ms
		printf("\n\naverage: %d(tokens/s) cost: %0.3f(s) total tokens: %d\n", \
				(unsigned int)(total_tokens_num / (elapsed_time / 1000)), \
				elapsed_time / 1000, total_tokens_num);
#endif
#if SUPPORT_MULTI
		history_entry_t *history_entry;
		history_entry = find_free_historyEntry();
		add_to_historyTable(history_entry, user_request_buf, ai_response_buf);
		sort_historyTable();
		memset(user_request_buf, 0, strlen(user_request_buf));
		memset(ai_response_buf, 0, strlen(ai_response_buf));
		//dump_historyTable();
#endif
	}
    return 0;
}

int lm_init(lm_config *config, lm_handle *handle)
{
	int ret = 0;

	model_handle_t *model_handle = (model_handle_t *)malloc(sizeof(model_handle_t));
	if (model_handle == NULL) {
		AI_LOGE("%s %d malloc failed!\n", __func__, __LINE__);
		return LLM_ERROR_MEMORY;
	}

	char is_https = parse_protocol(config->url);
	if (is_https) {
		AI_LOGD("is https? %d.\n", is_https);
#if !SUPPORT_SSL
		AI_LOGE("not support ssl. url is https://xxx\n");
		free(model_handle);
		return LLM_ERROR_INVALID_PARAM;
#endif
	}

	int len = 0;
	/* host */
	const char *config_host = parse_host(config->url, &len);
	if (config_host == NULL || len == 0) {
		ret = LLM_ERROR_INVALID_PARAM;
		goto err_exit_0;
	}
	char *host = (char *)malloc(len + 1);
	if (host == NULL) {
		ret = LLM_ERROR_MEMORY;
		goto err_exit_0;
	}
	memset(host, 0, len + 1);
	memcpy((void *)host, (const void *)config_host, len);

	/* path */
	const char *config_path = parse_path(config->url, &len);
	if (config_path == NULL || len == 0) {
		ret = LLM_ERROR_INVALID_PARAM;
		goto err_exit_1;
	}
	char *path = (char *)malloc(len + 1);
	if (path == NULL) {
		ret = LLM_ERROR_MEMORY;
		goto err_exit_1;
	}
	memset(path, 0, len + 1);
	memcpy((void *)path, (const void *)config_path, len);

	/* model */
	len = strlen(config->model);
	char *model = (char *)malloc(len + 1);
	if (model == NULL) {
		ret = LLM_ERROR_MEMORY;
		goto err_exit_2;
	}
	memset(model, 0, len + 1);
	memcpy((void *)model, (const void *)config->model, len);

	/* api_key */
	len = strlen(config->api_key);
	char *api_key = (char *)malloc(len + 1);
	if (api_key == NULL) {
		ret = LLM_ERROR_MEMORY;
		goto err_exit_3;
	}
	memset(api_key, 0, len + 1);
	memcpy((void *)api_key, (const void *)config->api_key, len);

	model_handle->config.is_https = is_https;
	model_handle->config.host = host;
	model_handle->config.path = path;
	model_handle->config.model = model;
	model_handle->config.api_key = api_key;
	model_handle->init = NULL;
	model_handle->deinit = NULL;
	model_handle->connect = _connect;
	model_handle->disconnect = _disconnect;
	model_handle->process = _process;

	*handle = (lm_handle)model_handle;

#if SUPPORT_MULTI
	init_historyTable();
#endif

	return LLM_OK;

err_exit_4:
	free(api_key);
err_exit_3:
	free(model);
err_exit_2:
	free(path);
err_exit_1:
	free(host);
err_exit_0:
	free(model_handle);

	return ret;
}

int lm_generate(lm_handle handle, lm_prompt *prompt, lm_outputcallback cb, void *user_data)
{
	assert_point(handle);
	assert_point(prompt);

	network_t network;

	model_prompt_t model_prompt = {
		.content = prompt->content,
		.img = {
			.data.raw = (prompt->img == NULL? NULL : prompt->img->data.raw),
			.data_len = (prompt->img == NULL? 0 : prompt->img->data_len),
			.type = (prompt->img == NULL? 0 : prompt->img->type),
			.format = (prompt->img == NULL? 0 : prompt->img->format)
		}
	};

	recv_cb_t recv_cb = {
		.cb = (void *)cb,
		.user_data = user_data
	};

	print_char('-');
	model_handle_t *model_handle = (model_handle_t *)handle;
	AI_LOGD("1. connect server: %s.\n", model_handle->config.host);
	if (model_handle->connect(model_handle->config.host, (void *)&network)) {
		AI_LOGE("connect %s failed!\n", model_handle->config.host);
		return LLM_ERROR_CONNECT;
	}
	print_char('-');

	AI_LOGD("%s %s \n", model_handle->config.host,
			model_handle->config.model);
	model_handle->process((void *)&network, (void *)&model_prompt, \
			(void *)&model_handle->config, (void *)&recv_cb);

	AI_LOGD("9. disconnect server: %s.\n", model_handle->config.host);
	model_handle->disconnect((void *)&network);

	return LLM_OK;
}

void lm_free(lm_handle _handle)
{
	model_handle_t *handle = (model_handle_t *)_handle;
	free((void *)handle->config.host);
	free((void *)handle->config.path);
	free((void *)handle->config.model);
	free((void *)handle->config.api_key);
	free((void *)handle);
#if SUPPORT_MULTI
	deinit_historyTable();
#endif
}

