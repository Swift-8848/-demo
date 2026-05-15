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
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <sys/types.h>
#include <sys/prctl.h>
#include <sys/time.h>
#include <AW_VideoInput_API.h>
#include <mpi_sys.h>
#include "rgb_ctrl.h"

#include "utils/include/debug.h"
#include "utils/include/option.h"
#include "utils/include/demo_aov_mux.h"
#include "utils/include/sdcard_manager.h"

#include "aglink/ag_wrap.h"
#include "aglink/aglink.h"
#include <aglink/ag_proto.h>
#include <aglink_log.h>
#include "ai_glass_aov.h"

#define MAX_FILE_PATH_SIZE  (128)
#define MAX_DIR_PATH_SIZE  (256)
#define TAKE_AOV_DIR_PREFIXION_PATCH "/mnt/UDISK/"
#define TAKE_AOV_FILE_PREFIXION_PATCH "aov-"
#define TAKE_AOV_TXT_FILE "/mnt/UDISK/media.config"

#define TAKE_FRAME_NAME_HEAD "frame-"
#define VIDEO_SUBDIR_NAME_POINT "/proc/video_subdir_name"
#define WAIT_VIDEO_PATCH_TIMEOUT_MS 2000
#define WAIT_MOUNT_UDISK_TIMEOUT_MS 30000

//aov
#define VIDEO_SOURCE_CHANNEL                (0)
#define VIDEO_SOURCE_FRAME_WIDTH            (1600)
#define VIDEO_SOURCE_FRAME_HEIGHT           (1200)
// #define VIDEO_SOURCE_FRAME_WIDTH            (1920)
// #define VIDEO_SOURCE_FRAME_HEIGHT           (1080)
#define VIDEO_SOURCE_FRAME_RATE             (30)
#define VIDEO_SOURCE_FRAME_PIXELFORMAT      (V4L2_PIX_FMT_NV12)

#define VIDEO_ENCODE_CHANNEL                (2)
#define VIDEO_ENCODE_TYPE                   (VIDEO_ENCODE_STREAM_TYPE_H264)
#define VIDEO_ENCODE_FRAME_WIDTH            (VIDEO_SOURCE_FRAME_WIDTH)
#define VIDEO_ENCODE_FRAME_HEIGHT           (VIDEO_SOURCE_FRAME_HEIGHT)
#define VIDEO_ENCODE_FRAME_RATE             (VIDEO_SOURCE_FRAME_RATE)
#define VIDEO_ENCODE_BITRATE                (10*2024*1024)

#define ONGOING_CAPTURE_DURATION            (200)

#define ENABLE_ENCODE                       (1)
#define ENCODE_STREAM_LIST_LEN_THRESHOLD    (1*1024*1024)
#define DEFAULT_AOV_RECORD_FILE_SECONDS     (30*60) //30 minutes
#define DEFAULT_ONGOING_RECORD_FILE_SECONDS (10) //10 seconds
#define DEFALUT_MOTION_DETECH_REPEAT_THRESHOLD (5) //5 seconds

#define TIMESTAMP_OSD_INDEX                 (0)
#define TIMESTAMP_DEBUG_OSD_INDEX           (1)

// aov gpio ioctl
#define ENABLE_AOV_GPIO (1)
#if ENABLE_AOV_GPIO
#define AG_AOV_IOC_MAGIC 'V'
#define AG_AOV_SET_ON  _IO(AG_AOV_IOC_MAGIC, 0)
#define AG_AOV_SET_OFF _IO(AG_AOV_IOC_MAGIC, 1)
#define AG_AOV_GET_LEVEL _IOR(AG_AOV_IOC_MAGIC, 2, int)
#define AG_AOV_IOC_MAXNR 3

#define DEVICE_NAME "aov_gpio"
#define CLASS_NAME  "aov_gpio_ctrl"
#endif

typedef struct DemoAvAIGlassThumb {
	char *pJpegBuf;
	int nJpegLen;
}DemoAvAIGlassThumb;

typedef enum aov_mode_state {
	AG_AOV_CH_CLOSE = 0,
	AG_AOV_CH_NEW,
	AG_AOV_CH_CONNECTING,
	AG_AOV_CH_CONNECTION,
	AG_AOV_START,
	AG_AOV_STOP,
	AG_AOV_END,
	AG_AOV_CH_FAILED,
	AG_AOV_CH_DISCONNECT,
	AG_AOV_CH_IDLE,
} aov_mode_state;

#define STATE_CHANGED(curr_state)                               \
	if (aov_state != curr_state) {                            \
		AGLINK_INFO("video %s -->%s \n",                        \
				aglink_aov_app_state_to_string(aov_state),   \
				aglink_aov_app_state_to_string(curr_state)); \
		aov_state = curr_state;                               \
	}


static struct aov_demo_context *g_aov_demo_context = NULL;

static int aov_dev_id = 0;
static pthread_t ag_aov_thread;
volatile int aov_app_exit;
volatile aov_mode_state aov_state = AG_AOV_CH_NEW;
static int error_code = AG_SUCCESS;
static uint64_t first_frame_time = 0;
static int g_aov_fd = -1;

extern uint64_t get_cur_time_us();
static void aglink_aov_app_send_thumb(DemoAvAIGlassThumb *AiGlassThumb);
static void aglink_aov_app_send_thumb_without_poweroff(DemoAvAIGlassThumb *AiGlassThumb);

static DemoAvAIGlassThumb *aglink_take_thumb(uint16_t width, uint16_t height);
static void get_timestamp_string(char *buf, size_t len);
static void aglink_aov_app_start(void);
static void aglink_aov_app_send_fail(void);
static void aglink_send_generic_response(uint8_t code);
static int aglink_wait_aov_over(void);
static int aglink_check_file(void);

static int aglink_open_aov_gpio(void);
// static int aglink_set_aov_gpio(int on_off);
static int aglink_read_aov_gpio(void);
static int aglink_close_aov_gpio(void);

int aglink_rt_media_init(void);
int aglink_rt_media_deinit(void);

static void ag_aov_exit(void)
{
	loge("revice eixt signal!");
	g_aov_demo_context->task_exit = 1;
	return;
}

