#ifndef __HTTP_SERVER_H
#define __HTTP_SERVER_H

/* config */
#define CONFIG_DEBUG_DUMP_FILE_CONTENT 0
#define CONFIG_DEBUG_DUMP_HTTP_REQUEST_INFO 1

#define CONFIG_HTTP_RESPONSE_HEADER_LEN 1024
#define CONFIG_HTTP_REQUEST_TOTAL_LEN 2048
#define CONFIG_HTTP_SUPPORT_RANGE_BYTES 1

#define CONFIG_FILE_PATH_LEN 256
#define CONFIG_FILE_NAME_LEN 128

#define CONFIG_FILELIST_CHECK 1
#define CONFIG_SEND_FILE_WITH_ZERO_COPY 1
#define CONFIG_SEND_FILE_WITH_RANGE_BYTES \
	CONFIG_HTTP_SUPPORT_RANGE_BYTES
#define CONFIG_SUPPORT_MULTIPART_RANGE_BYTES \
	CONFIG_SEND_FILE_WITH_RANGE_BYTES

#define CONFIG_TEST_HTTP_SERVER 0

#define CONFIG_DEFAULT_FILE_DIR "/mnt/UDISK"
#define CONFIG_DEFAULT_FILELIST_NAME "media.config"
#define CONFIG_DEFAULT_BASE_URL "/files/"

#define DIR_GPT_HEAD_LEN 16
#define DIR_GPT_ENTRY_LEN 40
#define DIR_GPT_FILE_NAME_LEN 32

/*********/

#include "http.h"

enum {
    JPG_FILE  = 0,
    TEXT_FILE = 1,
    MP4_FILE  = 2,

    MAX_TYPE
};

enum {
    TASK_INIT,
    TASK_CREATED,
    TASK_RUNNING,
    TASK_EXITED
};

enum {
	IS_NOACCESS = -1,
	IS_FILES = 0,
	IS_DIR = 1,
	IS_OTHER = 2,
};

typedef enum {
	BAD_REQUEST,
	NOT_FOUND,
	INTERNAL_ERROR,
	OK,
} STATUS_CODE;

/* thread data */
typedef struct {
	void *data1;
} task_data_t;

typedef struct {
	long long  size;
	int  type;
	int  high;
	int  width;
	char create_time[32];
} file_info_t;

#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
typedef struct {
	long long start;
	long long end;
	long long total;
} content_range_t;
#endif

typedef struct {
	char file_name[CONFIG_FILE_NAME_LEN];
#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
	content_range_t range_bytes;
#endif
} request_info_t;

typedef struct {
	char *desc;
	int (*get)(int argc, void *arg);
	int (*post)(int argc, void *arg);
	int (*head)(int argc, void *arg);
} request_ops_t;

typedef struct {
	request_info_t info;
	request_ops_t *ops;
} request_t;

typedef struct {
	int status_code;
	int content_type;
	long long content_length;
#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
	content_range_t range;
#endif
} response_info_t;

int  fileser_start(void);
void fileser_stop(void);

#endif /* __HTTP_SERVER_H */
