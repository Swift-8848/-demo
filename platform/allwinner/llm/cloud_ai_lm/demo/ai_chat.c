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
#include "ai_chat.h"

static unsigned char *read_file_to_buffer(const char *file_path, size_t *file_size)
{
	const char *input_filename = file_path;
	FILE *file = fopen(input_filename, "rb");
	if (file == NULL) {
		perror("open file failed.");
		return NULL;
	}

	fseek(file, 0, SEEK_END);
	*file_size = (size_t)ftell(file);
	fseek(file, 0, SEEK_SET);

	printf("file size: %d\n", *file_size);

	if (*file_size > MAX_FILE_SIZE) {
		printf("file is too big, support max %d bytes.\n", MAX_FILE_SIZE);
		fclose(file);
		return NULL;
	}

	unsigned char *file_buffer = (unsigned char *)malloc(*file_size);
	if (file_buffer == NULL) {
		perror("file_buffer malloc failed.");
		fclose(file);
		return NULL;
	}
	memset(file_buffer, 0, *file_size);

	size_t bytes_read = fread(file_buffer, 1, *file_size, file);
	if (bytes_read != *file_size) {
		printf("Error reading file: expected %zu bytes, but read %zu bytes.\n", *file_size, bytes_read);
	}
	fclose(file);

	return file_buffer;
}

static int free_file_buffer(void *file_buffer)
{
	if (file_buffer) {
		free(file_buffer);
	}

	return 0;
}

static int output_ai_response(char *token, void *user_data)
{
	(void)user_data;

	printf("%s", token);

	fflush(stdout);

	return 0;
}

static void *process_thread(void *arg)
{
	param_t *param = (param_t *)arg;

	lm_generate((lm_handle)(param->model_handle), &(param->prompt), output_ai_response, NULL);

    return NULL;
}

void *user_input(void *arg)
{
	lm_handle handle = (lm_handle)arg;
    char input[MAX_USR_INTPUT_BUF_SIZE];

	param_t param = {
		.model_handle = (void *)handle,
		.prompt = {
			.content = input,
			.img = NULL
		}
	};

	static mode_type_t mode = TEXT;
	unsigned char *file_buffer = NULL;
	size_t file_size = 0;

    while (1) {
		printf("\n*************************************************************\n");
		printf("\n请输入问题 (输入 'exit' 退出对话，输入 'stop' 取消当前请求): \n");
		fgets(input, sizeof(input), stdin);
		input[strcspn(input, "\n")] = '\0';
		printf("> %s\n", input);

		if (strcmp(input, "exit") == 0) {
			break;
		}

		if (input[0] == '\0')
			continue;

		if (strcmp(input, "text") == 0) {
			mode = TEXT;
			printf("\n文本理解模式\n");
			continue;
		} else if (strcmp(input, "picture") == 0) {
			mode = PICTURE;
			printf("\n图片理解模式\n");
			continue;
		}

		if (mode == PICTURE) {
#define PICTURE_PATH "/etc/ailm/01.jpg"
			file_buffer = read_file_to_buffer(PICTURE_PATH, &file_size);

			static prompt_image image;
			image.data.raw = file_buffer;
			image.data_len = file_size;
			image.type = LM_PROMPT_IMG_RAW;
			image.format = LM_PROMPT_JPEG;

			param.prompt.img = &image;
		} else {
			param.prompt.img = NULL;
		}

		pthread_t request_thread;
		pthread_create(&request_thread, NULL, process_thread, (void *)&param);
		pthread_join(request_thread, NULL);
		if (mode == PICTURE) {
			free_file_buffer(file_buffer);
		}
    }
    return NULL;
}

int main(void)
{
	printf("Deepseek ai test demo start!\n");

	int ret = 0;

	FILE *file = fopen("/etc/ailm/ailm.config", "r");
	if (file == NULL) {
		perror("open ailm.config failed.");
		printf("todo:\n");
		printf("1.mkdir -p /etc/ailm\n");
		printf("2.touch ailm.config\n");
		printf("3.echo URL:{https://xxxx.com/xxxxx} >> ailm.config\n"\
				"echo MODEL:{xxxx} >> ailm.config\n"\
				"echo API_KEY:{xxxxx} >> ailm.config\n");
		exit(1);
	}
	char line[128] = {0};
	char url[256] = {0}, model[256] = {0}, api_key[256] = {0};
	char *a,*b; int len;
	while (fgets(line, sizeof(line), file)) {
		if (strstr(line, "URL:{")) {
			a = strstr(line, "URL:{") + strlen("URL:{");
			b = strchr(line, '}');
			if (b) {
				len = b - a;
				memcpy(url, a, len);
			}
			continue;
		}
		if (strstr(line, "MODEL:{")) {
			a = strstr(line, "MODEL:{") + strlen("MODEL:{");
			b = strchr(line, '}');
			if (b) {
				len = b - a;
				memcpy(model, a, len);
			}
			continue;
		}
		if (strstr(line, "API_KEY:{")) {
			a = strstr(line, "API_KEY:{") + strlen("API_KEY:{");
			b = strchr(line, '}');
			if (b) {
				len = b - a;
				memcpy(api_key, a, len);
			}
			continue;
		}
	}
	fclose(file);

	lm_handle handle = NULL;
	lm_config config;

	printf("url:%s len: %d\n", url, strlen(url));
	printf("model:%s len: %d\n", model, strlen(model));
	config.url = url;
	config.model = model;
	config.api_key = api_key;

	ret = lm_init(&config, &handle);
	if (ret != LLM_OK) {
		printf("lm_init failed!\n");
		exit(1);
	}

	pthread_t input_thread;
	pthread_create(&input_thread, NULL, user_input, handle);
	pthread_join(input_thread, NULL);

	printf("Deepseek ai test demo exit.\n");

	lm_free(handle);

	return 0;
}
