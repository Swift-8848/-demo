#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/types.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <aglink_log.h>
#include <time.h>
#include <libgen.h>
#include <sys/stat.h>
#include <cjson/cJSON.h>
#include <ftw.h>

//to do 0: after transform end, 821 should recv a downover flag from app. now the downover is not real downover state.
//to do 1: resource path is configurable. now it is not configurable.
//to do 2: to test send big file by sendfile api.

#include "file_ser.h"

static uint8_t task_state = TASK_INIT;

static pthread_mutex_t file_lock;
static pthread_mutex_t bitmap_lock;

static uint8_t file_server_exit = 0;
static uint8_t process_exit = 0;
static uint8_t do_http_open = 0;

static uint32_t sent_files;
static uint32_t total_files;

/* is text file */
static int is_text(FILE *file)
{
    unsigned char c;
    while (fread(&c, 1, 1, file) == 1) {
        /* if th char do not print, think it is obinary file */
        if (!isprint(c) && !isspace(c)) {
            return 0;  /* is not text file */
        }
    }
    return 1;  /* is text file */
}

/* is png file */
static int is_png(FILE *file)
{
    unsigned char header[4];
    fread(header, 1, 4, file);
    return (header[0] == 0x89 && header[1] == 0x50 && header[2] == 0x4E && header[3] == 0x47);
}

/* is jpeg file */
static int is_jpeg(FILE *file)
{
    unsigned char header[3];
    fread(header, 1, 3, file);
    return (header[0] == 0xFF && header[1] == 0xD8 && header[2] == 0xFF);
}

/* is gif file */
static int is_gif(FILE *file)
{
    unsigned char header[4];
    fread(header, 1, 4, file);
    return (header[0] == 0x47 && header[1] == 0x49 && header[2] == 0x46 && header[3] == 0x38);
}

static int is_mp4(FILE *file)
{
    /* read 4 bytes of file's star. magic of mp4 file is "ftyp" */
    char buffer[16];
    size_t bytesRead = fread(buffer, 1, 16, file);

    if (bytesRead < 16) {
        return 0;  /* if file's content < 4 bytes, it meaning the file is not mp4 file */
    }

    /* checking the start of files is "ftyp" */
	for(int i = 0; i <= (16 - 4); i ++) {
		if (buffer[i + 0] == 'f' && buffer[i + 1] == 't' && buffer[i + 2] == 'y' && buffer[i + 3] == 'p') {
			return 1;  /* is mp4 file */
		}
	}

    return 0;  /* is not mp4 file */
}

#if CONFIG_FILELIST_CHECK
static int check_access(const char *path, long timeout_ms)
{
	struct timeval start_time, current_time;
	long elapsed_time_ms = 0;

	gettimeofday(&start_time, NULL);

	while (1) {
		if (access(path, W_OK) == 0)
			return (int)elapsed_time_ms;

		gettimeofday(&current_time, NULL);
		elapsed_time_ms = (current_time.tv_sec - start_time.tv_sec) * 1000L +
						  (current_time.tv_usec - start_time.tv_usec) / 1000L;

		if (elapsed_time_ms >= timeout_ms)
			return -1;

		usleep(10 * 1000);
	}
}
#endif

uint64_t download_bitmap;
#define SET_DOWNLOADING() \
({ \
	int8_t task_id = -1; \
	uint64_t temp_bitmap = download_bitmap; \
	for (int i = 0; i < sizeof(download_bitmap); i ++) { \
		temp_bitmap = download_bitmap; \
		temp_bitmap &= 1 << i; \
		if (temp_bitmap == 0) { \
			task_id = i; \
			download_bitmap |= 1 << task_id; \
			break; \
		} \
	} \
	task_id; \
})

#define CLEAR_DOWNLOADING(BI) \
do { \
	if ((BI) < 0) break; \
	BI=(BI)>63?0:(BI); \
	download_bitmap &= ~(1 << (BI)); \
} while(0)

static int filelist_check(const char *filelist_path)
{
	/*This note needs to be improved to consider
	 * that the temp file cannot be created when
	 * there is not enough disk space
	 * */
#if 0
	char file_name[CONFIG_FILE_NAME_LEN] = {0};
	char file_path[CONFIG_FILE_PATH_LEN] = {0};
	char tempfile_path[CONFIG_FILE_PATH_LEN] = {0};
	char *dir = CONFIG_DEFAULT_FILE_DIR;

	FILE *filelist = fopen(filelist_path, "r");
	if (filelist == NULL) {
		perror("open file_list failed.");
		return -1;
	}

	sprintf(tempfile_path, "%s/%s", dir, "temp.txt");
	FILE *temp_file = fopen(tempfile_path, "w");
	if (temp_file == NULL) {
		perror("open file failed.");
		fclose(filelist);
		return -1;
	}

	while (fgets(file_name, sizeof(file_name), filelist)) {
		file_name[strcspn(file_name, "\r")] = 0;
		file_name[strcspn(file_name, "\n")] = 0;
		sprintf(file_path, "%s/%s", dir, file_name);

		if (access(file_path, F_OK) == 0) {
			fprintf(temp_file, "%s\n", file_name);
			//AGLINK_INFO("File exists: %s\n", file_name);
		} else {
			AGLINK_INFO("|File does not exists: %s|\n", file_path);
		}
	}

	fclose(filelist);
	fclose(temp_file);

	if (remove(filelist_path) != 0) {
		perror("remove failed.");
		return -1;
	}

	if (rename(tempfile_path, filelist_path) != 0) {
		perror("rename failed.");
		return -1;
	}

#endif
	return 0;
}

static int filelist_flush(const char *filelist_path)
{
    FILE *file = fopen(filelist_path, "w");
    if (file == NULL) {
        AGLINK_INFO("file path: %s\n", filelist_path);
        perror("Failed to open file");
        return -1;
    }

	fclose(file);

	return 0;
}

/* delete line that contains the specified string in the file */
static int filelist_delete(const char *filelist_path, char *str_to_delete)
{
    FILE *file, *temp_file;
    char tempfile_path[CONFIG_FILE_PATH_LEN] = {0};
    char *dir = CONFIG_DEFAULT_FILE_DIR;

    /* open source file */
    file = fopen(filelist_path, "r");
    if (file == NULL) {
        perror("Failed to open file");
        AGLINK_INFO("file path: %s\n", filelist_path);
		return -1;
    }

    /* open a temp file */
    char randnumber_str[24] = {0};
    unsigned int seed = (unsigned int)time(NULL) + (unsigned int)pthread_self();
    int random_number = rand_r(&seed);

    sprintf(randnumber_str, "%d", random_number);

    sprintf(tempfile_path, "%s/%s_%s", dir, randnumber_str, "temp.txt");
    temp_file = fopen(tempfile_path, "w");
    if (temp_file == NULL) {
        perror("Failed to open file");
        AGLINK_INFO("file path: %s\n", tempfile_path);
        fclose(file);
		return -1;
    }
    AGLINK_INFO("open temp file: %s\n", tempfile_path);

    char line[CONFIG_FILE_NAME_LEN] = {0};
    while (fgets(line, sizeof(line), file)) {
        /* if current line do not contains specified string, writing the line to temp file */
        if (strstr(line, str_to_delete) == NULL) {
            fputs(line, temp_file);
			//AGLINK_INFO("write str(%s) to %s\n", line, tempfile_path);
        }
    }

    /* close file */
    fclose(file);
    fclose(temp_file);

    /* remove source file and rename temp file */
    if (remove(filelist_path) == 0) {
        if (rename(tempfile_path, filelist_path) == 0) {
            AGLINK_INFO("String removed successfully.\n");
        } else {
            perror("Error renaming temporary file");
            AGLINK_INFO("file path: %s\n", tempfile_path);
        }
    } else {
        perror("Error removing original file");
    }

	/* sync */
    file = fopen(filelist_path, "r");
    if (file == NULL) {
        perror("Failed to open file");
        AGLINK_INFO("file path: %s\n", filelist_path);
    } else {
        fflush(file);
        int fd = fileno(file);
        if (fsync(fd) == -1) {
            perror("Failed to sync file");
        }
        fclose(file);
    }

    AGLINK_INFO("delete string(%s) of %s successfully.\n", str_to_delete, filelist_path);

	return 0;
}