static void suspend(int suspend_mseconds, int camera_low_pw)
{
	char cmd[256] = { 0 };
	if (suspend_mseconds == 0) {
		return;
	} else if (suspend_mseconds < 0) { //use PL7 to wakeup
		sprintf(cmd, "echo mem > /sys/power/state");
	} else { //use wakeup timer
		if (camera_low_pw == CAMERA_POWER_MODE_3V3_KEEP)
			system("echo 3 > /sys/class/ae350_standby/standby_ldo_onoff");
		//sprintf(cmd, "echo %d > /sys/class/ae350_standby/time_to_wakeup_ms;echo mem > /sys/power/state", suspend_mseconds);
		sprintf(cmd, "echo %d > /sys/class/ae350_standby/aov_standby_timer_ms; echo mem > /sys/power/state", suspend_mseconds);
	}
	logv("cmd [%s]", cmd);
	system(cmd);
}

static unsigned long long GetSysTimeUsMonotonic()
{
	long long curr;
	struct timespec t;
	t.tv_sec = t.tv_nsec = 0;
	clock_gettime(CLOCK_MONOTONIC, &t);
	curr = ((unsigned long long)(t.tv_sec) * 1000000000LL + t.tv_nsec) / 1000LL;
	return (unsigned long long)curr;
}

static void record_timestamp(char *lable, unsigned long long timestamp, int dump_to_kmsg)
{
	char string[128] = { 0 };
	sprintf(string, "%s timestamp %llu\n", lable, timestamp);
	if (dump_to_kmsg)
		// kernel_fwrite(string);
		;
	// logd("%s", string);
}

static int release_stream(void *stream)
{
	int ret = 0;
	struct video_encode_frame *p = (struct video_encode_frame *)stream;
	ret = video_encode_release_frame(g_aov_demo_context->video_encode, p);
	if (ret) {
		logw("video encode release frame %d pts %llu fail!", p->id, p->pts);
	}
	return ret;
}

static void request_idr_frame(void)
{
	video_encode_request_idr(g_aov_demo_context->video_encode);
}

/* demo_aov 初始化video和encode */
static int aov_demo_context_stream_init(struct aov_demo_context *context)
{
	/* yuv source */
	context->video_source = video_source_create(VIDEO_SOURCE_TYPE_RT_MEDIA);
	if (!context->video_source) {
		loge("video source create fail!");
		return -1;
	}
	struct video_source_extra_config extra_config;
	memset(&extra_config, 0, sizeof(extra_config));
	extra_config.vipp = VIDEO_SOURCE_CHANNEL;
	extra_config.input_fmt = VIDEO_SOURCE_FRAME_PIXELFORMAT;
	extra_config.output_fmt = VIDEO_SOURCE_FRAME_PIXELFORMAT;
	extra_config.camera_low_pw = context->config.camera_low_pw;
	video_source_set_extra_config(context->video_source, &extra_config);
	struct video_source_base_config base_config;
	memset(&base_config, 0, sizeof(base_config));
	base_config.width = VIDEO_SOURCE_FRAME_WIDTH;
	base_config.height = VIDEO_SOURCE_FRAME_HEIGHT;
	base_config.framerate = VIDEO_SOURCE_FRAME_RATE;
	base_config.format = VIDEO_SOURCE_FRAME_PIXELFORMAT;
	video_source_start(context->video_source, &base_config);
	if (context->config.camera_low_pw) {
		struct sensor_lowpw_cfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		cfg.lowpw_en = 1;
		cfg.frame_mode = SENSOR_ONE_FRAME;
		video_source_set_camera_lowpw_mode(context->video_source, &cfg);
	}

	/* video encode */
#if ENABLE_ENCODE
	context->video_encode = video_encode_create(VIDEO_ENCODE_TYPE_RT_MEDIA);
	if (!context->video_encode) {
		loge("video encode create fail!");
		return -1;
	}
	struct video_encode_config encode_config;
	memset(&encode_config, 0, sizeof(encode_config));
	encode_config.channel = VIDEO_ENCODE_CHANNEL;
	encode_config.format = VIDEO_ENCODE_TYPE;
	encode_config.framerate = VIDEO_ENCODE_FRAME_RATE;
	encode_config.width = VIDEO_ENCODE_FRAME_WIDTH;
	encode_config.height = VIDEO_ENCODE_FRAME_HEIGHT;
	encode_config.bitrate = VIDEO_ENCODE_BITRATE;
	video_encode_start(context->video_encode, &encode_config);

	/* mux mp4 */
	struct demo_aov_mux_config config;
	char time_buf[75] = { 0 };
	memset(&config, 0, sizeof(config));
	config.width = VIDEO_ENCODE_FRAME_WIDTH;
	config.height = VIDEO_ENCODE_FRAME_HEIGHT;
	config.framerate = VIDEO_ENCODE_FRAME_RATE;
	config.max_key_interval = VIDEO_ENCODE_FRAME_RATE;
	config.file_duration = DEFAULT_AOV_RECORD_FILE_SECONDS;
	config.ongoing_duration = context->config.ongoing_duration;
	config.max_cache_len = ENCODE_STREAM_LIST_LEN_THRESHOLD;
	config.record_type = context->config.record_type;
	config.release_stream_callback = release_stream;
	config.request_idr_frame = request_idr_frame;
	get_timestamp_string(time_buf, sizeof(time_buf));
	snprintf(config.aov_demo_file, sizeof(config.aov_demo_file),
		"%s%s.mp4", TAKE_AOV_FILE_PREFIXION_PATCH, time_buf);
	if (context->config.gyro_en) {
		//TODO
		snprintf(config.aov_demo_filePath, sizeof(config.aov_demo_file),
			"%s%s%s.mp4", TAKE_AOV_DIR_PREFIXION_PATCH, TAKE_AOV_FILE_PREFIXION_PATCH, time_buf);
	} else {
		snprintf(config.aov_demo_filePath, sizeof(config.aov_demo_file),
			"%s%s%s.mp4", TAKE_AOV_DIR_PREFIXION_PATCH, TAKE_AOV_FILE_PREFIXION_PATCH, time_buf);
	}
	memcpy(g_aov_demo_context->config.aov_demo_file, config.aov_demo_file, sizeof(config.aov_demo_file));
	memcpy(g_aov_demo_context->config.aov_demo_subdirName, config.aov_demo_subdirName, sizeof(config.aov_demo_subdirName));
	memcpy(g_aov_demo_context->config.aov_demo_filePath, config.aov_demo_filePath, sizeof(config.aov_demo_filePath));
	if (aglink_check_file() < 0) {
		log_error_b("aglink_check_file filed\n");
		return -1;
	}
	demo_aov_mux_init(&config);
	struct video_encode_spspps_info spspps_info;
	memset(&spspps_info, 0, sizeof(spspps_info));
	video_encode_get_spspps_info(context->video_encode, &spspps_info);
	demo_aov_mux_set_spspps((void *)&spspps_info);
#endif
	return 0;
}

