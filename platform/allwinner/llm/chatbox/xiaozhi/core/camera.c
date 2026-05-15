#include "camera.h"
#include "mcp_server.h"
#include "http.h"
#include "log.h"
#include "task.h"
#include "mac.h"
#include <fcntl.h>
#include "mpp_camera.h"

#define MAX_URL_LEN 256
#define MAX_TOKEN_LEN 256
char g_explain_url[MAX_URL_LEN] = {0};
char g_explain_token[MAX_TOKEN_LEN] = {0};

static int camera_tool_func(PropertyList* args, int id, void* cb_data, char** result);

static Property camera_tool_property = {
		.name = "question",
		.type = kPropertyTypeString
};

struct McpTool camera_tool = {
    .name = "self.camera.take_photo",
    .description = "Take a photo and explain it. Use this tool after the user asks you to see something.\n"
                    "Args:\n"
                    "  `question`: The question that you want to ask about the photo.\n"
                    "Return:\n"
                    "  A JSON object that provides the photo information.",
    .properties = {.properties = &camera_tool_property, .count = 1},
    .callback = camera_tool_func,
};

int camera_set_explain_url(char *url, char *token)
{
	/* url */
	if (strlen(url) + 1 >= MAX_URL_LEN) {
		CHATBOX_ERROR("url is too long. >= (%d)\n", MAX_URL_LEN - 1);
		return -1;
	}

	memset(g_explain_url, 0, MAX_URL_LEN);
	memcpy(g_explain_url, url, strlen(url));

	/* token */
	if (strlen(token) + 1 >= MAX_TOKEN_LEN) {
		CHATBOX_ERROR("token is too long. >= (%d)\n", MAX_TOKEN_LEN - 1);
		return -1;
	}

	memset(g_explain_token, 0, MAX_TOKEN_LEN);
	memcpy(g_explain_token, token, strlen(token));

	return 0;
}

void camera_get_explain_url(char **url, char **token)
{
	*url = g_explain_url;
	*token = g_explain_token;
}

int camera_read_file_info(size_t *file_size)
{
 	FILE *file = fopen(JPG_FILE, "rb");
    if (!file) {
        perror("Unable to open file");
        CHATBOX_ERROR("file path: %s\n", JPG_FILE);
        return -1;
    }

    fseek(file, 0, SEEK_END);
    *file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

	CHATBOX_INFO("%s size is: %d.\n", JPG_FILE, *file_size);

	fclose(file);

	return 0;
}

int camera_send_file_question_recv_result(char *url, char *token, char *mac, char *uuid, \
				size_t file_size, char *file_content, char *question, char **result)
{
	int bytes_sent = 0;

	if (file_size <= 0) {
		CHATBOX_ERROR("invalid param. file_size: %d\n", file_size);
		return -1;
	}

	http_ctx_t *http_ctx = http_open(url);
	if (http_ctx == NULL) {
		CHATBOX_ERROR("http open failed.\n");
		return -1;
	}

	char boundary[] = "----AW_CAMERA_BOUNDARY";
	char form_data[512] = {0};
	int form_data_size = snprintf(form_data, sizeof(form_data),
		"--""%s""\r\n"
		"Content-Disposition: form-data; name=\"question\"""\r\n"
		"\r\n"
		"%s""\r\n"
		"--""%s""\r\n"
		"Content-Disposition: form-data; name=\"file\"; filename=\"camera.jpg\"""\r\n"
		"Content-Type: image/jpeg\r\n"
		"\r\n", boundary, question, boundary);

	char multipart_footer[128] = {0};
	int multipart_footer_size = snprintf(multipart_footer, sizeof(multipart_footer),
		"\r\n--""%s""--\r\n", boundary);

	size_t post_data_size = form_data_size + multipart_footer_size + file_size;

	char ext_h[512] = {0};
	snprintf(ext_h, sizeof(ext_h),
			"Content-Type: multipart/form-data; boundary=%s\r\n"
			"Authorization: Bearer %s\r\n"
			"Device-Id: %s\r\n"
			"Client-Id: %s\r\n",
			boundary, token, mac, uuid);

	http_post(http_ctx, url, ext_h, NULL, post_data_size);

	CHATBOX_INFO("http post body:\n%s \n size: %d\n", form_data, form_data_size);
	bytes_sent = http_write(http_ctx, form_data, form_data_size);
	if (bytes_sent < 0) return -1;
	CHATBOX_INFO("http post-bytes_sent: %d\n", bytes_sent);

	if (file_content == NULL) {
		int file_fd = open(JPG_FILE, O_RDONLY);
		if (file_fd == -1) {
			perror("Unable to open file");
			CHATBOX_ERROR("file path: %s\n", JPG_FILE);
			return -1;
		}

		int ret = http_sendfile(http_ctx, file_fd, file_size);

		if (ret != file_size) {
			close(file_fd);
			CHATBOX_ERROR("sendfile failed.\n");
			return -1;
		}

		CHATBOX_INFO("send file: %s (%d) successfully!\n", JPG_FILE, ret);

		close(file_fd);
	} else {
		CHATBOX_INFO("http post file size: %d\n", file_size);
		bytes_sent = http_write(http_ctx, file_content, file_size);
		if (bytes_sent < 0) return -1;
		CHATBOX_INFO("http post-bytes_sent: %d\n", bytes_sent);
	}

	CHATBOX_INFO("http post body:\n%s \n size: %d\n", multipart_footer, multipart_footer_size);
	bytes_sent = http_write(http_ctx, multipart_footer, multipart_footer_size);
	if (bytes_sent < 0) return -1;
	CHATBOX_INFO("http post-bytes_sent: %d\n", bytes_sent);

	if (http_recv_response(http_ctx, NULL) == 0) {
		if (*result) free(*result);
		*result = (char *)malloc(http_ctx->response.content_length + 1);
		memset(*result, 0, http_ctx->response.content_length + 1);
		memcpy(*result, http_ctx->response.buf, http_ctx->response.content_length);
	}

	http_close(http_ctx);

	return 0;
}