static int filelist_count(const char *filelist_path)
{
    int valid_line_count = 0;

    const char *keystr[] = {".jpg", ".JPG", ".png", ".PNG", ".mp4", ".MP4", ".opus", ".OPUS"};

    FILE *file = fopen(filelist_path, "r");
    if (file == NULL) {
        perror("Failed to open file");
        return 0;
    }

    /* read file by line */
    char line[CONFIG_FILE_NAME_LEN];
    while (fgets(line, sizeof(line), file)) {
        for (int i = 0; i < sizeof(keystr) / sizeof(keystr[0]); i ++) {
            if (strstr(line, keystr[i]) != NULL) {
                valid_line_count++;
                break;
            }
        }
    }

    AGLINK_INFO("Number of valid lines: %d\n", valid_line_count);

    fclose(file);

    return valid_line_count;
}

static int _delete_dir_cb(const char *path, const struct stat *sb, int type, struct FTW *ftwb)
{
    if (type == FTW_DP) {
        if (rmdir(path) == -1) {
            perror("rmdir");
            return -1;
        }
    } else if (type == FTW_F || type == FTW_SL) {
        if (remove(path) == -1) {
            perror("remove");
            return -1;
        }
    }
    return 0;
}

static int _delete_dir(const char *path)
{
	return nftw(path, _delete_dir_cb, 64, FTW_DEPTH | FTW_PHYS);
}

static int fileser_delete_files(char *filepath)
{
	struct stat statbuf;

	AGLINK_INFO("remove file: %s\n", filepath);

	if (stat(filepath, &statbuf) == -1) {
		perror("Failed to stat file");
		goto error_exit;
	}
	if (S_ISREG(statbuf.st_mode)) {
		if (remove(filepath) != 0) {
			AGLINK_INFO("remove file: %s failed.\n", filepath);
			perror("remove file failed.");
			goto error_exit;
		}
	} else if (S_ISDIR(statbuf.st_mode)) {
		if (_delete_dir(filepath)) {
			AGLINK_INFO("remove dir: %s failed.\n", filepath);
			perror("failed to delete dir");
			goto error_exit;
		}
	} else {
		perror("Failed to delete dir");
		goto error_exit;
	}

	return 0;
error_exit:
	return -1;
}

static int fileser_read_file_info(const char *file_path, file_info_t *file_info)
{
	if (file_path == NULL || file_info == NULL) {
		AGLINK_ERROR("Invalid param.\n");
		return -1;
	}

    FILE *file = fopen(file_path, "rb");
    if (!file) {
        AGLINK_INFO("file path: %s\n", file_path);
        perror("Unable to open file");
        return -1;
    }

    if (is_jpeg(file)) {
        file_info->type = JPG_FILE;
    } else if (is_mp4(file)) {
        file_info->type = MP4_FILE;
    } else {
        file_info->type = TEXT_FILE;
    }

    fseek(file, 0, SEEK_END);
    file_info->size = ftello(file);
    fseek(file, 0, SEEK_SET);

    const char *file_str[MAX_TYPE] = { "JPG", "TEXT", "MP4" };
    AGLINK_INFO("file path: %s file path_len: %d file size: %lld file type: %s\n",
				file_path, strlen(file_path), file_info->size,
				file_info->type < MAX_TYPE? file_str[file_info->type] : "UNKOWN");

	/* get other info
	 * todo
	 */
	/* get file_name, it means creating time of file */
	char *file_name_s = strstr(file_path, CONFIG_DEFAULT_FILE_DIR);
	if (file_name_s) {
		file_name_s += strlen(CONFIG_DEFAULT_FILE_DIR) + 1; // skip '/'
		AGLINK_INFO("file_name_s: %s\n", file_name_s);
		char *file_name_e = strchr(file_name_s, '.');
		if (file_name_e) {
				char file_name_l = file_name_e - file_name_s;
				if (file_name_l > sizeof(file_info->create_time)) {
					AGLINK_ERROR("create_time buffer is too small < %d.\n", file_name_l);
					return -1;
				}
				memcpy(file_info->create_time, file_name_s, file_name_l);
				AGLINK_INFO("file path: %s create time: %s\n", file_path, file_info->create_time);
		} else {
			file_info->create_time[1] = 0x1;
			file_info->create_time[0] = 0x0;
			file_info->create_time[2] = 0x2;
			file_info->create_time[3] = 0x3;
			AGLINK_ERROR("unkown file's(%s) create_time.\n", file_path);
		}
	} else {
		AGLINK_ERROR("parse error! file_path: %s\n", file_path);
		return -1;
	}

	fclose(file);

    return 0;
}

static int fileser_send_file(void *_session, const char *file_path, long long _offset, long long file_size)
{
	http_session_t *session = (http_session_t *)_session;

	struct timespec start, end;
	long start_ms = 0, end_ms = 0, cost_ms = 0;

	clock_gettime(CLOCK_MONOTONIC, &start);

#if CONFIG_SEND_FILE_WITH_ZERO_COPY
	{
		int file_fd = open(file_path, O_RDONLY);
		if (file_fd == -1) {
			perror("Unable to open file");
			AGLINK_INFO("file path: %s\n", file_path);
			return -1;
		}

		long long bytes_sent = http_sendfile(session, &file_fd, _offset, file_size, -1);

		if (bytes_sent < 0 || bytes_sent != file_size) {
			AGLINK_ERROR("send file failed.\n");
			close(file_fd);
			return -2;
		}

		close(file_fd);
	}
#else /* CONFIG_SEND_FILE_WITH_ZERO_COPY */
	{
		FILE *file = fopen(file_path, "rb");
		if (!file) {
			perror("Unable to open file");
			AGLINK_INFO("file path: %s\n", file_path);
			return -1;
		}
		/* save file's content */
		char *file_content = (char *)malloc(file_size + 1);
		if (!file_content) {
			perror("Unable to allocate memory for file content");
			fclose(file);
			return -3;
		}

		fread(file_content, 1, file_size, file);
		file_content[file_size] = '\0';  /* add end char of string */
#if CONFIG_DEBUG_DUMP_FILE_CONTENT
		for (long long i = 0; i * 16 < file_size; i ++) {
			for (int j = 0; j < 16; j ++)
				AGLINK_INFO("%2x ", file_content[(i * 16) + j]);
			AGLINK_INFO("\n");
		}
#endif

		char *data = file_content;
		long long bytes_sent = 0, total_bytes_sent = 0, offset = _offset;
		while (total_bytes_sent < file_size) {
			long long data_size = file_size - total_bytes_sent;
#define MAX_SEND_SIZE_ONCE (int)((unsigned int)~0 >> 1)
			data_size = data_size > MAX_SEND_SIZE_ONCE? MAX_SEND_SIZE_ONCE : data_size;

			bytes_sent = http_write(session, data + offset, data_size, 15000);

			if (bytes_sent < 0) {
				free(file_content);
				fclose(file);
				return -2;
			}

			total_bytes_sent += bytes_sent;
			offset += bytes_sent;
		}

		free(file_content);
		fclose(file);
	}
#endif /* CONFIG_SEND_FILE_WITH_ZERO_COPY */

	clock_gettime(CLOCK_MONOTONIC, &end);
	start_ms = start.tv_sec * 1000 + start.tv_nsec / 1000000;
	end_ms = end.tv_sec * 1000 + end.tv_nsec / 1000000;
	cost_ms = end_ms - start_ms;
	cost_ms = cost_ms > 1? cost_ms : 1;

	AGLINK_INFO("(%lld) %ldms.  %fKbytes/s\n", file_size, cost_ms, (double)file_size/cost_ms);
	AGLINK_INFO("file(%s) sent successfully.\n", file_path);

    return 0;
}