static void aov_demo_context_stream_deinint(struct aov_demo_context *context)
{
	video_source_stop(context->video_source);
	video_source_destroy(context->video_source);
#if ENABLE_ENCODE
	demo_aov_mux_destroy();
	video_encode_stop(context->video_encode);
	video_encode_destroy(context->video_encode);
#endif
}

static void config_put_encode_frame(struct video_source_frame *src, struct video_encode_frame *dst)
{
	dst->data_len = src->data_len;
	dst->buf_vir_addr = src->buf_vir_addr;
	dst->buf_phy_addr = src->buf_phy_addr;
	dst->width = src->width;
	dst->height = src->height;
	dst->pts = src->pts;
}

static void draw_timestamp_osd(struct aov_demo_context *context, unsigned long long timestamp)
{
	time_t timep;
	time(&timep);
	char string[256] = { 0 };

	FONT_RGBPIC_S font_pic;
	memset(&font_pic, 0, sizeof(font_pic));
	font_pic.font_type = FONT_SIZE_32;
	font_pic.rgb_type = OSD_RGB_32;
	font_pic.enable_bg = 0;
	font_pic.foreground[0] = 0xFF;
	font_pic.foreground[1] = 0xFF;
	font_pic.foreground[2] = 0xFF;
	font_pic.foreground[3] = 0xFF;
	font_pic.background[4] = 0x88;
	font_pic.background[5] = 0x88;
	font_pic.background[6] = 0x88;
	font_pic.background[7] = 0x88;

	if (context->config.attach_debug_osd) {
		sprintf(string, "%llu", timestamp);
		RGB_PIC_S debug_rgb_pic;
		memset(&debug_rgb_pic, 0, sizeof(debug_rgb_pic));
		debug_rgb_pic.rgb_type = OSD_RGB_32;
		debug_rgb_pic.enable_mosaic = 0;
		create_font_rectangle(string, &font_pic, &debug_rgb_pic);
		struct video_encode_osd_item osd_item;
		memset(&osd_item, 0, sizeof(osd_item));
		osd_item.index = TIMESTAMP_DEBUG_OSD_INDEX;
		osd_item.enable = 1;
		osd_item.x = 64;
		osd_item.y = 16 + 32;
		osd_item.w = debug_rgb_pic.wide;
		osd_item.h = debug_rgb_pic.high;
		osd_item.data_buf = (unsigned char *)debug_rgb_pic.pic_addr;
		osd_item.data_size = debug_rgb_pic.pic_size;
		osd_item.osd_type = LUMA_REVERSE_OVERLAY;
		int ret = video_encode_set_osd(context->video_encode, (void *)&osd_item);
		if (ret)
			loge("video encode set osd fail!");
		release_rgb_picture(&debug_rgb_pic);
	}

	if (context->algo_detected && ((timep - context->prev_timestamp) < 1))
		return;

	struct tm *p = localtime(&timep);
	sprintf(string, "%04d/%02d/%02d %02d:%02d:%02d", (1900 + p->tm_year), (1 + p->tm_mon), p->tm_mday, p->tm_hour,
		p->tm_min, p->tm_sec);
	RGB_PIC_S rgb_pic;
	memset(&rgb_pic, 0, sizeof(rgb_pic));
	rgb_pic.rgb_type = OSD_RGB_32;
	rgb_pic.enable_mosaic = 0;
	create_font_rectangle(string, &font_pic, &rgb_pic);
	struct video_encode_osd_item osd_item;
	memset(&osd_item, 0, sizeof(osd_item));
	osd_item.index = TIMESTAMP_OSD_INDEX;
	osd_item.enable = 1;
	osd_item.x = 64;
	osd_item.y = 16;
	osd_item.w = rgb_pic.wide;
	osd_item.h = rgb_pic.high;
	osd_item.data_buf = (unsigned char *)rgb_pic.pic_addr;
	osd_item.data_size = rgb_pic.pic_size;
	osd_item.osd_type = LUMA_REVERSE_OVERLAY;
	int ret = video_encode_set_osd(context->video_encode, (void *)&osd_item);
	if (ret)
		loge("video encode set osd fail!");
	release_rgb_picture(&rgb_pic);
	context->prev_timestamp = timep;
}

static void set_encode_sharp_param(struct aov_demo_context *context)
{
	sEncppSharpParam sharp_param;
	memset(&sharp_param, 0, sizeof(sharp_param));
	video_source_get_sharp_param(context->video_source, (void *)&sharp_param);
	video_encode_set_sharp_param(context->video_encode, (void *)&sharp_param);
}

static int encode_and_mux(struct aov_demo_context *context, struct video_source_frame *yuv_frame)
{
	int ret;
	int get_encode_frame_max_cnt;

	// draw_timestamp_osd(context, yuv_frame->pts);
	struct video_encode_frame encode_put_frame;
	memset(&encode_put_frame, 0, sizeof(encode_put_frame));
	config_put_encode_frame(yuv_frame, &encode_put_frame);
	ret = video_encode_put_frame(context->video_encode, &encode_put_frame);
	if (!ret) {
		get_encode_frame_max_cnt = 0;
		while (1) {
			if (get_encode_frame_max_cnt >= 5) {
				logw("get encode frame fail!");
				break;
			}
			struct video_encode_frame encode_frame;
			memset(&encode_frame, 0, sizeof(encode_frame));
			ret = video_encode_get_frame(context->video_encode, &encode_frame);
			if (!ret) {
				demo_aov_mux_add_stream((void *)&encode_frame);
				break;
			} else {
				logw("get encode stream fail!");
			}
			get_encode_frame_max_cnt++;
			usleep(10 * 1000);
		}
	}
	return ret;
}

