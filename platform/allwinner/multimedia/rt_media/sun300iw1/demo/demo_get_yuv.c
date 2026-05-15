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

#include <linux/videodev2.h>
#include <media/sunxi_camera_v2.h>

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_log.h"

//#include <linux/rpbuf.h>
#define OUT_PUT_FILE_2 "/tmp"
#define TEST_YUV_RESET_SIZE 0

static int max_bitstream_count = SAVE_BITSTREAM_COUNT;
FILE *out_file_0 = NULL;

demo_video_param mparam;

static int get_yuv_frame_data(int channel, VideoInputConfig* config)
{
	int ret = 0;
	unsigned char file_name[160] = {0};
	FILE *out_yuv_file = NULL;
	VideoYuvFrame mYuvFrame;
	int cnt = mparam.encoder_num;
	int bsave_yuv_data = 1;
	static int frame_cnt = 0;
	static uint64_t time_0 = 0;

	sprintf(file_name, "%s/%dx%d.yuv", mparam.OutputFilePath, config->width, config->height);
	out_yuv_file = fopen(file_name, "wb");
	if(out_yuv_file == NULL)
	{
		aw_loge("fopen failed");
	}

	while(cnt > 0)
	{
		if (AWVideoInput_Check_Wait_Start(channel)) {
			usleep(200*1000);
			aw_logd("wait start");
			continue;
		}
		if (frame_cnt == 0)
			time_0 = get_cur_time_us();
	#if TEST_YUV_RESET_SIZE
		if (cnt == 3) {
			int reset_w = 640, reset_h = 360;
			AWVideoInput_Start(channel, 0);
			AWVideoInput_ResetSize(channel, reset_w, reset_h);
			fclose(out_yuv_file);
			sprintf(file_name, "%s/rst_%dx%d.yuv", mparam.OutputFilePath, rt_ALIGN_XXB(16, reset_w), rt_ALIGN_XXB(16, reset_h));
			out_yuv_file = fopen(file_name, "wb");
			if(out_yuv_file == NULL)
			{
				aw_loge("fopen failed");
			}

			AWVideoInput_Start(channel, 1);
		}
		if (cnt == 8) {
			int reset_w = 1280, reset_h = 720;
			AWVideoInput_Start(channel, 0);
			AWVideoInput_ResetSize(channel, reset_w, reset_h);
			fclose(out_yuv_file);
			sprintf(file_name, "%s/rst_%dx%d.yuv", mparam.OutputFilePath, rt_ALIGN_XXB(16, reset_w), rt_ALIGN_XXB(16, reset_h));
			out_yuv_file = fopen(file_name, "wb");
			if(out_yuv_file == NULL)
			{
				aw_loge("fopen failed");
			}

			AWVideoInput_Start(channel, 1);
		}
	#endif
		memset(&mYuvFrame, 0, sizeof(VideoYuvFrame));
		ret = AWVideoInput_GetYuvFrame(channel, &mYuvFrame);

		aw_logv("ret = %d, cnt = %d; frame info: w&h = %d, %d; phyAddr = %p, %p, %p, virAddr = %p, %p, %p pts %llu\n",
				ret, cnt, mYuvFrame.widht, mYuvFrame.height,
				mYuvFrame.phyAddr[0], mYuvFrame.phyAddr[1], mYuvFrame.phyAddr[2],
				mYuvFrame.virAddr[0], mYuvFrame.virAddr[1], mYuvFrame.virAddr[2], mYuvFrame.pts);

		if(ret == 0)
		{
			int buf_size = mYuvFrame.widht*mYuvFrame.height*3/2;
		#if 1
			if(bsave_yuv_data == 1 && out_yuv_file != NULL)
				fwrite(mYuvFrame.virAddr[0], 1, buf_size, out_yuv_file);
		#endif
			frame_cnt++;
			if (get_cur_time_us() - time_0 >= 1000*1000) {
				aw_logd("get stream fps: %d cnt %d", frame_cnt, cnt);
				frame_cnt = 0;
				time_0 = get_cur_time_us();
			}
			AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);
		}
		if (ret != 0) {
			aw_logd("Getting yuv failed, break!");
			break;
		}
		cnt--;
	}

	if (out_yuv_file != NULL)
		fclose(out_yuv_file);
	return 0;
}

static void exit_demo()
{
	int i = 0;

	AWVideoInput_DeInit();
	aw_logd("exit: deInit end\n");
	if(out_file_0)
	{
		fclose(out_file_0);
		out_file_0 = NULL;
	}
	aw_logd("aw_demo, finish!\n");
	return ;
}

static int create_yuv_for_test_dma_overlay(struct dma_overlay_para *dma_overlay_ctx)
{
    int i;
    int ySize;
    int uvSize;

    if (!dma_overlay_ctx) {
        aw_loge("dma_overlay_ctx is NULL!\n");
        return -1;
    }

    aw_logd("ready to do create_yuv_for_test_dma_overlay\n");
    ySize = dma_overlay_ctx->overlay_width * dma_overlay_ctx->overlay_height;
    uvSize = ySize >> 1;
    /* set gray for image */
    memset(dma_overlay_ctx->overlay_data, 128, dma_overlay_ctx->length);

    return 0;
}