static int fileser_set_http_header(char *response_header, response_info_t *response_info)
{
	if (response_info == NULL || response_header == NULL)
		return -1;

	int status_code = response_info->status_code;
	char *status_code_str = NULL;
	switch (status_code) {
		case 200: status_code_str = "200 OK"; break;
#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
		case 206: status_code_str = "206 Partial Content"; break;
#endif
		case 400: status_code_str = "400 Bad Request"; break;
		case 404: status_code_str = "404 Not Found"; break;
		default: status_code_str = "200 OK"; break;
	}

	int content_type = response_info->content_type;
	char *content_type_str = NULL;
    switch (content_type) {
        case JPG_FILE: content_type_str = "image/jpeg"; break;
        case TEXT_FILE: content_type_str = "text/plain"; break;
        case MP4_FILE: content_type_str = "video/mp4"; break;
        default: content_type_str = "text/plain"; break;
    }

	long long content_length = response_info->content_length;

    int len = snprintf(response_header, CONFIG_HTTP_RESPONSE_HEADER_LEN,
             "HTTP/1.1 %s\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %lld\r\n"
             "Connection: close\r\n"
             "Access-Control-Allow-Origin: *\r\n",
             status_code_str, content_type_str, content_length);

#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
	if (status_code == 206) { /* it means use range_bytes */
		len += snprintf(response_header + len, (CONFIG_HTTP_RESPONSE_HEADER_LEN - len),
			 "Content-Range: bytes %lld-%lld/%lld\r\n"
			 "Accept-Ranges: bytes\r\n",
			 response_info->range.start,
			 response_info->range.end,
			 response_info->range.total);
	}
#endif

	len += snprintf(response_header + len, (CONFIG_HTTP_RESPONSE_HEADER_LEN - len),
             "\r\n");

	AGLINK_INFO("%s response header: \n%s\n", __func__, response_header);

	return 0;
}

static int check_path(const char *path)
{
    struct stat path_stat;

    if (stat(path, &path_stat) == 0) {
        if (S_ISDIR(path_stat.st_mode)) {
			return IS_DIR;
        } else if (S_ISREG(path_stat.st_mode)) {
			return IS_FILES;
        } else {
			return IS_OTHER;
        }
    } else {
        perror("is not found");
		return IS_NOACCESS;
    }
}

#if CONFIG_SEND_FILE_WITH_RANGE_BYTES
static int fileser_send_one_file_with_range_bytes(char *file_path, long long start, \
		long long end, void *session)
{
	file_info_t file_info = {0};
	int ret = fileser_read_file_info(file_path, &file_info);
	if (ret == -1) {
		return ret;
	}

	long long file_size = file_info.size; int file_type = file_info.type;
	if (start == 0 && end == 0) {
		start = 0; end = file_size - 1;
	} else if (start > 0 && end == 0) {
		start = start; end = file_size - 1;
	} else if (start == 0 && end > 0) {
		start = 0; end = (end >= file_size? (file_size - 1) : end);
	} else if (start >= file_size || start > end) {
		AGLINK_ERROR("error! start:%lld is error.\n", start);
		return -1;
    } else if (start >= 0 && end > start) {
		start = start; end = (end >= file_size? (file_size - 1) : end);
	} else {
		AGLINK_ERROR("unkown error in (%s %d).\n", __func__, __LINE__);
		return -1;
	}

	long long content_length = end - start + 1;

	response_info_t response_info = {
		.status_code = 206,
		.content_type = file_type,
		.range.start = start,
		.range.end = end,
		.range.total = file_size,
		.content_length = content_length,
	};
	char response_header[CONFIG_HTTP_RESPONSE_HEADER_LEN] = {0};
	fileser_set_http_header(response_header, &response_info);

	http_write(session, response_header, strlen(response_header), 5000);

	AGLINK_INFO("%s start: %lld size: %lld.\n", __func__, start, content_length);

	ret = fileser_send_file(session, file_path, start, content_length);

	return ret;
}
#endif /* CONFIG_SEND_FILE_WITH_RANGE_BYTES */
static int fileser_send_one_file(char *file_path, void *session)
{
	file_info_t file_info = {0};
	int ret = fileser_read_file_info(file_path, &file_info);
	if (ret == -1) {
		return ret;
	}

	response_info_t response_info = {
		.status_code = 200,
		.content_type = TEXT_FILE,//file_info.type,
		.content_length = file_info.size,
	};
	char response_header[CONFIG_HTTP_RESPONSE_HEADER_LEN] = {0};
	fileser_set_http_header(response_header, &response_info);

	http_write(session, response_header, strlen(response_header), 5000);

	ret = fileser_send_file(session, file_path, 0, file_info.size);

	return ret;
}

typedef struct dir_node {
    char name[64];
    char path[192];
	long long file_size;
    struct dir_node *next;
} dir_node;