static void aglink_aov_set_aov_vedio_swap(int status)
{
	g_aov_demo_context->aov_vedio_swap_flag = status;
}

static int aglink_aov_get_aov_vedio_swap(void)
{
	return g_aov_demo_context->aov_vedio_swap_flag;
}

static void enter_suspend(struct aov_demo_context *context)
{
	suspend(context->config.suspend_ms, context->config.camera_low_pw);
}

static void wait_mux_complete(struct aov_demo_context *context)
{
	int ret;

	if (!context->algo_detected && (context->config.suspend_ms > 0)) {
		ret = demo_aov_mux_wait_complete(500 * 100);
		if (ret == ETIMEDOUT) {
			logw("wait mux complete timeout!");
		}
	}
}

static void *task_proc(void *arg)
{
	int ret;
	struct aov_demo_context *aov_demo_context = (struct aov_demo_context *)arg;
	int get_encode_frame_max_cnt;
	unsigned long long process_start, process_end, frame_cnt = 0, suspend_cnt = 0;
	struct video_source_frame yuv_frame;
	unsigned int drop_frames = aov_demo_context->config.drop_frames;
	int grant_to_suspend = (aov_demo_context->config.suspend_ms == 0) ? 0 : 1;
	int read_aov_gpio = -1;

	load_font_file(FONT_SIZE_32);

	logd("recive %d frame then exit", aov_demo_context->config.encode_frame_cnt);
	while (1) {
#if ENABLE_AOV_GPIO
		read_aov_gpio = aglink_read_aov_gpio();
		//1; //低电平进休眠 0; //高电平不进
		if (read_aov_gpio == 0) {
			grant_to_suspend = 1; //低电平进休眠
		} else if (read_aov_gpio > 0) {
			grant_to_suspend = 0; //高电平不进
			int per_log = 0;
			for (;;) {
				if (aov_demo_context->task_exit) {
					logd("task proc exit");
					break;
				}
				usleep(50 * 1000);
				read_aov_gpio = aglink_read_aov_gpio();
				if (read_aov_gpio == 0) {
					log_debug("Get read_aov_gpio %d, need suspend again!\n", read_aov_gpio);
					grant_to_suspend = 1; //重新读到低电平，准备再进休眠
					break;
				} else {
					if (++per_log % 100 == 0) {
						log_debug_b("Get read_aov_gpio %d\n, wait aglink transmission!", read_aov_gpio);
					}
				}
			}
		} else {
			log_error_b("aglink_read_aov_gpio error\n");
		}
#endif
		//check is aov to vedio?
		grant_to_suspend = aglink_aov_get_aov_vedio_swap() ? 0 : 1; //vedio mode don't suspend

		if (aov_demo_context->task_exit) {
			logd("task proc exit");
			break;
		}
		if (aov_demo_context->config.encode_frame_cnt && (frame_cnt >= aov_demo_context->config.encode_frame_cnt)) {
			logd("task proc exit");
			break;
			// if (aov_demo_context->config.encode_frame_cnt == 30*5) {
			// 	aglink_aov_set_aov_vedio_swap(1);//切到录像
			// 	log_debug_b("aglink_aov_set_aov_vedio_swap to 11111111\n");
			// 	aov_demo_context->config.encode_frame_cnt = 30 * 10; //10s后切回AOV
			// 	frame_cnt = 0;
			// } else if (aov_demo_context->config.encode_frame_cnt == 30 * 10) {
			// 	aglink_aov_set_aov_vedio_swap(0); //切回AOV
			// 	log_debug_b("aglink_aov_set_aov_vedio_swap to 00000000\n");
			// 	aov_demo_context->config.encode_frame_cnt = 30*5;//AOV 10帧后结束
			// 	frame_cnt = 0;
			// } else {
			// 	logd("task proc exit");
			// 	break;
			// }
		}

		process_start = GetSysTimeUsMonotonic();
		record_timestamp("app process start", process_start, 1);

	_retry:
		if (aov_demo_context->task_exit) {
			logd("task proc exit");
			break;
		}
		memset(&yuv_frame, 0, sizeof(yuv_frame));
		ret = video_source_get_frame(aov_demo_context->video_source, &yuv_frame);
		if (ret) {
			logw("video source get frame fail!");
			goto _retry;
		}
		if (drop_frames) {
			drop_frames--;
			set_encode_sharp_param(aov_demo_context);
			video_source_release_frame(aov_demo_context->video_source, &yuv_frame);
			goto _retry;
		}
		printf("aov pts(ms) = %llu\n", yuv_frame.pts / 1000);
		record_timestamp("app get yuv frame", GetSysTimeUsMonotonic(), 1);

#if ENABLE_ENCODE
		encode_and_mux(aov_demo_context, &yuv_frame);
		record_timestamp("app encode yuv frame", GetSysTimeUsMonotonic(), 1);
#endif

		video_source_release_frame(aov_demo_context->video_source, &yuv_frame);
		record_timestamp("app release yuv frame", GetSysTimeUsMonotonic(), 1);

#if ENABLE_ENCODE
		wait_mux_complete(aov_demo_context);
#endif

		if (grant_to_suspend && aov_demo_context->task_exit == 0) {
			process_end = GetSysTimeUsMonotonic();
			record_timestamp("app process end", process_end, 1);
			suspend_cnt++;
			logd("suspend cnt %llu app process timeuse %lluus", suspend_cnt, process_end - process_start);
			enter_suspend(aov_demo_context);
		} else {
			video_encode_request_idr(aov_demo_context->video_encode);
			set_encode_sharp_param(aov_demo_context);
		}
		frame_cnt++;
	}

	unload_font_file(FONT_SIZE_32);

	return (void *)NULL;
}

const char *aglink_aov_app_state_to_string(aov_mode_state state)
{
	switch (state) {
	case AG_AOV_CH_CLOSE:
		return "close";
	case AG_AOV_CH_NEW:
		return "new";
	case AG_AOV_CH_CONNECTING:
		return "connecting";
	case AG_AOV_CH_CONNECTION:
		return "connection";
	case AG_AOV_START:
		return "start";
	case AG_AOV_STOP:
		return "stop";
	case AG_AOV_END:
		return "end";
	case AG_AOV_CH_FAILED:
		return "failed";
	case AG_AOV_CH_DISCONNECT:
		return "disconnect";
	case AG_AOV_CH_IDLE:
		return "idle";
	}
	return "no found";
}

