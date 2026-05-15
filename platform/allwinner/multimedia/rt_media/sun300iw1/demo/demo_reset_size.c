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

/** @file
  演示反复reset视频编码分辨率.

参数说明：

```
-n,--encode_frame_num   编码帧数，未考虑pts情况下，250帧大约=10s，eg: -n 250。 param->encoder_num
-f0,--encode_format0    channel0编码格式，0:h264 encoder, 1:jpeg_encoder, 2:h265 encoder，eg: -f0 0。 param->c0_encoder_format
-s0,--srcsize           channel0编码分辨率 1280x720 1920x1080 2560x1440 etc, eg: -s0 2560x1440。 param->c0_src_size, param->c0_src_w, param->c0_src_h
-ds0   channel0         channel0输出分辨率，如果未设置，即等于输入分辨率 1280x720 1920x1080 2560x1440 etc，eg: -ds0 2560x1440。 param->c0_dst_size, param->c0_dst_w, param->c0_dst_h
-vb,--vinbuf            vin buf num.
-vn,--vippnum           channel0使用的vipp编号。e.g.: -vn 0。 param->use_vipp_num
-pf,--pxlformat         channel0的vipp的pixel format。1:RT_PIXEL_YVU420SP, 12: RT_PIXEL_LBC_25X, e.g.:-pf 12。 param->pixelformat
-sp,--sharp             channel0是否开启编码锐化。0:不开启，1:开启。e.g.: -sp 0。 param->enable_sharp
-online,--online_mode   channel0是否开启在线编码。 e.g.: -online 0。 param->bonline_channel
-sbn,--share_buf        channel0在线编码的buf数量。e.g.: -sbn 2。param->share_buf_num
-rc,--rc_mode           channel0的码率模式。1:vbr, 0:cbr
-b0,--bitrate           channel0的码率。单位bps。 e.g.: -b0 1500000。 param->c0_bitraten
-cs,--colorspace        isp的颜色空间。取值为7:V4L2_COLORSPACE_JPEG, 3:V4L2_COLORSPACE_REC709, 31:V4L2_COLORSPACE_REC709_PART_RANGE
-out,--outputfile       输出文件的路径的前缀。e.g.: /mnt/extsd/stream0_encoder。param->OutputFilePath
-rs,--reset             是否测试reset size
-l,--loop_cnt           循环测试次数。
-lv,--loop_intv         循环测试时，两次测试的时间间隔，单位:ms。
```

测试命令示例：
./demo_reset_size -n 900 -s0 1280x720 -pf 12 -rs 1 -l 10 -lv 2000 -out /mnt/extsd/stream

生成文件：/mnt/extsd/stream_0.h264, stream_1.h264,...
*/

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <semaphore.h>
#include <signal.h>

#define LOG_TAG "demo_video"

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_log.h"

#define OUT_PUT_FILE_PREFIX "/tmp/stream0_reset_size"

static int max_bitstream_count = SAVE_BITSTREAM_COUNT;
FILE *out_file_0 = NULL;

static int stream_count_0 = 0;

static sem_t  finish_sem;
static int    video_finish_flag = 0;

demo_video_param mparam;

static uint64_t pre_pts = 0;
static int save_file_cnt = 0;
static int need_save_new_file = 0;

static int pre_pts_in_seconds = 0;
static int cb_stream_cnt_in_seconds = 0;