static int fileser_send_dir(const char *file_path, void *session)
{
	int ret = 0;
	int file_cnt = 0;
	long long file_size = 0;
	char *file_gpt = NULL;
	dir_node *head = NULL;
	dir_node *cur = NULL;
	uint32_t file_gpt_size = 0;
	int file_gpt_offset = 0;
	char file_tmp[32 + 1] = {0};

	struct dirent **entries;
	int count = scandir(file_path, &entries, NULL, versionsort);
	if (count < 0) {
	    perror("scandir failed");
	    return -1;
	}

	for (int i = 0; i < count; i++) {
        if (strcmp(entries[i]->d_name, ".") == 0 || strcmp(entries[i]->d_name, "..") == 0) {
			free(entries[i]);
            continue;
		}

		if (ret) {
			free(entries[i]);
			continue;
		}

		dir_node *new_node = (dir_node*)calloc(1, sizeof(dir_node));
		if (new_node == NULL) {
			AGLINK_ERROR("alloc node for %s failed\n", entries[i]->d_name);
			free(entries[i]);
			ret = -1;
            continue;
		}
		new_node->next = NULL;
		memcpy(new_node->name, entries[i]->d_name, strlen(entries[i]->d_name));
        snprintf(new_node->path, sizeof(new_node->path), "%s/%s", file_path, new_node->name);
		free(entries[i]);

		FILE *file = fopen(new_node->path, "rb");
		fseek(file, 0, SEEK_END);
		new_node->file_size = ftello(file);
    	fseek(file, 0, SEEK_SET);
		file_size += new_node->file_size;
		if (head == NULL) {
			head = new_node;
		} else {
			cur = head;
			while (cur->next != NULL) {
				cur = cur->next;
			}
			cur->next = new_node;
		}
		file_cnt++;
    }

	free(entries);
	if (ret == 0) {
		file_gpt_size = file_cnt * DIR_GPT_ENTRY_LEN + DIR_GPT_HEAD_LEN;
		file_size += file_gpt_size;
		file_gpt_size += 1;
		file_gpt = (char *)malloc(file_gpt_size);
		file_cnt = 0;
		AGLINK_INFO("send dir all file size:%lld\n", file_size);

		response_info_t response_info = {
			.status_code = 200,
			.content_type = TEXT_FILE,
			.content_length = file_size,
		};
		char response_header[CONFIG_HTTP_RESPONSE_HEADER_LEN] = {0};
		fileser_set_http_header(response_header, &response_info);

		if (http_write(session, response_header, strlen(response_header), 5000) < 0) {
			ret = -2;
			AGLINK_ERROR("http_write head failed\n");
		}
	}

	cur = head;
	while (cur != NULL) {
		if (ret >= 0) {
			ret = fileser_send_file(session, cur->path, 0, cur->file_size);
			if (ret == 0) {
				snprintf(file_tmp, DIR_GPT_FILE_NAME_LEN + 1, "%-*s", DIR_GPT_FILE_NAME_LEN, cur->name);
				for (int i = 0; i < DIR_GPT_FILE_NAME_LEN; i++) {
    			    if (file_tmp[i] == ' ' || file_tmp[i] == '\0') file_tmp[i] = '0';
    			}
				file_gpt_offset += snprintf(file_gpt + file_gpt_offset, file_gpt_size - file_gpt_offset, "%-s", file_tmp);
				file_gpt_offset += snprintf(file_gpt + file_gpt_offset, file_gpt_size - file_gpt_offset, "%08llx", cur->file_size);
				file_cnt++;
			} else {
				AGLINK_ERROR("send %s failed\n", cur->path);
			}
		}
		dir_node *tmp = cur;
		cur = cur->next;
		free(tmp);
	}

	if (file_gpt) {
		snprintf(file_gpt + file_gpt_offset, file_gpt_size - file_gpt_offset, "%08x%s", file_cnt, "Thisadir");
		if (http_write(session, file_gpt, strlen(file_gpt), 5000) < 0) {
			ret = -2;
			AGLINK_ERROR("http_write gpt failed\n");
		}
		free(file_gpt);
	}

	return ret;
}

static int fileser_send_error(void *session, STATUS_CODE code, char *message)
{
	const char *status_text;

	switch (code) {
		case BAD_REQUEST: status_text = "400 Bad Request"; break;
		case NOT_FOUND: status_text = "404 Not Found"; break;
		case INTERNAL_ERROR: status_text = "500 Internal Server Error"; break;
		default: status_text = "500 Internal Server Error"; break;
	}

	if (message == NULL)
		message = "error.";

	/* send error message */
	size_t error_message_len = CONFIG_HTTP_RESPONSE_HEADER_LEN + strlen(message);
	char *error_message = (char *)malloc(error_message_len);
	if (error_message == NULL) {
		AGLINK_ERROR("%s %d malloc(%d) failed!\n", __func__, __LINE__, error_message_len);
		return -1;
	}
	memset(error_message, 0, error_message_len);

	snprintf(error_message, error_message_len,
			"HTTP/1.1 %s\r\n"
			"Content-Length: %d\r\n"
            "Connection: close\r\n"
            "Access-Control-Allow-Origin: *\r\n"
			"Content-Type: text/plain\r\n\r\n"
			"%s",
			status_text, strlen(message), message);

	http_write(session, error_message, strlen(error_message), 5000);

	AGLINK_ERROR("send error message: \n%s\n", error_message);

	free(error_message);

	return 0;
}

static int fileser_send_json(void *session, STATUS_CODE code, cJSON *json)
{
	const char *status_text;

	if (json == NULL) {
		AGLINK_ERROR("send json error, json is NULL.\n");
		return -1;
	}

	switch (code) {
		case OK: status_text = "200 OK"; break;
		case INTERNAL_ERROR: status_text = "500 Internal Server Error"; break;
		default: status_text = "500 Internal Server Error"; break;
	}

	AGLINK_INFO("json body -> str...\n");
	char *json_body = cJSON_PrintUnformatted(json);
	if (json_body == NULL) {
		AGLINK_ERROR("JSON -> str failed.\n");
		return -1;
	}
	AGLINK_INFO("json body -> str successfully.\n");

	size_t json_message_len = CONFIG_HTTP_RESPONSE_HEADER_LEN + strlen(json_body);
	char *json_message = (char *)malloc(json_message_len);
	if (json_message == NULL) {
		AGLINK_ERROR("malloc(%d) failed.\n", json_message_len);
		free(json_body);
		return -1;
	}
	memset(json_message, 0, json_message_len);

	snprintf(json_message, json_message_len,
			"HTTP/1.1 %s\r\n"
			"Content-Length: %zu\r\n"
            "Connection: close\r\n"
            "Access-Control-Allow-Origin: *\r\n"
			"Content-Type: application/json; charset=utf-8\r\n\r\n"
			"%s",
			status_text, strlen(json_body), json_body);

	AGLINK_INFO("http write(%d)...\n", strlen(json_message));

	http_write(session, json_message, strlen(json_message), 5000);

	AGLINK_INFO("send JSON message: \n%s\n", json_message);

	free(json_body);
	free(json_message);

	return 0;
}

static int fileser_hanle_request_get_filename(char *buffer, char *file_name)
{
	/* file's name, file's name behind with "/files/" */
	char *file_name_start = buffer;
	char *file_name_end = NULL;
	uint8_t file_name_len = 0;

	file_name_end = strchr(file_name_start,' ');
	file_name_len = file_name_end - file_name_start;
	if (file_name_len > CONFIG_FILE_NAME_LEN) {
		AGLINK_ERROR("file name len of requestion: %d > %d.\n", file_name_len, CONFIG_FILE_NAME_LEN);
		return -1;
	}
	memcpy(file_name, file_name_start, file_name_len);

	AGLINK_INFO("file name: %s\n", file_name);

	return 0;
}

#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
static int fileser_hanle_request_get_range_bytes(char *buffer, long long *start, long long *end)
{
	char *range_bytes = strstr(buffer, "bytes=");
	if (range_bytes == NULL) {
		AGLINK_ERROR("not find \"bytes=\".\n");
		return -1;
	}

	range_bytes += strlen("bytes=");

	long long _start = 0, _end = 0; char *endptr;
	char *dash = strchr(range_bytes, '-');
	if (dash) {
		*dash = '\0';
		_start = strtoll(range_bytes, &endptr, 10);
		_end = strtoll(dash + 1, &endptr, 10);
		*dash = '-';
	} else {
		AGLINK_ERROR("not find \"-\".\n");
        return -1;
	}

	AGLINK_INFO("range bytes=%ld - %ld.\n", _start, _end);

	*start = _start;
	*end = _end;

	return 0;
}
#endif

