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
#include <aglink_log.h>
#include <pthread.h>
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
#include <unistd.h>
#endif

#include <time.h>
#include <stdio.h>
#include <stdlib.h>

#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
static int aglink_debug_level = 2;
static int log_state;
#endif

void aglink_set_logtime_timezone(void)
{
	setenv("TZ", "CST-8", 1);
	tzset();
}

int aglink_set_debug_level(int level)
{
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
    aglink_debug_level = level;
    return log_set_debug_level((log_level_t)level);
#else
	return 0;
#endif
}

int aglink_set_debug_file_path(char *file_path)
{
	aglink_set_logtime_timezone();
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
	log_set_debug_type(LOG_BACKEND_FILE_SYNC);
	if (log_state == 1)
		return log_reset_path(file_path);
	log_state = 1;
	return log_start(file_path, "/tmp/aglink_io");
#else
	return 0;
#endif
}

int aglink_stop_debug_file_log(void)
{
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
	log_set_debug_type(LOG_BACKEND_STDOUT_SYNC);
	if (log_state) {
		log_state = 0;
		log_stop();
	}
	system("/etc/media/log_handle.sh");
#endif
	return 0;
}


#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
#define WAIT_LOG_PATCH_TIMEOUT_MS 10000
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

		if (elapsed_time_ms >= timeout_ms) {
			return -1;
		}

		usleep(10 * 1000);
	}
}
#endif

void *log_change_process_task(void *arg)
{
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
	int ret;
	ret = check_access("/mnt/UDISK", WAIT_LOG_PATCH_TIMEOUT_MS);
	if (ret < 0) {
		AGLINK_ERROR("Error: access /mnt/UDISK failed\n");
	} else {
		AGLINK_INFO("wait /mnt/UDISK wirteable %d ms\n", ret);
		aglink_set_debug_file_path("/mnt/UDISK/aglink.log");
	}
#endif
}

void aglink_print(int level, const char *fmt, ...)
{
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_FILE)
	va_list args;
	va_start(args, fmt);

	if (printf_file_is_exist("/mnt/UDISK/printf.txt") == 0) {
		vprintf(fmt, args);
	} else {
		log_vprint(AGLINK_LOG_TAG, level, fmt, args);
	}
	va_end(args);
#endif
#if (AGLINK_PRINT_DEBUG == AGLINK_PRINT_CONSOLE)
	va_list args;
	va_start(args, fmt);

	vprintf(fmt, args);
	va_end(args);
#endif
}