int camera_explain(char *url, char *token, char *question, char **result, size_t _file_size, char *_file_content)
{
	size_t file_size = 0;
	char *file_content = NULL;
    int ret;

    if (_file_size > 0 && _file_content) {
		CHATBOX_INFO("%s will use memory.\n", __func__);
		file_size = _file_size;
		file_content = _file_content;
	} else {
		CHATBOX_INFO("%s will use file.\n", __func__);
		ret = camera_read_file_info(&file_size);
		 if (ret) {
			CHATBOX_ERROR("%s read file info failed.\n", __func__);
			return -1;
		}
		file_content = NULL;
	}

	if ((url && strlen(url) > 0) && (token && strlen(token) > 0)) {
		char mac[18] = {0};
		if (get_dev_mac(mac, 18)) {
			CHATBOX_ERROR("get mac failed.\n");
			return -1;
		}
		char *uuid = get_uuid();
		if (uuid == NULL) {
			CHATBOX_ERROR("get uuid failed.\n");
			return -1;
		}
		ret = camera_send_file_question_recv_result(url, token, mac, uuid, \
				file_size, file_content, question, result);
		if (ret) {
			CHATBOX_ERROR("%s explain failed.\n", __func__);
			return -1;
		}
	} else {
		CHATBOX_ERROR("explain url\token is NULL or len is 0.\n");
		return -1;
	}

	return 0;
}

int camera_capture(PropertyList* args, void* cb_data, void *pic_data)
{
	CHATBOX_INFO("camera_capture...\n");
	int ret = mpp_camera_capture(pic_data);
	if (ret == 0) {
		CHATBOX_INFO("camera_capture success.\n");
	} else {
		CHATBOX_INFO("camera_capture failed.\n");
	}
	CHATBOX_INFO("camera_capture over.\n");
	return ret;
}

static int camera_tool_func(PropertyList* args, int id, void* cb_data, char** result)
{
	/* parse args */
	bool args_bool = false;
	int  args_int = 0;
	char *args_str = NULL;
	int counts = args->count;
	for (int i = 0; i < args->count; i++) {
		switch (args->properties[i].type) {
			case kPropertyTypeBoolean:
				args_bool = args->properties[i].value.bool_val;
				CHATBOX_INFO("args bool: %s\n", args_bool==true? "true":"false");
				break;
			case kPropertyTypeInteger: {
				args_int = args->properties[i].value.int_val;
				CHATBOX_INFO("args int: %d\n", args_int);
				break;
			}
			case kPropertyTypeString:
				args_str = args->properties[i].value.str_val;
				CHATBOX_INFO("args str: %s\n", args_str);
				break;
		}
	}
	mpp_camera_pic *camera_pic = NULL;
	camera_pic = calloc(1, sizeof(mpp_camera_pic));
	camera_pic->pic_save_flags = 0; /* not save jpeg, if went to save jpeg, need set this flags to 1 */
	/* capture */
	int ret = camera_capture(args, cb_data, (void *)camera_pic);
	if (ret) goto exit;

	/* explain */
	char *explain_url = NULL;
	char *explain_token = NULL;

	camera_get_explain_url(&explain_url, &explain_token);

	ret = camera_explain(explain_url, explain_token, args_str, result, camera_pic->pic_size, camera_pic->pic_buff);
	if (ret) goto exit;

exit:
	if (ret) {
        static char error_message[128] = {0};
		snprintf(error_message, sizeof(error_message), "{\"success\": false, \"message\": \"Failed to capture photo\"}");
		*result = error_message;
	}
	if (camera_pic->pic_buff) free(camera_pic->pic_buff);
	if (camera_pic) free(camera_pic);
	return ret;
}

int camera_init(void)
{
	mpp_camera_init();
	return 0;
}

int camera_deinit(void)
{
	mpp_camera_deinit();
	return 0;
}