void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
	int keyframe = stream_info->keyframe_flag;

	if (stream_info->size0 == 0 || stream_info->data0 == NULL) {
		aw_logd("stream data error: data = %p, len = %d",stream_info->data0, stream_info->size0);
		return ;
	}

	if(stream_count_0 < max_bitstream_count)
	{

		uint64_t cur_time = get_cur_time_us();

		uint64_t pts = stream_info->pts;
		uint64_t pts_in_seconds = pts/1000/1000;
		unsigned char file_name[160] = {0};
		unsigned char new_file_name[160] = {0};

		if(stream_count_0%15 == 0)
		{
			aw_logd("*data = %p, len = %d, cnt = %d, kf = %d, pts = %llu us, %llu s; diff = %llu ms,  cur_time = %llu us, diff = %llu ms\n",
					stream_info->data0, stream_info->size0, stream_count_0, keyframe,
					pts, pts/1000000, (pts - pre_pts)/1000, cur_time, (cur_time - pts)/1000);
		}

		if(pts_in_seconds != pre_pts_in_seconds)
		{
			aw_logd("get video stream, fps = %d", cb_stream_cnt_in_seconds);
			pre_pts_in_seconds = pts_in_seconds;
			cb_stream_cnt_in_seconds = 0;
		}
		cb_stream_cnt_in_seconds++;

		pre_pts = pts;

		if(stream_count_0%450 == 0)
			need_save_new_file = 1;

		if((need_save_new_file == 1 && keyframe == 1)
			|| out_file_0 == NULL)
		{
			sprintf(file_name, "%s_%d.h264", mparam.OutputFilePath, save_file_cnt);
			aw_logd("save new file, cnt = %d, file_name = %s", stream_count_0, file_name);
			need_save_new_file = 0;

			if(out_file_0)
			{
				fclose(out_file_0);
				out_file_0 = NULL;
			}
			out_file_0 = fopen(file_name, "wb");
			save_file_cnt++;
		}
		if(out_file_0) {
			if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
				fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, out_file_0);

			fwrite(stream_info->data0, 1, stream_info->size0, out_file_0);

			if (stream_info->size1)
				fwrite(stream_info->data1, 1, stream_info->size1, out_file_0);
			if (stream_info->size2)
				fwrite(stream_info->data2, 1, stream_info->size2, out_file_0);
		}

        if(0)//(stream_count_0 == 0)
        {
			uint64_t time = get_cur_time_us();
			/* led_fwrite("/sys/class/gpio_sw/PF6/data", "0"); */
			aw_logw("route 0 save first stream buffer done, time: %lld.%lldms ", time/1000, time%1000);
            if (mparam.c0_encoder_format == 0)
			{
				sprintf(new_file_name, "%s_%d.h264", mparam.OutputFilePath, save_file_cnt);
			}
			else if(mparam.c0_encoder_format == 2)
			{
				sprintf(new_file_name, "%s_%d.h265", mparam.OutputFilePath, save_file_cnt);
			}
			rename(file_name, new_file_name);
        }

	}
	else
	{
		aw_logd("already arrive max_bitstream_count %d", max_bitstream_count);
		return ;
	}
	stream_count_0++;
	if(stream_count_0 >= max_bitstream_count && !video_finish_flag)
	{
		video_finish_flag = 1;
		sem_post(&finish_sem);
	}
}

static int reset_size(int channel_id, int cnt, int interval)
{
	int loop_cnt = cnt;
	int loop_interval = interval;
	int reset_w = 1280;
	int reset_h = 720;

	aw_logw("start reset size test, loop cnt: %d, loop interval: %d ms\n", loop_cnt, loop_interval);

	while(loop_cnt > 0)
	{
		usleep(loop_interval*1000);

		if (loop_cnt % 2 == 0) {
			reset_w = 640;
			reset_h = 480;
		} else {
			reset_w = 1280;
			reset_h = 720;
		}

		AWVideoInput_Start(channel_id, 0);
		AWVideoInput_ResetSize(channel_id, reset_w, reset_h);
		aw_logw("reset size[%dx%d], loop_cnt = %d",reset_w, reset_h, loop_cnt);
		stream_count_0 = 0;
		if(out_file_0)
		{
			fclose(out_file_0);
			out_file_0 = NULL;
		}
		AWVideoInput_Start(channel_id, 1);

		loop_cnt--;
	}

	aw_logw("reset size test end\n");

	return 0;
}

static void exit_demo()
{
	int i = 0;

	AWVideoInput_DeInit();
	aw_logd("exit: deInit end\n");
	sem_destroy(&finish_sem);
	if(out_file_0)
	{
		fclose(out_file_0);
		out_file_0 = NULL;
	}
	aw_logd("aw_demo, finish!\n");
	return ;
}

static void handle_exit(int signum)
{
	aw_logw("recv sig=%d, user want to exit!", signum);
	sem_post(&finish_sem);
}