static int __options_preflight(char *buffer, request_t *request, void *session)
{
	char cors_resp[CONFIG_HTTP_RESPONSE_HEADER_LEN] = {0};

	snprintf(cors_resp, sizeof(cors_resp),
			"HTTP/1.1 204 No Content\r\n"
			"Access-Control-Allow-Origin: *\r\n"
			"Access-Control-Allow-Methods: POST, OPTIONS\r\n"
			"Access-Control-Allow-Headers: Content-Type\r\n"
			"Access-Control-Max-Age: 86400\r\n"
            "Connection: close\r\n\r\n");

	AGLINK_INFO("http write(%d)...\n", strlen(cors_resp));

	http_write(session, cors_resp, strlen(cors_resp), 5000);

	AGLINK_INFO("send cors resp: \n%s\n", cors_resp);

	return 0;
}

static int __get_files(char *buffer, request_t *request, void *session)
{
	int sendfile_with_range_bytes = 0;

	if (fileser_hanle_request_get_filename(buffer, request->info.file_name)) {
		fileser_send_error(session, BAD_REQUEST, "get file name failed..");
		goto exit_err;
	}
#if CONFIG_HTTP_SUPPORT_RANGE_BYTES
	if (fileser_hanle_request_get_range_bytes(buffer, &request->info.range_bytes.start, \
							&request->info.range_bytes.end) == 0) {
		sendfile_with_range_bytes = 1;
	}
#endif

	/* concatenate file paths */
	char *file_name = request->info.file_name;
    char file_path[CONFIG_FILE_PATH_LEN] = {0};
    snprintf(file_path, sizeof(file_path), "%s/%s", CONFIG_DEFAULT_FILE_DIR, file_name);

	AGLINK_INFO("file path: %s\n", file_path);

	/* prepare */
#if CONFIG_FILELIST_CHECK
#define WAIT_TIMEOUT_MS 5000
	/* the file is filelist */
	if (!strcmp(file_name, CONFIG_DEFAULT_FILELIST_NAME)) {
		int ret = check_access(file_path, WAIT_TIMEOUT_MS);
		if (ret < 0) {
			AGLINK_ERROR("Error: %s can't access.\n", file_path);
			goto exit_err;
		} else {
			AGLINK_INFO("wait %s wirteable %d ms.\n", file_path, ret);
		}

		pthread_mutex_lock(&file_lock);
		ret = filelist_check(file_path);
		pthread_mutex_unlock(&file_lock);
		if (ret	!= 0) {
			AGLINK_INFO("check file list failed.\n");
		}
	}
#endif

	/* send response */
	int ret;
	switch (check_path(file_path)) {
		case IS_DIR:
			AGLINK_INFO("send dir: %s\n", file_path);
			ret = fileser_send_dir(file_path, session);
		break;
		case IS_FILES:
			AGLINK_INFO("send file: %s\n", file_path);
#if CONFIG_SEND_FILE_WITH_RANGE_BYTES
			if (sendfile_with_range_bytes == 1)
				ret = fileser_send_one_file_with_range_bytes(file_path, \
						request->info.range_bytes.start, request->info.range_bytes.end, session);
			else
				ret = fileser_send_one_file(file_path, session);
#else
			ret = fileser_send_one_file(file_path, session);
#endif
		break;
		case IS_OTHER:
		case IS_NOACCESS:
			AGLINK_ERROR("%s no found\n", file_path);
		goto not_find_files;
	}
	if (ret == 0) goto send_files_success;
	else if (ret == -1) goto not_find_files;
	else if (ret == -2) goto send_files_failed;
	else {AGLINK_ERROR("!!! unkown case.\n"); goto exit;};

not_find_files:
	{
		/* handle file failed. */
		fileser_send_error(session, NOT_FOUND, "File not found.");
		goto send_exit;
	}

send_files_success:
	{
		/* the file is not file_list */
		if (strcmp(file_name, CONFIG_DEFAULT_FILELIST_NAME)) {
			char *str_to_delete = file_name;

			memset(file_path, '\0', sizeof(file_path));
			snprintf(file_path, sizeof(file_path), "%s/%s", CONFIG_DEFAULT_FILE_DIR,
				CONFIG_DEFAULT_FILELIST_NAME);
			pthread_mutex_lock(&file_lock);
			filelist_delete(file_path, str_to_delete);
			pthread_mutex_unlock(&file_lock);
			sent_files ++;
		} else {
			total_files = filelist_count(file_path);
			sent_files = 0;
		}
		AGLINK_INFO("HTTP SEND FILES (%d/%d)\n", sent_files, total_files);
		goto send_exit;
	}

send_files_failed:
	goto send_exit;

send_exit:
    if (sent_files == total_files) {
        if (total_files == 0) {
            AGLINK_INFO("no files sent\n");
        } else {
            extern void download_over(void *);
            download_over(NULL);
        }
    }
	return 0;

exit_err:
	return -1;
exit:
	return 0;
}

static int __post_files(char *buffer, request_t *request, void *session)
{
	/*todo */

	return 0;
}

static int __head_files(char *buffer, request_t *request, void *session)
{
	if (fileser_hanle_request_get_filename(buffer, request->info.file_name)) {
		fileser_send_error(session, BAD_REQUEST, "get file name failed..");
		goto exit_err;
	}

	/* concatenate file paths */
	char *file_name = request->info.file_name;
    char file_path[CONFIG_FILE_PATH_LEN] = {0};
    snprintf(file_path, sizeof(file_path), "%s/%s", CONFIG_DEFAULT_FILE_DIR, file_name);

	AGLINK_INFO("file path: %s\n", file_path);

	/* prepare */
#if CONFIG_FILELIST_CHECK
#define WAIT_TIMEOUT_MS 5000
	/* the file is filelist */
	if (!strcmp(file_name, CONFIG_DEFAULT_FILELIST_NAME)) {
		int ret = check_access(file_path, WAIT_TIMEOUT_MS);
		if (ret < 0) {
			AGLINK_ERROR("Error: %s can't access.\n", file_path);
			goto exit_err;
		} else {
			AGLINK_INFO("wait %s wirteable %d ms.\n", file_path, ret);
		}
	}
#endif

	file_info_t file_info = {0};
	int ret = fileser_read_file_info(file_path, &file_info);
	if (ret == -1) {
		return ret;
	}

	response_info_t response_info = {
		.status_code = 200,
		.content_type = file_info.type,
		.content_length = file_info.size,
	};
	char response_header[CONFIG_HTTP_RESPONSE_HEADER_LEN] = {0};
	fileser_set_http_header(response_header, &response_info);

	http_write(session, response_header, strlen(response_header), 5000);

exit:
	return 0;
exit_err:
	return -1;
}