int main(int argc, char** argv)
{
	demo_SetLogLevel(AW_LOG_LEVEL_WARN);
	aw_logw("get yuv test start, time: %lld\n", get_cur_time_us());
	pthread_t		   thread = 0;
	int i = 0;
	int ret = 0;
	int channelId_0 = 0;

	memset(&mparam, 0, sizeof(demo_video_param));
	mparam.c0_encoder_format = -1;
	mparam.pixelformat = RT_PIXEL_NUM;
	mparam.use_vipp_num = 0;
	strcpy(mparam.OutputFilePath, OUT_PUT_FILE_2);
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
		max_bitstream_count = 1;
	channelId_0 = mparam.use_vipp_num;
	VideoInputConfig config_0;
	memset(&config_0, 0, sizeof(VideoInputConfig));
	config_0.channelId = channelId_0;
	config_0.gop     = 30;
    config_0.pixelformat = mparam.pixelformat;

	config_0.venc_video_signal.video_format = DEFAULT;
	switch(mparam.color_space)
	{
		case V4L2_COLORSPACE_JPEG:
		{
			config_0.venc_video_signal.full_range_flag = 1;
			config_0.venc_video_signal.src_colour_primaries = VENC_YCC;
			config_0.venc_video_signal.dst_colour_primaries = VENC_YCC;
			break;
		}
		case V4L2_COLORSPACE_REC709:
		{
			config_0.venc_video_signal.full_range_flag = 1;
			config_0.venc_video_signal.src_colour_primaries = VENC_BT709;
			config_0.venc_video_signal.dst_colour_primaries = VENC_BT709;
			break;
		}
		case V4L2_COLORSPACE_REC709_PART_RANGE:
		{
			config_0.venc_video_signal.full_range_flag = 0;
			config_0.venc_video_signal.src_colour_primaries = VENC_BT709;
			config_0.venc_video_signal.dst_colour_primaries = VENC_BT709;
			break;
		}
		default:
		{
			config_0.venc_video_signal.full_range_flag = 1;
			config_0.venc_video_signal.src_colour_primaries = VENC_BT709;
			config_0.venc_video_signal.dst_colour_primaries = VENC_BT709;
			break;
		}
	}
	config_0.output_mode = OUTPUT_MODE_YUV;
	config_0.width      = mparam.c0_src_w;
	config_0.height     = mparam.c0_src_h;
	config_0.bitrate    = mparam.c0_bitrate;
	config_0.encodeType = mparam.c0_encoder_format;
	config_0.dma_merge_mode = mparam.dma_merge_mode;
	aw_logd("mparam.dma_merge_mode = %d\n", mparam.dma_merge_mode);
	/* Only RTVI_DMA_STITCH_VERTICAL support insert dma overlay */
	if (config_0.dma_merge_mode == DMA_STITCH_VERTICAL) {
		if (mparam.dma_overlay_enable) {
			config_0.dma_overlay_ctx.dma_overlay_en = 1;
			if (mparam.dma_overlay_width == 0 || mparam.dma_overlay_height == 0) {
				aw_loge("mparam.dma_overlay: (%d, %d), set default 1920*336!\n", mparam.dma_overlay_width, mparam.dma_overlay_height);
				config_0.dma_overlay_ctx.overlay_width = 1920;
				config_0.dma_overlay_ctx.overlay_height = 336;
			} else {
				config_0.dma_overlay_ctx.overlay_width = mparam.dma_overlay_width;
				config_0.dma_overlay_ctx.overlay_height = mparam.dma_overlay_height;
			}
			aw_logd("It will set dma_overlay: (%d, %d)\n", config_0.dma_overlay_ctx.overlay_width,
				config_0.dma_overlay_ctx.overlay_height);
			config_0.dma_overlay_ctx.length = config_0.dma_overlay_ctx.overlay_width * config_0.dma_overlay_ctx.overlay_height
				* 3 / 2;
			config_0.dma_overlay_ctx.overlay_data = (unsigned char *)malloc(config_0.dma_overlay_ctx.length);
			if (config_0.dma_overlay_ctx.overlay_data) {
				create_yuv_for_test_dma_overlay(&config_0.dma_overlay_ctx);
			} else {
				aw_loge("overlay_data malloc failed!\n");
			}
		} else {
			aw_logw("It will not set dma overlay, please ensure that the resolution is correct\n");
		}
	}
	config_0.dma_merge_scaler_cfg.scaler_en = mparam.scaler_en;
	if (config_0.dma_merge_scaler_cfg.scaler_en) {
		config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.width = mparam.dma_merge_scaler_sensorA_width;
		config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.height = mparam.dma_merge_scaler_sensorA_height;
		config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.width = mparam.dma_merge_scaler_sensorB_width;
		config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.height = mparam.dma_merge_scaler_sensorB_height;
		aw_logd("SensorA: %dx%d, SensorB:  %dx%d\n", config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.width,
			config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.height, config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.width,
			config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.height);
	}

	AWVideoInput_Init();

	if(AWVideoInput_Configure(channelId_0, &config_0))
	{
		aw_loge("config err, exit!");
		goto _exit;
	}
	AWVideoInput_Start(channelId_0, 1);
	if (get_yuv_frame_data(channelId_0, &config_0) != 0) {
		goto _exit;
	}
	if(thread != 0)
		pthread_join(thread, (void**)&ret);

	AWVideoInput_Start(mparam.use_vipp_num, 0);

_exit:
	exit_demo();
	return 0;
}