int main(int argc, char** argv)
{
	demo_SetLogLevel(AW_LOG_LEVEL_DEBUG);
	AWVideoInput_SetLogLevel(AWRT_LOG_LEVEL_DEBUG);
#if (CONFIG_LOG_TOOL == LOG_TOOL_GLOG)
	GLogConfig stGLogConfig =
	{
		.FLAGS_logtostderr = 1,
		.FLAGS_colorlogtostderr = 1,
		.FLAGS_stderrthreshold = _GLOG_WARN,
		.FLAGS_minloglevel = _GLOG_INFO,
		.FLAGS_logbuflevel = -1,
		.FLAGS_logbufsecs = 0,
		.FLAGS_max_log_size = 1,
		.FLAGS_stop_logging_if_full_disk = 1,
	};
	strcpy(stGLogConfig.LogDir, "/tmp/log");
	strcpy(stGLogConfig.InfoLogFileNameBase, "LOG-");
	strcpy(stGLogConfig.LogFileNameExtension, "IPC-");
	log_init(argv[0], &stGLogConfig);
#endif

	aw_logw("reset size test start, time: %lld\n", get_cur_time_us());
	pthread_t		   thread = 0;
	int i = 0;
	int ret = 0;
	int channelId_0 = 0;

	stream_count_0 = 0;
	video_finish_flag = 0;
	save_file_cnt = 0;
	need_save_new_file = 0;

	memset(&mparam, 0, sizeof(demo_video_param));
	mparam.c0_encoder_format = -1;
	mparam.pixelformat = RT_PIXEL_NUM;
	mparam.use_vipp_num = 0;
	mparam.loop_cnt = 3;
	mparam.loop_interval = 2000; // unit: ms
	strcpy(mparam.OutputFilePath, OUT_PUT_FILE_PREFIX);
	mparam.src_fps = 15;
	/******** begin parse the config paramter ********/
	if(argc >= 2)
	{
		aw_logd("******************************\n");
		for(i = 1; i < (int)argc; i += 2)
		{
			ParseArgument(&mparam, argv[i], argv[i + 1]);
		}
		aw_logd("******************************\n");
	}
	else
	{
		aw_logd(" we need more arguments \n");
		PrintDemoUsage();
	}

	check_param(&mparam);

	if(mparam.encoder_num > 0)
		max_bitstream_count = mparam.encoder_num;
	else
		max_bitstream_count = SAVE_BITSTREAM_COUNT;

	channelId_0 = mparam.use_vipp_num;
	VideoInputConfig config_0;
	memset(&config_0, 0, sizeof(VideoInputConfig));
	config_0.channelId = channelId_0;
	config_0.fps     = mparam.src_fps;
	config_0.gop     = 30;
	config_0.mRcMode = mparam.rc_mode;
	config_0.qp_range.nMinqp = 35;
	config_0.qp_range.nMaxqp = 51;
	config_0.qp_range.nMinPqp = 35;
	config_0.qp_range.nMaxPqp = 51;
	config_0.qp_range.nQpInit = 35;
    config_0.pixelformat = mparam.pixelformat;
    config_0.enable_sharp = mparam.enable_sharp;
	config_0.bonline_channel = mparam.bonline_channel;
	config_0.share_buf_num = mparam.share_buf_num;
	config_0.breduce_refrecmem = 1;
	config_0.venc_video_signal.video_format = DEFAULT;
	config_0.venc_video_signal.full_range_flag = 1;
	config_0.venc_video_signal.src_colour_primaries = VENC_BT709;
	config_0.venc_video_signal.dst_colour_primaries = VENC_BT709;

	config_0.output_mode = OUTPUT_MODE_STREAM;
	config_0.width      = mparam.c0_src_w;
	config_0.height     = mparam.c0_src_h;
	config_0.bitrate    = mparam.c0_bitrate;
	config_0.encodeType = mparam.c0_encoder_format;
	config_0.drop_frame_num = 0;
	config_0.enable_wdr = 0;
	if (config_0.encodeType == 1) {//jpg encode
		config_0.jpg_quality = 80;
		if (mparam.encoder_num > 1) {//mjpg
			config_0.jpg_mode = mparam.jpg_mode = 1;
			config_0.bitrate = 12*1024*1024;
			config_0.bit_rate_range.bitRateMin = 10*1024*1024;
			config_0.bit_rate_range.bitRateMax = 14*1024*1024;
		}
	}
    else if(config_0.encodeType == 0) //h264
    {
        config_0.profile = VENC_H264ProfileMain;
	    config_0.level   = VENC_H264Level51;
    }
    else if(config_0.encodeType == 2) //h265
    {
        config_0.profile = VENC_H265ProfileMain;
	    config_0.level   = VENC_H265LevelDefault;
    }

	sem_init(&finish_sem, 0, 0);
	struct sigaction act;
	act.sa_handler = handle_exit;
	sigemptyset(&act.sa_mask);
	act.sa_flags = 0;
	if (sigaction(SIGINT, &act, NULL) < 0)
	{
		aw_loge("install signal SIGINT error");
	}
	AWVideoInput_Init();

	if(AWVideoInput_Configure(channelId_0, &config_0))
	{
		aw_loge("config err, exit!");
		goto _exit;
	}
   	AWVideoInput_CallBack(channelId_0, video_stream_cb, 1);
	ret = AWVideoInput_Start(channelId_0, 1);
	if (ret != 0)
	{
		aw_loge("fatal error! awChn[%d] start fail:%d", channelId_0, ret);
	}

	if (mparam.enable_reset_size) {
		reset_size(channelId_0, mparam.loop_cnt, mparam.loop_interval);
	}

	if(thread != 0)
		pthread_join(thread, (void**)&ret);

	//* wait for finish
	sem_wait(&finish_sem);
	AWVideoInput_Start(mparam.use_vipp_num, 0);

_exit:
	exit_demo();
#if (CONFIG_LOG_TOOL == LOG_TOOL_GLOG)
	log_quit();
#endif
	return 0;
}