DemoAvAIGlassThumb *AiGlassThumb = NULL;

static void *aglink_aov_task(void *data)
{
	log_info("Run %s\n", __func__);
	while (!aov_app_exit) {
		switch (aov_state) {
		case AG_AOV_CH_CLOSE:
		case AG_AOV_CH_NEW:
			aglink_rt_media_init();
			if (error_code != AG_SUCCESS) {
				STATE_CHANGED(AG_AOV_CH_FAILED);
				break;
			}
			aglink_aov_app_start();
			STATE_CHANGED(AG_AOV_START);
			break;
		case AG_AOV_CH_CONNECTING:
			break;
		case AG_AOV_CH_CONNECTION:
		case AG_AOV_START: {
			struct ag_time *ag_mode_info = aglink_get_mode(aov_dev_id);
			if (ag_mode_info->width && ag_mode_info->height)
				AiGlassThumb = aglink_take_thumb(ag_mode_info->width, ag_mode_info->height);
			else
				AGLINK_INFO("width&height is null, no need thumb\n");
			aglink_wait_aov_over();
			aglink_rt_media_deinit();
			STATE_CHANGED(AG_AOV_END);
		} break;
		case AG_AOV_STOP:
			STATE_CHANGED(AG_AOV_END);
			break;
		case AG_AOV_END:
			log_info("aov send thumb\n");
			aglink_aov_app_send_thumb(AiGlassThumb);
			if (AiGlassThumb != NULL) {
				free(AiGlassThumb->pJpegBuf);
				free(AiGlassThumb);
			}
			STATE_CHANGED(AG_AOV_CH_IDLE);
			break;
		case AG_AOV_CH_FAILED:
			aglink_aov_app_send_fail();
			STATE_CHANGED(AG_AOV_CH_IDLE);
			break;
		case AG_AOV_CH_DISCONNECT:
		case AG_AOV_CH_IDLE:
		default:
			break;
		}
		usleep(10 * 1000);
	}
	AGLINK_INFO("aglink aov task exit\n");
	logd("aglink aov task exit");
	pthread_exit(NULL);
}

static int aglink_aov_app_rxcb(uint8_t type, uint8_t *data, int len)
{
	AGLINK_DEBUG("type: %s\n", aglink_ad_type_to_string(type));
	log_debug("%s get %d\n", __func__, type);
	switch (type) {
	case AG_AD_AP:
	case AG_AD_STA:
	case AG_AD_AUDIO:
	case AG_AD_OTA_START:
	case AG_AD_AOV_STOP:
		ag_aov_exit();
		STATE_CHANGED(AG_AOV_STOP);
		break;
	case AG_AD_GET_THUMB:
		log_debug("AG_AD_GET_THUMB: len = %d\n", len);
		uint16_t width = 0;
		uint16_t height = 0;
		for (int i = 0;i < len;i++) {
			printf("0X%x ", *data++);
		}
		printf("\n");
		if (len && data) {
			width = data[1] << 8 | data[0];
			height = data[3] << 8 | data[2];
			log_debug("width = %d, height = %d\n", width, height);
		} else {
			width = 640;
			height = 360;
		}
		log_debug("width = %d, height = %d\n", width, height);

		if (!AiGlassThumb) {
			log_info("Aglink take AiGlassThumb\n");
			AiGlassThumb = aglink_take_thumb(width, height);
		} else {
			log_error("AiGlassThumb already exist\n");
		}
		aglink_aov_app_send_thumb_without_poweroff(AiGlassThumb);
		if (AiGlassThumb != NULL) {
			free(AiGlassThumb->pJpegBuf);
			free(AiGlassThumb);
		}
		break;
	case AG_AD_AOV_VIDEO_SWAP:
		log_debug("AG_AD_AOV_VIDEO_SWAP len = %d\n", len);
		for (int i = 0;i < len;i++) {
			printf("0X%x ", *data++);
		}
		printf("\n");
		if (len && data) {
			uint8_t aov_vedio_swap_flag = data[0];
			log_debug("len = %d, aov_vedio_swap_flag = %d\n", len, aov_vedio_swap_flag);
			aglink_aov_set_aov_vedio_swap(aov_vedio_swap_flag);

		} else {  //未收到模式，则收到报文一次转换一次
			static int aov_vedio_swap_status = 1;
			aglink_aov_set_aov_vedio_swap(aov_vedio_swap_status);
			aov_vedio_swap_status = !aov_vedio_swap_status;
		}

		break;
	default:
		break;
	}
	return 0;
}

static void aglink_aov_app_start(void)
{
	aglink_tx_data(aov_dev_id, AG_VD_AOV_START,
		NULL, 0);
}

static void aglink_aov_app_send_fail(void)
{
	struct ag_generic_rsp error = {
		.mode = AG_MODE_AOV,
		.code = error_code,
	};

	aglink_tx_data(aov_dev_id, AG_VD_GENERIC_RESPONSE,
		(uint8_t *)&error, sizeof(struct ag_generic_rsp));
	aglink_tx_data(aov_dev_id, AG_VD_POWER_OFF, NULL, 0);
}

static void aglink_send_generic_response(uint8_t code)
{
	struct ag_generic_rsp error = {
		.mode = AG_MODE_AOV,
		.code = code,
	};

	aglink_tx_data(aov_dev_id, AG_VD_GENERIC_RESPONSE,
		(uint8_t *)&error, sizeof(struct ag_generic_rsp));
}

static void aglink_aov_app_mount_error(void)
{
	struct ag_generic_rsp error = {
		.mode = AG_MODE_AOV,
		.code = AG_FAILED_MOUNT_DISK,
	};

	aglink_tx_data(aov_dev_id, AG_VD_GENERIC_RESPONSE,
		(uint8_t *)&error, sizeof(struct ag_generic_rsp));
}

