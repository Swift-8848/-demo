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

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_log.h"

#define OUT_PUT_FILE_PREFIX "/tmp/stream0_motion"

#define MOTION_SEARCH_DYNAMIC_ADJUST_UPDATE_INTV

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

#ifdef MOTION_SEARCH_DYNAMIC_ADJUST_UPDATE_INTV
		if (mparam.enable_motion_search && 50 == stream_count_0) // for test
		{
			int dst_update_interval = 3;
			AWVideoInput_GetMotionSearchParam(stream_info->channel_id, &mparam.motion_search_param);
			if (mparam.motion_search_param.update_interval != dst_update_interval)
			{
				aw_logw("channel %d change update_interval %d -> %d", stream_info->channel_id, mparam.motion_search_param.update_interval, dst_update_interval);
				mparam.motion_search_param.update_interval = dst_update_interval;
				AWVideoInput_SetMotionSearchParam(stream_info->channel_id, &mparam.motion_search_param);
			}
		}
#endif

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
			save_file_cnt++;
			sprintf(file_name, "%s_%d.h264", mparam.OutputFilePath, save_file_cnt);
			aw_logd("save new file, cnt = %d, file_name = %s", stream_count_0, file_name);
			need_save_new_file = 0;

			if(out_file_0)
			{
				fclose(out_file_0);
			}
			out_file_0 = fopen(file_name, "wb");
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

		if(stream_count_0 == 0)
		{
			uint64_t time = get_cur_time_us();
			/* led_fwrite("/sys/class/gpio_sw/PF6/data", "0"); */
			aw_logw("route 0 save first stream buffer done, time: %lld.%lldms ", time/1000, time%1000);
			if (mparam.c0_encoder_format == 0)
			{
				sprintf(new_file_name, "%s_%d_%lld.%lldms.h264", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
			}
			else
			{
				sprintf(new_file_name, "%s_%d_%lld.%lldms.h265", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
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

static int motion_search_thread(void* param)
{
	if (mparam.c0_encoder_format == 1)
		return -1;
	usleep(2*1000*1000);
	int channel_id = *(int *)param;
	int ret = 0;
	int i = 0;
	int motion_count = 0;
	int motion_detect = 0;
	int count = 0;
	if (mparam.enable_motion_search_use_default_cfg) {
		AWVideoInput_GetMotionSearchParam(channel_id, &mparam.motion_search_param);
		count = mparam.motion_search_param.hor_region_num * mparam.motion_search_param.ver_region_num;
		aw_logw("get from velib hor_region_num = %d, ver_region_num = %d", mparam.motion_search_param.hor_region_num, mparam.motion_search_param.ver_region_num);
	} else {
		count = MOTION_SEARCH_TOTAL_NUM;
	}
	int result_len = count*sizeof(VencMotionSearchRegion);
	VencMotionSearchRegion *pMotionSearchResult = (VencMotionSearchRegion *)malloc(result_len);
	if (pMotionSearchResult == NULL) {
		aw_loge("fatal error, malloc pMotionSearchResult failed! len=%d", result_len);
		return -1;
	}
	memset(pMotionSearchResult, 0, result_len);
	aw_logd("result_len = %d", result_len);
	for (int j = 0; j < 60; j++) {
		VencMotionSearchResult sMotion_result;
		memset(&sMotion_result, 0, sizeof(VencMotionSearchResult));
		VencMotionSearchRegion* region = pMotionSearchResult;

		sMotion_result.region = region;
		aw_logd("get motion search result = %d", j);
		ret = AWVideoInput_GetMotionSearchResult(channel_id, &sMotion_result);
		for(i = 0; i < count; i++)
		{
			if (region[i].is_motion)
			{
				// aw_logd("i = %d, totalN = %d, intraN = %d, largeMvN = %d, smallMvN = %d, zeroMvN = %d, largeSadN = %d, is_motion = %d, region:%d,%d,%d,%d",
				// 	i, region[i].total_num, region[i].intra_num,
				// 	region[i].large_mv_num, region[i].small_mv_num,
				// 	region[i].zero_mv_num, region[i].large_sad_num,
				// 	region[i].is_motion,
				// 	region[i].pix_x_bgn, region[i].pix_x_end,
				// 	region[i].pix_y_bgn, region[i].pix_y_end);
				motion_count++;
			}
		}
		if (motion_count > 30)
			motion_detect = 1;
		else
			motion_detect = 0;
		aw_logw("motion result = %d,motion count = %d", motion_detect, motion_count);
		motion_count = 0;
		usleep(42*1000);
	}
	free(pMotionSearchResult);
	pMotionSearchResult = NULL;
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
	aw_logw("aw_demo, finish!\n");
	return ;
}

int main(int argc, char** argv)
{
	demo_SetLogLevel(AW_LOG_LEVEL_WARN);
	aw_logw("motion search test start, time: %lld\n", get_cur_time_us());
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
	strcpy(mparam.OutputFilePath, OUT_PUT_FILE_PREFIX);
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
	config_0.fps     = 15;
	config_0.gop     = 30;
	config_0.mRcMode = AW_VBR;
    if (mparam.enable_motion_search)
    {
        config_0.product_mode     = PRODUCT_STATIC_IPC;
    }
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

    if (!(config_0.mRcMode == AW_VBR ||
        PRODUCT_STATIC_IPC == config_0.product_mode ||
        PRODUCT_MOVING_IPC == config_0.product_mode ||
        PRODUCT_DOORBELL == config_0.product_mode))
    {
        aw_logw("channel %d MOTION SEARCH only for VBR mode or IPC or DOORBELL, vbr=%d, product_mode=%d",
            channelId_0, config_0.mRcMode, config_0.product_mode);
    }

	AWVideoInput_Init();
	sem_init(&finish_sem, 0, 0);

	if(AWVideoInput_Configure(channelId_0, &config_0))
	{
		aw_loge("config err, exit!");
		goto _exit;
	}
   	AWVideoInput_CallBack(channelId_0, video_stream_cb, 1);
	AWVideoInput_Start(channelId_0, 1);

	if (mparam.enable_motion_search) {
		if (config_0.encodeType == 0 || config_0.encodeType == 2) {
			init_motion_search_param(&mparam.motion_search_param, mparam.enable_motion_search_use_default_cfg);
			AWVideoInput_SetMotionSearchParam(channelId_0, &mparam.motion_search_param);
		}
	}

    if (mparam.enable_motion_search) {
        pthread_t motion_thread = 0;
        pthread_create(&motion_thread, NULL, motion_search_thread, (void*)&channelId_0);

        if(motion_thread != 0)
            pthread_join(motion_thread, (void**)&ret);
    }

	//* wait for finish
	sem_wait(&finish_sem);
	AWVideoInput_Start(mparam.use_vipp_num, 0);

_exit:
	exit_demo();
	return 0;
}