static int __get_filelist(char *buffer, request_t *request, void *session)
{
	if (buffer == NULL || request == NULL || session == NULL) {
		AGLINK_ERROR("Invalid param.\n");
		return -1;
	}

	/* create filelist json */
	cJSON *root = cJSON_CreateObject();
	if (root == NULL) {
		AGLINK_ERROR("root is NULL, json create failed.\n");
		return -1;
	}

	cJSON *file_list = cJSON_CreateArray();
	if (file_list == NULL) {
		AGLINK_ERROR("file list is NULL, json create failed.\n");
		return -1;
	}

	/* read file info by media.config */
	char file_name[CONFIG_FILE_NAME_LEN] = {0};
	char file_path[CONFIG_FILE_PATH_LEN] = {0};

	sprintf(file_path, "%s/%s", CONFIG_DEFAULT_FILE_DIR, CONFIG_DEFAULT_FILELIST_NAME);

	FILE *filelist = fopen(file_path, "r");
	if (filelist == NULL) {
		perror("open file_list failed.");
		return -1;
	}

	while (fgets(file_name, sizeof(file_name), filelist)) {
		if (strlen(file_name) < 4) {
			AGLINK_ERROR("file_name(%s) is too short.\n", file_name);
			continue;
		}
		file_name[strcspn(file_name, "\r")] = 0;
		file_name[strcspn(file_name, "\n")] = 0;
		//AGLINK_INFO("file_name: %s\n", file_name);
		sprintf(file_path, "%s/%s", CONFIG_DEFAULT_FILE_DIR, file_name);

		if (access(file_path, F_OK) == 0) {
			AGLINK_INFO("File exists: %s\n", file_name);
			file_info_t file_info = {0};
			fileser_read_file_info(file_path, &file_info);
			cJSON *file1 = cJSON_CreateObject();
			cJSON_AddNumberToObject(file1, "y", 1);
		    cJSON_AddStringToObject(file1, "f", file_name);
			cJSON_AddStringToObject(file1, "t", file_info.create_time); //s
			cJSON_AddNumberToObject(file1, "h", file_info.high);
			cJSON_AddNumberToObject(file1, "w", file_info.width);
			cJSON_AddNumberToObject(file1, "s", file_info.size);

			cJSON_AddItemToArray(file_list, file1);
		} else {
			AGLINK_INFO("|File does not exists: %s|\n", file_path);
		}
	}

	fclose(filelist);

	cJSON_AddItemToObject(root, "file_list", file_list);
	AGLINK_INFO("--> send filelist json.\n");
	/* send filelist json */
	fileser_send_json(session, OK, root);

	cJSON_Delete(root);

	return 0;
}

static int __post_deletefiles(char *buffer, request_t *request, void *session)
{
	char *json_body = NULL; int array_size = 0;

	typedef struct deletefile_resp_t {
		char *path;
		int  status;
	} resp_t;

	resp_t *resp = NULL;

	enum status {
		FAILED = 0,
		SUCCESS = 1
	};

	if (buffer == NULL || request == NULL || session == NULL) {
		AGLINK_ERROR("Invalid param.\n");
		return -1;
	}

	char *ptr = buffer + 4; char *end = buffer + strlen(buffer);

	while(ptr < end) {
		if (memcmp(ptr - 4, "\r\n\r\n", 4) == 0) {
			json_body = ptr;
			break;
		}
		ptr ++;
	}

	if (json_body == NULL || ptr == end) {
		AGLINK_ERROR("not find \"\\r\\n\\r\\n\" in http header. error!\n");
		return -1;
	}

	AGLINK_INFO("<deletefile> json body: %s\n", json_body);

	/* eg.
	 * [
	 *  {“path”:”01.mp4"},
	 *  {“path”:”02.jpg"}
	 * ]
	 * process json data */
	cJSON *json = NULL;
	json = cJSON_Parse((const char *)json_body);
	if (json == NULL) {
		AGLINK_ERROR("json parse failed.\n");
		return -1;
	}

	if (cJSON_IsArray(json) && (array_size = cJSON_GetArraySize(json)) != 0) {
		resp = (resp_t *)malloc(array_size * sizeof(resp_t));
		if (resp == NULL) {
			AGLINK_ERROR("malloc failed.\n");
			goto exit_err;
		}
		for (int i = 0; i < array_size; i ++) {
			cJSON *item = cJSON_GetArrayItem(json, i);
			if (!item || !cJSON_IsObject(item)) {
				continue;
			}

			cJSON *path = cJSON_GetObjectItem(item, "path");
			if (path && cJSON_IsString(path)) {
				AGLINK_INFO("path:%s\n", path->valuestring);

				/* delete file */
				char *file_name = path->valuestring;
				char file_path[CONFIG_FILE_PATH_LEN] = {0};
				snprintf(file_path, sizeof(file_path), "%s/%s", CONFIG_DEFAULT_FILE_DIR, file_name);

				AGLINK_INFO("file path: %s\n", file_path);
				if (fileser_delete_files(file_path)) {
					AGLINK_ERROR("delete file(%s) failed.\n", path->valuestring);
					resp[i].path = path->valuestring;
					resp[i].status = FAILED;
					continue;
				}
				AGLINK_INFO("delete file(%s) successfully.\n", path->valuestring);

				/* delete str of filelist */
				char filelist_path[CONFIG_FILE_PATH_LEN];
				sprintf(filelist_path, "%s/%s", CONFIG_DEFAULT_FILE_DIR, CONFIG_DEFAULT_FILELIST_NAME);
				pthread_mutex_lock(&file_lock);
				filelist_delete(filelist_path, path->valuestring);
				pthread_mutex_unlock(&file_lock);

				resp[i].path = path->valuestring;
				resp[i].status = SUCCESS;
			} else {
				AGLINK_ERROR("get \"path\" failed.\n");
				goto exit_err;
			}
		}
	} else {
		AGLINK_ERROR("<deletefile> json body is not a array.\n");
		goto exit_err;
	}

exit: {
		/* create json resp */
		cJSON *array = cJSON_CreateArray();
		if (array == NULL) {
			AGLINK_ERROR("send json resp, create json array failed.\n");
			goto exit_err;
		}
		for (int i = 0; i < array_size && array_size != 0; i ++) {
			cJSON* item = cJSON_CreateObject();
			cJSON_AddStringToObject(item, "path", resp[i].path);
			cJSON_AddNumberToObject(item, "status", resp[i].status);
			cJSON_AddItemToArray(array, item);
		}

		fileser_send_json(session, OK, array);

		cJSON_Delete(array);
		cJSON_Delete(json);
		if (resp) free(resp);

		return 0;
	}

exit_err:
	fileser_send_error(session, BAD_REQUEST, "json body error.");

	cJSON_Delete(json);
	if (resp) free(resp);

	return -1;
}