static void aglink_aov_app_send_thumb(DemoAvAIGlassThumb *AiGlassThumb)
{
	char *pJpegBuf = NULL;
	int nJpegLen = 0;

	if (AiGlassThumb != NULL) {
		pJpegBuf = AiGlassThumb->pJpegBuf;
		nJpegLen = AiGlassThumb->nJpegLen;
	}
	aglink_tx_data(aov_dev_id, AG_VD_THUMB,
		(uint8_t *)pJpegBuf, nJpegLen);

	aglink_tx_data(aov_dev_id, AG_VD_THUMB_END,
		NULL, 0);

	aglink_tx_data(aov_dev_id, AG_VD_POWER_OFF, NULL, 0);
	AGLINK_INFO("send POWER OFF finish\n");
}

static void aglink_aov_app_send_thumb_without_poweroff(DemoAvAIGlassThumb *AiGlassThumb)
{
	char *pJpegBuf = NULL;
	int nJpegLen = 0;

	if (AiGlassThumb != NULL) {
		pJpegBuf = AiGlassThumb->pJpegBuf;
		nJpegLen = AiGlassThumb->nJpegLen;
	}
	aglink_tx_data(aov_dev_id, AG_VD_THUMB,
		(uint8_t *)pJpegBuf, nJpegLen);

	aglink_tx_data(aov_dev_id, AG_VD_THUMB_END,
		NULL, 0);
	AGLINK_INFO("send THUMB END finish\n");
}

void aglink_aov_app_init(int dev_id)
{
	int ret;
	aov_dev_id = dev_id;
	aglink_channel_register_cb(aglink_aov_app_rxcb, aov_dev_id);
	pthread_create(&ag_aov_thread, NULL, aglink_aov_task, NULL);
	aov_app_exit = 0;
}

void aglink_aov_app_deinit(int dev_id)
{
	aov_app_exit = 1;
	ag_aov_exit();
	pthread_join(ag_aov_thread, NULL);
	aglink_channel_delete(aov_dev_id);
}

int aglink_rt_media_init(void)
{
	struct aov_demo_context *aov_demo_context = malloc(sizeof(*aov_demo_context));
	if (!aov_demo_context) {
		loge("alloc demo standby obj fail!");
		return -1;
	}
	memset(aov_demo_context, 0, sizeof(*aov_demo_context));
	g_aov_demo_context = aov_demo_context;
	pthread_mutex_init(&aov_demo_context->lock, NULL);

	//休眠时间，后面通过aglink进行设置,-1 表示用IO唤醒, 0 表示不休眠，大于0表示休眠间隔
	// aov_demo_context->config.suspend_ms = 1000;
	aov_demo_context->config.suspend_ms = -1;
	aov_demo_context->config.drop_frames = 30; //开头先丢帧，确保时间对齐
	// aov_demo_context->config.encode_frame_cnt = 15;//录制帧数限制
	aov_demo_context->config.record_type = 0; //录制文件效果样式 0 时间抽帧 1 缩时录影
	aov_demo_context->config.gyro_en = 0;//是否带上陀螺仪数据
	aov_demo_context->aov_vedio_swap_flag = 0;//AOV模式

	if (!aov_demo_context->config.ongoing_duration)
		aov_demo_context->config.ongoing_duration = DEFAULT_ONGOING_RECORD_FILE_SECONDS;
	logd("ongong record duration %d seconds", aov_demo_context->config.ongoing_duration);

	g_aov_fd = aglink_open_aov_gpio();
	if (g_aov_fd < 0) log_error_b("aglink_open_aov_gpio error\n");

	MPP_SYS_CONF_S sys_conf;
	memset(&sys_conf, 0, sizeof(sys_conf));
	sys_conf.nAlignWidth = 32;
	AW_MPI_SYS_SetConf(&sys_conf);
	AW_MPI_SYS_Init();
	AWVideoInput_Init();
	if (aov_demo_context_stream_init(aov_demo_context)) {
		loge("aov_demo_context_stream_init fail!");
		return -1;
	}
	pthread_create(&aov_demo_context->task_trd, NULL, task_proc, (void *)aov_demo_context);
	return 0;
}

int aglink_rt_media_deinit(void)
{
	int fd = -1;
	if (!g_aov_demo_context) {
		loge("g_aov_demo_context is NULL\n");
		return -1;
	}
	aglink_close_aov_gpio();
	aov_demo_context_stream_deinint(g_aov_demo_context);
	AW_MPI_SYS_Exit();
	AWVideoInput_DeInit();
	pthread_mutex_destroy(&g_aov_demo_context->lock);
	//
	fd = open(TAKE_AOV_TXT_FILE, O_WRONLY | O_APPEND | O_SYNC | O_CREAT, 0644);
	if (fd == -1) {
		AGLINK_ERROR("Error opening file\n");
	} else {
		if (g_aov_demo_context->config.gyro_en) {
			write(fd, g_aov_demo_context->config.aov_demo_filePath, strlen(g_aov_demo_context->config.aov_demo_filePath));
		} else {
			write(fd, g_aov_demo_context->config.aov_demo_file, strlen(g_aov_demo_context->config.aov_demo_file));
		}
		write(fd, "\n", strlen("\n"));
		close(fd);
	}
	//
	if (g_aov_demo_context)
		free(g_aov_demo_context);
	logd("aglink_rt_media_deinit ok\n");
	return 0;
}

static int aglink_wait_aov_over(void)
{
	logd("task_trd join now\n");
	pthread_join(g_aov_demo_context->task_trd, NULL);
	logd("task_trd is exit\n");
	return 0;
}

static void get_timestamp_string(char *buf, size_t len)
{
	time_t rawtime;
	struct tm *timeinfo;
	struct timespec ts;

	memset(&rawtime, 0, sizeof(time_t));
	memset(&ts, 0, sizeof(struct timespec));
	time(&rawtime);
	clock_gettime(CLOCK_REALTIME, &ts);
	timeinfo = localtime(&rawtime);
	snprintf(buf, len - 1, "%04d%02d%02d%02d%02d%02d%03ld",
		timeinfo->tm_year + 1900,
		timeinfo->tm_mon + 1,
		timeinfo->tm_mday,
		timeinfo->tm_hour,
		timeinfo->tm_min,
		timeinfo->tm_sec,
		(ts.tv_nsec / 1000000));
}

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

static int aglink_check_file(void)
{
	int ret = 0;
	uint16_t get_channel_state_cnt = 0;
	int result = 0;

	ret = check_access(TAKE_AOV_DIR_PREFIXION_PATCH, WAIT_VIDEO_PATCH_TIMEOUT_MS);
	if (ret < 0) {
		logd("Error: %s can't access\n", TAKE_AOV_DIR_PREFIXION_PATCH);
		//use preset config to config VideoInputConfig.
		aglink_aov_app_mount_error();
		ret = check_access(TAKE_AOV_DIR_PREFIXION_PATCH, WAIT_MOUNT_UDISK_TIMEOUT_MS);
		if (ret < 0) {
			logd("Error: %s can't access more than %d ms\n", TAKE_AOV_DIR_PREFIXION_PATCH, WAIT_MOUNT_UDISK_TIMEOUT_MS);
			return -1;
		} else {
			logd("recheck %s wirteable %d ms\n", TAKE_AOV_DIR_PREFIXION_PATCH, ret);
		}
	} else {
		logd("wait %s wirteable %d ms\n", TAKE_AOV_DIR_PREFIXION_PATCH, ret);
	}
	return 0;
}

static int aglink_open_aov_gpio(void)
{
	char dev_name[128] = { 0 };
	sprintf(dev_name, "/dev/%s", DEVICE_NAME);
	int fd = open(dev_name, O_RDWR);
	if (fd < 0) {
		perror("open");
		return -1;
	}
	return fd;
}

// static int aglink_set_aov_gpio(int on_off)
// {
// 	if (g_aov_fd >= 0) {
// 		log_info("LED set %s\n", on_off ? "ON" : "OFF");
// 		ioctl(g_aov_fd, on_off ? AG_AOV_SET_ON : AG_AOV_SET_OFF);
// 	} else {
// 		log_error_b("g_aov_fd is error\n");
// 	}
// }

static int aglink_read_aov_gpio(void)
{
	int aov_gpio_level = -1;
	if (g_aov_fd >= 0) {
		if (ioctl(g_aov_fd, AG_AOV_GET_LEVEL, &aov_gpio_level) != 0) {
			log_error_b("aov gpio get failure\n");
		}
	} else {
		log_error_b("g_aov_fd is error\n");
	}
	return aov_gpio_level;
}

static int aglink_close_aov_gpio(void)
{
	if (g_aov_fd >= 0) {
		close(g_aov_fd);
	} else {
		log_error_b("aov_gpio not open\n");
		return -1;
	}
	return 0;
}

static int configVideoInputConfigByPresetConfig(VideoInputConfig *pAWVideoInputConfig, PresetRtMediaChnConfig *pPresetConfig)
{
	memset(pAWVideoInputConfig, 0, sizeof(VideoInputConfig));
	pAWVideoInputConfig->channelId = pPresetConfig->ch_id;
	pAWVideoInputConfig->fps = pPresetConfig->fps;
	pAWVideoInputConfig->gop = pPresetConfig->gop;
	pAWVideoInputConfig->mRcMode = (0 == pPresetConfig->vbr) ? AW_CBR : AW_VBR;
	pAWVideoInputConfig->qp_range.nMinqp = pPresetConfig->qp_range.nMinqp;
	pAWVideoInputConfig->qp_range.nMaxqp = pPresetConfig->qp_range.nMaxqp;
	pAWVideoInputConfig->qp_range.nMinPqp = pPresetConfig->qp_range.nMinPqp;
	pAWVideoInputConfig->qp_range.nMaxPqp = pPresetConfig->qp_range.nMaxPqp;
	pAWVideoInputConfig->qp_range.nQpInit = pPresetConfig->qp_range.nQpInit;
	pAWVideoInputConfig->qp_range.bEnMbQpLimit = pPresetConfig->qp_range.bEnMbQpLimit;
	pAWVideoInputConfig->pixelformat = pPresetConfig->pix_fmt;
	pAWVideoInputConfig->enable_sharp = pPresetConfig->enable_sharp;
	pAWVideoInputConfig->bonline_channel = pPresetConfig->bonline_channel;
	pAWVideoInputConfig->share_buf_num = pPresetConfig->share_buf_num;
	pAWVideoInputConfig->vin_buf_num = pPresetConfig->vin_buf_num;
	pAWVideoInputConfig->breduce_refrecmem = pPresetConfig->reduce_refrec_mem;
	pAWVideoInputConfig->venc_video_signal.video_format = DEFAULT;
	pAWVideoInputConfig->venc_video_signal.full_range_flag = 1;
	pAWVideoInputConfig->venc_video_signal.src_colour_primaries = VENC_BT709;
	pAWVideoInputConfig->venc_video_signal.dst_colour_primaries = VENC_BT709;
	pAWVideoInputConfig->product_mode = pPresetConfig->product_mode;
	pAWVideoInputConfig->output_mode = pPresetConfig->out_mode;
	pAWVideoInputConfig->width = pPresetConfig->res_w;
	pAWVideoInputConfig->height = pPresetConfig->res_h;
	pAWVideoInputConfig->dst_width = pPresetConfig->res_w;
	pAWVideoInputConfig->dst_height = pPresetConfig->res_h;
	pAWVideoInputConfig->bitrate = pPresetConfig->bit_rate * 1024;
	pAWVideoInputConfig->encodeType = pPresetConfig->codec_type;
	pAWVideoInputConfig->drop_frame_num = 0;
	pAWVideoInputConfig->enable_wdr = 0;
	pAWVideoInputConfig->profile = VENC_H264ProfileMain;
	pAWVideoInputConfig->level = VENC_H264Level51;
	pAWVideoInputConfig->enable_isp2ve_linkage = pPresetConfig->isp2ve_en;
	pAWVideoInputConfig->enable_ve2isp_linkage = pPresetConfig->ve2isp_en;
	pAWVideoInputConfig->vbr_param.nMovingTh = pPresetConfig->vbr_param.nMovingTh;
	pAWVideoInputConfig->vbr_param.nQuality = pPresetConfig->vbr_param.nQuality;
	pAWVideoInputConfig->vbr_param.nIFrmBitsCoef = pPresetConfig->vbr_param.nIFrmBitsCoef;
	pAWVideoInputConfig->vbr_param.nPFrmBitsCoef = pPresetConfig->vbr_param.nPFrmBitsCoef;
	pAWVideoInputConfig->vbr_opt_enable = pPresetConfig->vbr_opt_enable;
	pAWVideoInputConfig->enable_tdm_raw = pPresetConfig->enable_tdm_raw;
	pAWVideoInputConfig->tdm_rxbuf_cnt = pPresetConfig->tdm_rxbuf_cnt;
	pAWVideoInputConfig->dma_merge_mode = pPresetConfig->dma_merge_mode;

	return 0;
}