static int _head_file_handle(int argc, void *arg)
{
	void **argv = (void **)arg;

	char *buffer; request_t *request; void *session;

	if (argc == 3) {
		buffer  = (char *)argv[0];
		request = (request_t *)argv[1];
		session = argv[2];
	} else {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	buffer += strlen("file/");
	if (__head_files(buffer, request, session)) {
		AGLINK_ERROR("%s get files failed.\n", __func__);
		return -1;
	}

	return 0;

	return 0;
}

static int _get_file_handle(int argc, void *arg)
{
	void **argv = (void **)arg;

	char *buffer; request_t *request; void *session;

	if (argc == 3) {
		buffer  = (char *)argv[0];
		request = (request_t *)argv[1];
		session = argv[2];
	} else {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	buffer += strlen("file/");
	if (__get_files(buffer, request, session)) {
		AGLINK_ERROR("%s get files failed.\n", __func__);
		return -1;
	}

	return 0;
}

static int _post_deletefile_handle(int argc, void *arg)
{
	void **argv = (void **)arg;

	char *buffer; request_t *request; void *session;

	if (argc == 3) {
		buffer  = (char *)argv[0];
		request = (request_t *)argv[1];
		session = argv[2];
	} else {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	if (__post_deletefiles(buffer, request, session)) {
		AGLINK_ERROR("%s get files failed.\n", __func__);
		return -1;
	}

	return 0;
}

static int _get_filelist_handle(int argc, void *arg)
{
	void **argv = (void **)arg;

	char *buffer; request_t *request; void *session;

	if (argc == 3) {
		buffer  = (char *)argv[0];
		request = (request_t *)argv[1];
		session = argv[2];
	} else {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	if (__get_filelist(buffer, request, session)) {
		AGLINK_ERROR("%s get files failed.\n", __func__);
		return -1;
	}

	return 0;
}

static int _register_request_handle(request_t *request)
{
	 static request_ops_t ops[] = {
		 {
			 .desc = "filelist",
			 .get  = _get_filelist_handle,
			 .post = NULL,
			 .head = NULL,
		 },
		 {
			 .desc = "deletefile",
			 .get  = NULL,
			 .post = _post_deletefile_handle,
			 .head = NULL,
		 },
		 {
			 .desc = "file",
			 .get  = _get_file_handle,
			 .post = NULL,
			 .head = _head_file_handle,
		 },
		 {
			 .desc = "rt",
			 .get  = NULL,
			 .post = NULL,
			 .head = NULL,
		 },
		 {
			 .desc = "NULL",
			 .get  = NULL,
			 .post = NULL,
			 .head = NULL,
		 }
	 };

	 request->ops = ops;

	 return 0;
}

static int _handle_get(char *buffer, request_t *request, void *session)
{
	if (buffer == NULL || request == NULL) {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	if ((strstr(buffer, "GET /files/")) != NULL) {
		buffer += strlen("GET /files/");
		if (__get_files(buffer, request, session)) {
			AGLINK_ERROR("%s get files failed.\n", __func__);
			return -1;
		}
	} else if ((strstr(buffer, "GET /media/")) != NULL) {
		buffer += strlen("GET /media/");
		char method[256] = {0};
		char *start_row_a = buffer;
		char tmp, *start_row_b = strstr(start_row_a, "HTTP");
		if ((start_row_b - start_row_a) > sizeof(method)) {
			AGLINK_ERROR("method or method/xxx is too long > 256.\n");
			return -1;
		}
		memcpy(method, start_row_a, (start_row_b - start_row_a));
		start_row_b = strchr(method, '/');
		if (start_row_b == NULL) {
			start_row_b = strchr(method, ' ');
			if (start_row_b == NULL) {
				AGLINK_ERROR("find \"GET /media/xxx\", but not find \"/\" and \" \". \n");
				return -1;
			} else {
				AGLINK_INFO("%s ' ' -> 0\n", method);
				tmp = ' '; *start_row_b = '\0';
				AGLINK_INFO(" now, method: %s\n", method);
			}
		} else {
			AGLINK_INFO("%s '/' -> 0\n", method);
			tmp = '/'; *start_row_b = '\0';
		}
		for (int i = 0; request->ops && strcmp("NULL", request->ops[i].desc); i ++) {
			if (!strcmp(method, request->ops[i].desc)) {
				AGLINK_INFO("find(%s) in %s.\n", request->ops[i].desc, method);
				void *arg[] = {(void *)buffer, (void *)request, session};
				if (request->ops[i].get == NULL) {
					AGLINK_ERROR("%s get() handle is NULL.\n", request->ops[i].desc);
					return -1;
				}
				if (request->ops[i].get(sizeof(arg)/sizeof(arg[0]), (void *)arg)) {
					AGLINK_ERROR("%s get() failed.\n", request->ops[i].desc);
					return -1;
				}

				break;
			}
		}
		*start_row_b = tmp;
	} else {
		AGLINK_ERROR("%s invalid requestion.\n", __func__);
		return -1;
	}

	return 0;
}

static int _handle_post(char *buffer, request_t *request, void *session)
{
	if (buffer == NULL || request == NULL) {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	if ((strstr(buffer, "POST /files/")) != NULL) {
		buffer += strlen("POST /files/");
		if (__post_files(buffer, request, session)) {
			AGLINK_ERROR("%s get files failed.\n", __func__);
			return -1;
		}
	} else if ((strstr(buffer, "POST /media/")) != NULL) {
		buffer += strlen("POST /media/");
		char method[256] = {0};
		char *start_row_a = buffer;
		char tmp, *start_row_b = strstr(start_row_a, "HTTP");
		if ((start_row_b - start_row_a) > sizeof(method)) {
			AGLINK_ERROR("method or method/xxx is too long > 256.\n");
			return -1;
		}
		memcpy(method, start_row_a, (start_row_b - start_row_a));
		start_row_b = strchr(method, '/');
		if (start_row_b == NULL) {
			start_row_b = strchr(method, ' ');
			if (start_row_b == NULL) {
				AGLINK_ERROR("find \"POST /media/xxx\", but not find \"/\" and \" \". \n");
				return -1;
			} else {
				AGLINK_INFO("%s ' ' -> 0\n", method);
				tmp = ' '; *start_row_b = '\0';
				AGLINK_INFO(" now, method: %s\n", method);
			}
		} else {
			AGLINK_INFO("%s '/' -> 0\n", method);
			tmp = '/'; *start_row_b = '\0';
		}
		for (int i = 0; request->ops && strcmp("NULL", request->ops[i].desc); i ++) {
			if (!strcmp(method, request->ops[i].desc)) {
				AGLINK_INFO("find(%s) in %s.\n", request->ops[i].desc, method);
				void *arg[] = {(void *)buffer, (void *)request, session};
				if (request->ops[i].post == NULL) {
					AGLINK_ERROR("%s post() handle is NULL.\n", request->ops[i].desc);
					return -1;
				}
				if (request->ops[i].post(sizeof(arg)/sizeof(arg[0]), (void *)arg)) {
					AGLINK_ERROR("%s post() failed.\n", request->ops[i].desc);
					return -1;
				}

				break;
			}
		}
		*start_row_b = tmp;
	} else {
		AGLINK_ERROR("%s invalid requestion.\n", __func__);
		return -1;
	}

	return 0;
}

static int _handle_head(char *buffer, request_t *request, void *session)
{
	if (buffer == NULL || request == NULL) {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	if ((strstr(buffer, "HEAD /files/")) != NULL) {
		buffer += strlen("HEAD /files/");
		if (__head_files(buffer, request, session)) {
			AGLINK_ERROR("%s head files failed.\n", __func__);
			return -1;
		}
	} else if ((strstr(buffer, "HEAD /media/")) != NULL) {
		buffer += strlen("HEAD /media/");
		char method[256] = {0};
		char *start_row_a = buffer;
		char tmp, *start_row_b = strstr(start_row_a, "HTTP");
		if ((start_row_b - start_row_a) > sizeof(method)) {
			AGLINK_ERROR("method or method/xxx is too long > 256.\n");
			return -1;
		}
		memcpy(method, start_row_a, (start_row_b - start_row_a));
		start_row_b = strchr(method, '/');
		if (start_row_b == NULL) {
			start_row_b = strchr(method, ' ');
			if (start_row_b == NULL) {
				AGLINK_ERROR("find \"HEAD /media/xxx\", but not find \"/\" and \" \". \n");
				return -1;
			} else {
				AGLINK_INFO("%s ' ' -> 0\n", method);
				tmp = ' '; *start_row_b = '\0';
				AGLINK_INFO(" now, method: %s\n", method);
			}
		} else {
			AGLINK_INFO("%s '/' -> 0\n", method);
			tmp = '/'; *start_row_b = '\0';
			AGLINK_INFO(" now, method: %s\n", method);
		}
		for (int i = 0; request->ops && strcmp("NULL", request->ops[i].desc); i ++) {
			if (!strcmp(method, request->ops[i].desc)) {
				AGLINK_INFO("find(%s) in %s.\n", request->ops[i].desc, method);
				void *arg[] = {(void *)buffer, (void *)request, session};
				if (request->ops[i].head == NULL) {
					AGLINK_ERROR("%s head() handle is NULL.\n", request->ops[i].desc);
					return -1;
				}
				if (request->ops[i].head(sizeof(arg)/sizeof(arg[0]), (void *)arg)) {
					AGLINK_ERROR("%s head() failed.\n", request->ops[i].desc);
					return -1;
				}

				break;
			}
		}
		*start_row_b = tmp;
	} else {
		AGLINK_ERROR("%s invalid requestion.\n", __func__);
		return -1;
	}

	return 0;
}

static int _handle_options(char *buffer, request_t *request, void *session)
{
	if (buffer == NULL || request == NULL) {
		AGLINK_ERROR("%s invalid param.\n", __func__);
		return -1;
	}

	if ((strstr(buffer, "OPTIONS /files/")) != NULL) {
		;
	} else if ((strstr(buffer, "OPTIONS /media/")) != NULL) {
		buffer += strlen("OPTIONS /media/");
		if (__options_preflight(buffer, request, session)) {
			AGLINK_ERROR("%s options preflight failed.\n", __func__);
			return -1;
		}
	}

	return 0;
}

static void *fileser_handle_request(void *arg)
{
    task_data_t *task_data = (task_data_t *)arg;
    void *session = task_data->data1;
	free(task_data);

	int8_t tid = -1;

	pthread_mutex_lock(&bitmap_lock);
	tid = SET_DOWNLOADING();
	pthread_mutex_unlock(&bitmap_lock);

	signal(SIGPIPE, SIG_IGN); // tcp reset result to this process exiting. fix it.

    /* recv client request information, requestion size must be less than buf_size*/
    char buffer[CONFIG_HTTP_REQUEST_TOTAL_LEN] = {0};
	size_t buf_size = sizeof(buffer);

	int bytes_received = http_read(session, buffer, buf_size - 1, 5000);

    if (bytes_received < 0) {
		AGLINK_ERROR("recv error.\n");
        goto exit;
    }
    buffer[bytes_received] = '\0';
#if CONFIG_DEBUG_DUMP_HTTP_REQUEST_INFO
    AGLINK_INFO("client http request: \n%s\n", buffer);
#endif

	/* XXX /XXX.XXX HTTP/1.1 */
	char buffer_16[16] = {0};
	memcpy(buffer_16, buffer, 16);

	request_t request = {0};
	_register_request_handle(&request);
    /* parse http request */
	if (strstr(buffer_16, "GET")) {
		if (_handle_get(buffer, &request, session)) {
			goto handle_error;
		}
		goto handle_success;
	} else if (strstr(buffer_16, "POST")) {
		if (_handle_post(buffer, &request, session)) {
			goto handle_error;
		}
		goto handle_success;
	} else if (strstr(buffer_16, "HEAD")) {
		if (_handle_head(buffer, &request, session)) {
			goto handle_error;
		}
		goto handle_success;
	} else if (strstr(buffer_16, "OPTIONS")) {
		if (_handle_options(buffer, &request, session)) {
			goto handle_error;
		}
		goto handle_success;
	}

	/* invalid request */
	AGLINK_ERROR("invalid request.\nclient request:\n%s\n\n", buffer);
	fileser_send_error(session, BAD_REQUEST, "invalid request.");
	goto exit;

handle_error:
	fileser_send_error(session, INTERNAL_ERROR, "processing failed!.");
	AGLINK_ERROR("%s handle error.\n", __func__);
	goto exit;

handle_success:
	AGLINK_INFO("%s handle successfully!\n", __func__);
	goto exit;

exit:
	pthread_mutex_lock(&bitmap_lock);
	CLEAR_DOWNLOADING(tid);
	pthread_mutex_unlock(&bitmap_lock);

	http_close(session);

    return NULL;
}

void __attribute__((weak)) download_over(void *arg)
{
    (void)arg;

    AGLINK_INFO("download over.\n");
}

static int fileser_init(HTTP_CTX **_http_ctx)
{
	*_http_ctx = NULL;

	*_http_ctx = (HTTP_CTX *)http_init();
	if (*_http_ctx == NULL) {
		return -1;
	}

	if (http_config(*_http_ctx, HTTP_SERVER, 0)) {
		return -1;
	}

	return 0;
}

static int fileser_deinit(HTTP_CTX *http_ctx)
{
	if (http_ctx == NULL)
		return -1;

	http_deinit(http_ctx);

	return 0;
}

static void *fileser_looper(void* arg)
{
    (void)arg;

    AGLINK_INFO("file server version: %s\n", "v0.0.3");

    task_state = TASK_RUNNING;

	HTTP_CTX *http_ctx = NULL;
	if (fileser_init(&http_ctx)) {
		AGLINK_ERROR("file server init failed.\n");
		goto exit;
	}

    do_http_open = 1;
    while (!file_server_exit) {
        if (!do_http_open) AGLINK_INFO("waiting file server exit...\n");
        else AGLINK_INFO("Server listening...\n");
        /* accept client */
		void *session = NULL;
        while (do_http_open) {
			int ret;
			session = http_open(http_ctx, NULL, 0);
			if (session) {
                AGLINK_INFO("Client connect successfully.\n");
                goto process_request;
			} else {
				if (errno == EAGAIN || errno == EWOULDBLOCK) {
					usleep(50 * 1000);
					continue;
				} else {
					//AGLINK_INFO("Client connect failed.\n");
					usleep(50 * 1000);
					continue;
				}
			}
        }
        if (!do_http_open) continue;

process_request:
		{
			/* process client request */
			task_data_t *task_data = (task_data_t *)malloc(sizeof(task_data_t));

			task_data->data1 = session;

			pthread_t thread;
			pthread_create(&thread, NULL, fileser_handle_request, (void *)task_data);
			pthread_detach(thread);
		}
    }

exit:
	fileser_deinit(http_ctx);

    pthread_mutex_destroy(&file_lock);
    pthread_mutex_destroy(&bitmap_lock);

    task_state = TASK_EXITED;

    AGLINK_INFO("http server looper exit.\n");

    file_server_exit = 2;

    return NULL;
}

int fileser_start(void)
{
    int ret = 0;

    if (task_state == TASK_INIT || task_state == TASK_EXITED) {
		pthread_t file_server_thread;
        ret = pthread_create(&file_server_thread, NULL, fileser_looper, NULL);
        ret = pthread_detach(file_server_thread);
        if (!ret) {
            pthread_mutex_init(&file_lock, NULL);
            pthread_mutex_init(&bitmap_lock, NULL);
            task_state = TASK_CREATED;
            AGLINK_INFO("create file server successfully.\n");
        } else {
            AGLINK_INFO("create file server failed!\n");
        }
    }

    return ret;
}

void fileser_stop(void)
{
    do_http_open = 0;
    file_server_exit = 1;
}

#if CONFIG_TEST_FILE_SERVER
static void sigint_handler(int signum)
{
    AGLINK_INFO("received signal %d.\n", signum);

    do_http_open = 0;
    file_server_exit = 1;
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    if (signal(SIGINT, sigint_handler) == SIG_ERR) {
        perror("setting signal handler");
        exit(1);
    }

    file_server_exit = 0;
    fileser_start();

    process_exit = 0;
    while (!process_exit) {
        usleep(100 * 1000);
        if (file_server_exit == 2) {
            process_exit = 1;
        }
    }
    AGLINK_INFO("main task exit.\n");

    exit(0);

    return 0;
}
#endif