static DemoAvAIGlassThumb *aglink_take_thumb(uint16_t width, uint16_t height)
{
	int nJpegSize = width * height / 2;
	int nJpegLen = nJpegSize;
	int result = 0;
	int nThumbChn = 4;
	DemoAvAIGlassThumb *AiGlassThumb = NULL;

	PresetRtMediaChnConfig stPresetThumbChnConfig;
	result = AWVideoInput_GetPresetConfig(nThumbChn, &stPresetThumbChnConfig);
	if (result != 0) {
		AGLINK_ERROR("fatal error! get AWVideoInputChn[%d] preset config fail:%d\n", nThumbChn, result);
	}
	if (stPresetThumbChnConfig.b_get_from_dts) {
		if (nThumbChn != stPresetThumbChnConfig.ch_id) {
			AGLINK_ERROR("fatal error! AWVideoInputChn not match:%d!=%d\n", nThumbChn, stPresetThumbChnConfig.ch_id);
		}
		if (stPresetThumbChnConfig.out_mode != OUTPUT_MODE_YUV) {
			AGLINK_ERROR("fatal error! In aiglass picture mode, but AWVideoInputChn[%d] preset config output_mode[%d] is wrong!\n",
				nThumbChn, stPresetThumbChnConfig.out_mode);
		}
		AGLINK_INFO("take thumb: AWVideoInputChn[%d] output_mode[%d], jpg[%d-%dx%d-%d]\n", nThumbChn,
			stPresetThumbChnConfig.out_mode, stPresetThumbChnConfig.catchjpg_en, stPresetThumbChnConfig.jpg_w,
			stPresetThumbChnConfig.jpg_h, stPresetThumbChnConfig.jpg_qp);
		//use preset config to config VideoInputConfig.
		VideoInputConfig stThumbChnConfig;
		configVideoInputConfigByPresetConfig(&stThumbChnConfig, &stPresetThumbChnConfig);
		result = AWVideoInput_Configure(nThumbChn, &stThumbChnConfig);
		if (result != 0) {
			AGLINK_ERROR("fatal error! AWVideoInputChn[%d] configure fail:%d\n", nThumbChn, result);
		}
		result = AWVideoInput_Start(nThumbChn, 1);
	}

	AiGlassThumb = (DemoAvAIGlassThumb *)malloc(sizeof(DemoAvAIGlassThumb));
	if (AiGlassThumb == NULL) {
		AGLINK_ERROR("fatal error! AiGlassThumb malloc %d bytes fail\n", sizeof(DemoAvAIGlassThumb));
		return NULL;
	}
	AiGlassThumb->pJpegBuf = (char *)malloc(nJpegSize);
	if (AiGlassThumb->pJpegBuf == NULL) {
		AGLINK_ERROR("fatal error!pJpegBuf malloc %d bytes fail\n", nJpegSize);
		free(AiGlassThumb);
		return NULL;
	}
	catch_jpeg_config stCatchJpegConfig;
	memset(&stCatchJpegConfig, 0, sizeof(stCatchJpegConfig));
	stCatchJpegConfig.channel_id = nThumbChn;
	stCatchJpegConfig.width = width;
	stCatchJpegConfig.height = height;
	stCatchJpegConfig.qp = 80;
	stCatchJpegConfig.rotate_angle = 0;
	result = AWVideoInput_CatchJpegConfig(&stCatchJpegConfig);
	if (result != 0) {
		AGLINK_ERROR("fatal error! AWChannel[%d] catch jpeg config fail[%d]\n", stCatchJpegConfig.channel_id, result);
		free(AiGlassThumb->pJpegBuf);
		free(AiGlassThumb);
		return NULL;
	}
	result = AWVideoInput_CatchJpeg(AiGlassThumb->pJpegBuf, &nJpegLen, stCatchJpegConfig.channel_id);
	if (0 == result) {
		AGLINK_INFO("AWChannel[0]: JpegLen[%d]\n", nJpegLen);
		AiGlassThumb->nJpegLen = nJpegLen;
#define SAVE_TAKE_VIDEO_THUMB

#ifdef SAVE_TAKE_VIDEO_THUMB
		char time_buf[75];
		int fd = -1;
		char strJpegPath[128] = { 0 };
		char *filename = NULL;
		get_timestamp_string(time_buf, sizeof(time_buf));
		snprintf(strJpegPath, sizeof(strJpegPath) - 1, "%s%s-aov.jpg", TAKE_AOV_DIR_PREFIXION_PATCH, time_buf);
		FILE *pJpegFile = fopen(strJpegPath, "wb");
		int nJpegFd = open(strJpegPath, O_RDWR | O_CREAT | O_SYNC | O_TRUNC, 0666);
		if (pJpegFile != NULL) {
			if (write(nJpegFd, AiGlassThumb->pJpegBuf, AiGlassThumb->nJpegLen) <= 0)
				perror("video save thumb failed");
			close(nJpegFd);
			AGLINK_INFO("store to file:%s\n", strJpegPath);
			filename = strrchr(strJpegPath, '/');
			filename++;
			fd = open(TAKE_AOV_TXT_FILE, O_WRONLY | O_APPEND | O_SYNC | O_CREAT, 0644);
			write(fd, filename, strlen(filename));
			write(fd, "\n", strlen("\n"));
			close(fd);
		}
#endif
	} else {
		AGLINK_ERROR("fatal error! why AWChannel[0] catch jpeg fail[%d]?\n", result);
		free(AiGlassThumb->pJpegBuf);
		free(AiGlassThumb);
		return NULL;
	}
	result = AWVideoInput_Destroy(nThumbChn);
	if (result != 0) {
		AGLINK_ERROR("fatal error! AWVideoInputChn[%d] destroy fail:%d\n", nThumbChn, result);
	}
	return AiGlassThumb;
}
