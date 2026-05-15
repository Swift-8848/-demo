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

  测试命令示例：

  单路编码:
  ./demo_video_in -n 150 -s0 1280x720 -sfps 15 -dfps 15 -f0 0 -vn 0 -pf 12 -sp 1 -b0 1500000 -cs 3 -online 1 -sbn 1 -out /mnt/extsd/demo_video_in_stream_online
  ./demo_video_in -n 150 -s0 1280x720 -sfps 15 -dfps 15 -f0 0 -vn 0 -pf 12 -sp 1 -b0 1500000 -cs 3 -vb 4            -out /mnt/extsd/demo_video_in_stream_offline

  双路编码:
  ./demo_video_in -n 150 -s0 1280x720 -sfps 15 -dfps 15 -f0 0 -vn  0 -pf 12 -sp 1 -b0 1500000 -cs 3 -vb 4 -online 1 -sbn 2 -out /mnt/extsd/demo_video_in_stream_online
                  -snd 1 -s1  640x360                   -f1 0 -vn1 4 -pf1 1       -b1  800000
  ./demo_video_in -n 150 -s0 1280x720 -sfps 15 -dfps 15 -f0 0 -vn  0 -pf 12 -sp 1 -b0 1500000 -cs 3 -vb 4                  -out /mnt/extsd/demo_video_in_stream_offline
                  -snd 1 -s1  640x360                   -f1 0 -vn1 4 -pf1 1       -b1  800000
*/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/resource.h>

#define LOG_TAG "demo_video"

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_log.h"
#include <media/vin_video_base.h>
#include <ion_mem_alloc.h>
#include "rt_aiservice_pdet.h"
#include "rt_de_hw_scale.h"

#include "rt_motion_pdet.h"
#include "rt_motion_detect_common.h"

#define JPEG_WIDTH   (320)
#define JPEG_HEIGHT  (180)

#define PDET_INPUT_W (320)
#define PDET_INPUT_H (192)
#define PDET_INPUT_C (3)
#define PDET_RUN_INTV (5)

#define ENABLE_OSD_FUNCTION   (0)
#define ENABLE_CATCH_JPEG     (1)

#define ENABLE_GET_BIN_IMAGE_DATA (0)
#define ENABLE_GET_MV_INFO_DATA   (0)
#define ENABLE_GET_LV_SET_IR      (0)

#define TESET_ROI_FUNC 	  0

#define ENABLE_SET_HFLIP (0)
#define ENABLE_SET_VFLIP (0)
#define ENABLE_SET_PLF   (0)

#define ENABLE_SET_I_FRAME (0)
#define ENABLE_RESET_ENCODER_TYPE (0)
#define ENABLE_RESET_SIZE (0)

#define ENABLE_SET_VBR_PARAM (0)
#define ENABLE_GET_SUM_MAD (0)

#define ENABLE_GET_MOTION_SEARCH_RESULT 0
//#define MOTION_SEARCH_DYNAMIC_ADJUST_UPDATE_INTV

#define ENABLE_DYNAMIC_SET_QP_AND_BITRATE_AND_FPS (0)
#define ENABLE_SET_SUPER_FRAME_PARAM (0)

#define DROP_STREAM_DATA (0)

#define TEST_CROP_FUNC 1

#define TEST_OUTSIDE_YUV 0

#define TEST_INSERT_P_SKIP 0
#define TEST_INSERT_NULL_FRAME 0

#define TEST_DROP_FRAME (0)

#define OUT_PUT_FILE_PREFIX "/tmp/stream"

#define OUT_PUT_FILE_2 "/mnt/extsd/data.yuv"
#define OUT_PUT_FILE_3 "/mnt/extsd/stream0.h265"
#define OUT_PUT_FILE_JPEG "/tmp/data.jpg"
#define OUT_PUT_FILE_BIN_IMAGE "/mnt/extsd/bin_image.data"
#define OUT_PUT_FILE_MV_INFO   "/mnt/extsd/mv_info.data"

#define IN_OSD_ARGB_FILE "/mnt/extsd/01_argb_464x32_time.dat"
#define IN_OSD_ARGB_FILE_1 "/mnt/extsd/03_argb_864x160_time.argb"

#define ENABLE_ISP_REG_GET	(0)
#define ISP_REG_SAVE_FILE 	"/tmp/isp_reg_save.h";

#define ENABLE_ISP_PARAM (0)

//#define ALIGN_XXB(y, x) (((x) + ((y)-1)) & ~((y)-1))


#define ENABLE_TEST_SET_CAMERA_MOVE_STATUS  (0)
#define ENABLE_TEST_SET_CAMERA_ADAPTIVE_MOVING_AND_STATIC (0)

static int max_bitstream_count = SAVE_BITSTREAM_COUNT;
FILE *out_file_0 = NULL;
FILE *out_file_1 = NULL;

static int stream_count_0 = 0;
static int stream_count_1 = 0;

static int64_t time_start = 0;
static int64_t time_end = 0;

static int64_t time_pdet_end = 0;

static int64_t time_aw_start = 0;

static sem_t  finish_sem;
static int    video_finish_flag = 0;


demo_video_param mparam;

static int led_fwrite(const char *_path, const char *val_str)
{
	FILE * stream = NULL;
	size_t len = 0;

	//aw_logd("led_write: path = %s, val = %s\n", _path, val_str);

	stream = fopen(_path, "w");
	if (!stream) {
		fprintf(stderr, "Cannot open:%s\n", _path);
		return -EINVAL;
	}

	len = strlen(val_str);

	if (len != fwrite(val_str, 1, len, stream)) {
		fprintf(stderr, "[err] %s --->fwrite size: %d\n",
			val_str, (int)len);
		fclose(stream);
		return -EINVAL;
	}

	fprintf(stdout, "echo %s > %s\n", val_str, _path);
	fclose(stream);

	return 0;
}

static uint64_t pre_pts = 0;
static int save_file_cnt = 0;
static int need_save_new_file = 0;

static int pre_pts_in_seconds = 0;
static int cb_stream_cnt_in_seconds = 0;

static int thread_exit_flag = 0;

void channel_thread_exit(int channel)
{
	sem_post(&finish_sem);
}

void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
	int keyframe = stream_info->keyframe_flag;
	static int cnt = 0;
	static uint64_t time_0 = 0;
	size_t ret = 0;

	if (stream_info->size0 == 0 || stream_info->data0 == NULL) {
		aw_logd("stream data error: data = %p, len = %d",stream_info->data0, stream_info->size0);
		return ;
	}

	if(stream_count_0 < max_bitstream_count)
	{

#if ENABLE_GET_MOTION_SEARCH_RESULT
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
		time_end = get_cur_time_us();

		if(stream_count_0 == 0)
		{
			aw_logd("time of first stream: = %lld\n",time_end - time_aw_start);
			/* led_fwrite("/sys/class/gpio_sw/PH11/data", "0"); */
		}

		//if((time_end - time_start) > 30000)
		//if(stream_count_0%200 == 0)
		if(stream_count_0 == 0)
		{
			aw_logd("save first bitstream[0]: count = %d, time = %.3f s\n",
			          stream_count_0,
			          ((float)(time_end - time_start)/1000/1000));
		}

		/*
		if((time_end - time_start) > 30000)
		{
			aw_logd("big time [0]: data = %p, len = %d, count = %d, time = %lld\n",
			data, len, stream_count_0,
			(time_end - time_start));
		}
		*/

		time_start = get_cur_time_us();


#if (DROP_STREAM_DATA == 0)
		if(stream_count_0%450 == 0)
			need_save_new_file = 1;

		if((need_save_new_file == 1 && keyframe == 1)
			|| out_file_0 == NULL)
		{
			if (mparam.c0_encoder_format == RT_VENC_CODEC_H264)
				sprintf(file_name, "%s%d_%d.h264", mparam.OutputFilePath, stream_info->channel_id, save_file_cnt);
			else if (mparam.c0_encoder_format == RT_VENC_CODEC_JPEG) {
				if (mparam.jpg_mode)
					sprintf(file_name, "%s%d_%d.mjpeg", mparam.OutputFilePath, stream_info->channel_id, save_file_cnt);
				else
					sprintf(file_name, "%s%d_%d.jpg", mparam.OutputFilePath, stream_info->channel_id, save_file_cnt);
			}
			else if (mparam.c0_encoder_format == RT_VENC_CODEC_H265)
				sprintf(file_name, "%s%d_%d.h265", mparam.OutputFilePath, stream_info->channel_id, save_file_cnt);
			aw_logd("save new file, cnt = %d, file_name = %s", stream_count_0, file_name);
			need_save_new_file = 0;

			if(out_file_0)
			{
				fclose(out_file_0);
			}
			out_file_0 = fopen(file_name, "wb");
			if (stream_count_0 == 0)
				time_0 = get_cur_time_us();
			save_file_cnt++;
		}
		if(out_file_0) {
		#if 1
			if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf) {
				fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, out_file_0);
			}

			// char *str = malloc(stream_info->size0);
			// memcpy(str, stream_info->data0, stream_info->size0);
			// fwrite(str, stream_info->size0, 1, out_file_0);
			// free(str);
			aw_logv("data0 %p %d", stream_info->data0, stream_info->size0);
			ret = fwrite(stream_info->data0, stream_info->size0, 1, out_file_0);

			if (stream_info->size1)
				fwrite(stream_info->data1, 1, stream_info->size1, out_file_0);
			if (stream_info->size2)
				fwrite(stream_info->data2, 1, stream_info->size2, out_file_0);
		#endif
			cnt++;
			if (get_cur_time_us() - time_0 >= 1000*1000) {
				aw_logd("get stream fps: %d stream_count_0 %d", cnt, stream_count_0);
				cnt = 0;
				time_0 = get_cur_time_us();
			}
		}

		if(stream_count_0 == 0)
		{
			uint64_t time = get_cur_time_us();
			/* led_fwrite("/sys/class/gpio_sw/PF6/data", "0"); */
			aw_logw("channel %d save first stream buffer done, time: %lld.%lldms ", stream_info->channel_id, time/1000, time%1000);
			if (mparam.stream_show_time) {
				if (mparam.c0_encoder_format == RT_VENC_CODEC_H264) {
					sprintf(new_file_name, "%s_%d_%lld.%lldms.h264", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
				} else if (mparam.c0_encoder_format == RT_VENC_CODEC_H265) {
					sprintf(new_file_name, "%s_%d_%lld.%lldms.h265", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
				} else if (mparam.c0_encoder_format == RT_VENC_CODEC_JPEG) {
					if (mparam.jpg_mode)
						sprintf(new_file_name, "%s_%d_%lld.%lldms.mjpeg", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
					else
						sprintf(new_file_name, "%s_%d_%lld.%lldms.jpg", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
				} else {
					sprintf(new_file_name, "%s_%d_%lld.%lldms.unkown", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
				}
				rename(file_name, new_file_name);
			}
		}
#endif
	}
	else
	{
		aw_logd("already arrive max_bitstream_count %d", max_bitstream_count);
		return ;
	}
	stream_count_0++;

#if TEST_INSERT_P_SKIP
	if (stream_count_0 == 20)
		AWVideoInput_SetPSkip(MAIN_CHANNEL_CHANNEL_ID, 1);
#endif

#if TEST_INSERT_NULL_FRAME
	if (stream_count_0 == 20)
		AWVideoInput_SetNullFrame(MAIN_CHANNEL_CHANNEL_ID, 1);
#endif

#if ENABLE_SET_I_FRAME
	if(stream_count_0 == 2 || stream_count_0 == 10)
		AWVideoInput_SetIFrame(0, 0);
	if(stream_count_0 == 45)
		AWVideoInput_SetIFrame(0, 1);
#endif
#if 0
	/*ircut*/
	RTIrParam pIrParam;
	if (stream_count_0 == 0) {
		pIrParam.grey = 0;
		pIrParam.ir_on = 0;
		pIrParam.ir_flash_on = 0;
		AWVideoInput_SetIrParam(0, &pIrParam);
		aw_logd("********************%d:change to day mode\n", stream_count_0);
	} else if (stream_count_0 == 50) {
		pIrParam.grey = 1;
		pIrParam.ir_on = 1;
		pIrParam.ir_flash_on = 1;
		AWVideoInput_SetIrParam(0, &pIrParam);
		aw_logd("********************%d:change to night mode\n", stream_count_0);
	} else if (stream_count_0 == 100) {
		pIrParam.grey = 0;
		pIrParam.ir_on = 0;
		pIrParam.ir_flash_on = 0;
		AWVideoInput_SetIrParam(0, &pIrParam);
		aw_logd("********************%d:change to day mode\n", stream_count_0);
	} else if (stream_count_0 == 150) {
		pIrParam.grey = 1;
		pIrParam.ir_on = 1;
		pIrParam.ir_flash_on = 1;
		AWVideoInput_SetIrParam(0, &pIrParam);
		aw_logd("********************%d:change to night mode\n", stream_count_0);
	} else if (stream_count_0 == 200) {
		pIrParam.grey = 0;
		pIrParam.ir_on = 0;
		pIrParam.ir_flash_on = 0;
		AWVideoInput_SetIrParam(0, &pIrParam);
		aw_logd("********************%d:change to day mode\n", stream_count_0);
	}

	/*hist*/
	int i, j = 0;
	unsigned int hist[256];
	memset(hist, 0, 256*sizeof(unsigned int));
	if (stream_count_0 == 50) {
		AWVideoInput_GetHist(0, hist);
		for (i = 0; i < 256; i++) {
			j++;
			printf("0x%8x, ", hist[i]);
			if (j%8 == 0)
				printf("\n");
		}
	}

	if (stream_count_0 == 30)
			AWVideoInput_SetAeMeteringMode(0, RT_AE_METERING_MODE_CENTER);

	RTIspCtrlAttr isp_ctrl_attr;

	isp_ctrl_attr.isp_ctrl_id = RT_ISP_CTRL_HIGH_LIGHT;
	isp_ctrl_attr.value = 15;
	if (stream_count_0 == 20)
		AWVideoInput_SetIspAttrCfg(0, &isp_ctrl_attr);
#endif
	if (mparam.enable_orl) {
		int i;
		RTIspOrl isp_orl;
		memset(&isp_orl, 0, sizeof(RTIspOrl));
		isp_orl.on = 1;
		isp_orl.orl_cnt = 16;
		isp_orl.orl_width = 4;
		for (i = 0; i < isp_orl.orl_cnt; i++) {
			isp_orl.orl_win[i].width = 70;
			isp_orl.orl_win[i].height = 60;
			isp_orl.orl_win[i].left = 70*i;
			isp_orl.orl_win[i].top = 60*i;
			isp_orl.orl_win[i].rgb_orl = 0xff0000 >> ((i % 3)*8);

		}
		if (stream_count_0 == 0) {
			isp_orl.on = 1;
			isp_orl.orl_cnt = 16;
			isp_orl.orl_width = 1;
			AWVideoInput_SetIspOrl(0, &isp_orl);
		} else if (stream_count_0 == 50) {
			isp_orl.on = 1;
			isp_orl.orl_cnt = 10;
			isp_orl.orl_width = 2;
			AWVideoInput_SetIspOrl(0, &isp_orl);
		} else if (stream_count_0 == 100) {
			isp_orl.on = 1;
			isp_orl.orl_cnt = 5;
			isp_orl.orl_width = 4;
			AWVideoInput_SetIspOrl(0, &isp_orl);
		} else if (stream_count_0 == 150) {
			isp_orl.on = 0;
			isp_orl.orl_cnt = 5;
			isp_orl.orl_width = 6;
			AWVideoInput_SetIspOrl(0, &isp_orl);
		}
	}
	if(stream_count_0 >= max_bitstream_count && !video_finish_flag)
	{
		video_finish_flag = 1;
		sem_post(&finish_sem);
	}
}

static int ChnCbImpl_AWVideoInputCallback(void *pAppData, int channel, AWVideoInput_EventType event, int nData1,
	int nData2, void *pEventData)
{
	int result = 0;
	switch(event)
	{
		case AWVideoInput_Event_DropFrame:
		{
			int nDropNum = nData1;
			aw_logd("recorder[%d] receives dropFrameNum[%d] event, need control other recorder to drop frame!", channel, nDropNum);
			if (mparam.en_second_channel)
			{
				result = AWVideoInput_DropFrame(mparam.use_vipp_num_1, nDropNum);
				if (result != 0)
				{
					aw_loge("fatal error! second channel[%d] drop [%d]frame fail[%d]", mparam.use_vipp_num_1, nDropNum, result);
				}
			}
			else
			{
				result = 0;
			}
			break;
		}
		case AWVideoInput_Event_StreamReady:
		{
			aw_logd("need implement to replace Video_Input_cb");
			break;
		}
		case AWVideoInput_Event_WaitErrorExit:
		{
			aw_logd("need implement to replace Channel_Thread_exit");
			break;
		}
		default:
		{
			aw_loge("fatal error! unknown event:%d", event);
			result = -1;
			break;
		}

	}
	return result;
}

static int save_file_cnt_1 = 0;
static int need_save_new_file_1 = 0;


void video_stream_cb_1(const AWVideoInput_StreamInfo* stream_info)
{
	int keyframe = stream_info->keyframe_flag;

	if (stream_info->size0 == 0 || stream_info->data0 == NULL) {
		aw_logd("stream data error: data = %p, len = %d",stream_info->data0, stream_info->size0);
		return ;
	}

	if(stream_count_1 < max_bitstream_count)
	{
		//if(stream_count_1%200 == 0)
		{
		//aw_logd("save bitstream[1]: data = %p, len = %d, count = %d\n",
		//      data, len, stream_count_1);
		}
		unsigned char file_name[160] = {0};
		unsigned char new_file_name[160] = {0};
#if (DROP_STREAM_DATA == 0)
		if(stream_count_1%450 == 0)
			need_save_new_file_1 = 1;

		if((need_save_new_file_1 == 1 && keyframe == 1)
			|| out_file_1 == NULL)
		{
			sprintf(file_name, "%s%d_%d.h264", mparam.OutputFilePath, stream_info->channel_id, save_file_cnt_1);
			aw_logd("save new file, cnt = %d, file_name = %s", stream_count_1, file_name);
			need_save_new_file_1 = 0;

			if(out_file_1)
			{
				fclose(out_file_1);
			}
			out_file_1 = fopen(file_name, "wb");
			save_file_cnt_1++;
		}
		if(out_file_1) {
			if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
				fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, out_file_1);

			fwrite(stream_info->data0, 1, stream_info->size0, out_file_1);

			if (stream_info->size1)
				fwrite(stream_info->data1, 1, stream_info->size1, out_file_1);
			if (stream_info->size2)
				fwrite(stream_info->data2, 1, stream_info->size2, out_file_1);
		}

		if(stream_count_1 == 0)
		{
			uint64_t time = get_cur_time_us();
			/* led_fwrite("/sys/class/gpio_sw/PF6/data", "0"); */
			aw_logw("channel %d save first stream buffer done, time: %lld.%lldms ", stream_info->channel_id, time/1000, time%1000);
			if (mparam.stream_show_time) {
				if (mparam.c1_encoder_format == RT_VENC_CODEC_H264)
					sprintf(new_file_name, "%s_%d_%lld.%lldms.h264", mparam.OutputFilePath, save_file_cnt_1, time/1000, time%1000);
				else if (mparam.c1_encoder_format == RT_VENC_CODEC_H265)
					sprintf(new_file_name, "%s_%d_%lld.%lldms.h265", mparam.OutputFilePath, save_file_cnt_1, time/1000, time%1000);
				else if (mparam.c1_encoder_format == RT_VENC_CODEC_JPEG)
					sprintf(new_file_name, "%s_%d_%lld.%lldms.jpg", mparam.OutputFilePath, save_file_cnt_1, time/1000, time%1000);
				else
					sprintf(new_file_name, "%s_%d_%lld.%lldms.unkown", mparam.OutputFilePath, save_file_cnt, time/1000, time%1000);
				rename(file_name, new_file_name);
			}
		}
		stream_count_1++;
#endif

	}
	else
	{
		aw_logd("already arrive max_bitstream_count %d", max_bitstream_count);
		return ;
	}
}

typedef struct {
	unsigned int width;
	unsigned int height;
	unsigned char* argb_addr;
	unsigned int size;
}BitMapInfoS;


#define MAX_BITMAP_NUM (8)
BitMapInfoS bit_map_info[MAX_BITMAP_NUM];

int init_overlay_info(VideoInputOSD *pOverlayInfo, int index)
{
	int i = index;
	unsigned char num_bitMap = 1;
	BitMapInfoS* pBitMapInfo;
	unsigned int start_x;
	unsigned int start_y;

	FILE* icon_hdle = NULL;
	int width  = pOverlayInfo->item_info[i].widht;
	int height = pOverlayInfo->item_info[i].height;
	unsigned char *argb_addr = NULL;

	if(num_bitMap > MAX_BITMAP_NUM)
	{
		aw_logd("error: num_bitmap[%d] is too big", num_bitMap);
		return -1;
	}

	if (pOverlayInfo->item_info[index].osd_type == NORMAL_OVERLAY
		|| pOverlayInfo->item_info[index].osd_type == LUMA_REVERSE_OVERLAY) {
		int bitmap_size = width * height * 4;

		icon_hdle = fopen(IN_OSD_ARGB_FILE, "r");
		aw_logd("icon_hdle = %p",icon_hdle);
		if (icon_hdle == NULL)
		{
			aw_loge("get icon_hdle error: %s\n", IN_OSD_ARGB_FILE);
			return -1;
		}

		if(argb_addr == NULL)
		{
			argb_addr = (unsigned char*)malloc(bitmap_size);

			if(argb_addr == NULL)
			{
				aw_logd("malloc bit_map_info[%d].argb_addr fail\n", i);
				if (icon_hdle) {
					fclose(icon_hdle);
					icon_hdle = NULL;
				}
				return -1;
			}
			memset(argb_addr, 0, bitmap_size);
		}
		aw_logd("bitMap[%d] size[%d,%d], argb_addr:%p\n", i, width, height, argb_addr);

		int ret;
		ret = fread(argb_addr, 1, bitmap_size, icon_hdle);
		if(ret != bitmap_size)
			aw_logd("read bitMap[%d] error, ret value:%d\n", i, ret);

		fseek(icon_hdle, 0, SEEK_SET);

		fclose(icon_hdle);

		pOverlayInfo->argb_type = VENC_OVERLAY_ARGB8888;
		aw_logd("osd_num:%d, argb_type:%d\n", pOverlayInfo->osd_num, pOverlayInfo->argb_type);

		start_x = 80;
		start_y = 68;

		if(width%16 !=0 || height%16 !=0)
		{
			aw_logd("error: w or h is not 16_align: %d, %d", width, height);
			//continue;
		}
		pOverlayInfo->item_info[i].data_buf = argb_addr;
		pOverlayInfo->item_info[i].data_size = bitmap_size;

	} else if (pOverlayInfo->item_info[index].osd_type == COVER_OVERLAY) {
		aw_logd("osd_type COVER_OVERLAY!");
	} else {
		aw_logd("not support!");
	}

	aw_logd("osd item info[%d]: x = %d, y = %d, w = %d, h = %d, buf = %p, size = %d",
	i, pOverlayInfo->item_info[i].start_x, pOverlayInfo->item_info[i].start_y,
	pOverlayInfo->item_info[i].widht, pOverlayInfo->item_info[i].height,
	pOverlayInfo->item_info[i].data_buf, pOverlayInfo->item_info[i].data_size);

	return 0;
}

static int catch_jpeg(catch_jpeg_config *p_jpg_config, int jpg_num, char *path)
{
	char* buf = NULL;
	int bufLen = p_jpg_config->width*p_jpg_config->height/2;
	int ret = 0;
	AWVideoInput_State channel_state = 0;

	buf = malloc(bufLen);
	if(buf == NULL)
	{
		aw_logd("catch_jpeg, error: malloc failed");
		return -1;
	}
	memset(buf, 0, bufLen);

	int cur_len = bufLen;

	while(jpg_num > 0)
	{
		channel_state = AWVideoInput_Get_channel_state(p_jpg_config->channel_id);
		if (AWVideoInput_Get_csi_status(p_jpg_config->channel_id) == 0 || channel_state != VIDEO_INPUT_STATE_EXCUTING) {
			usleep(200*1000);
			aw_logd("channel %d jpg wait start", p_jpg_config->channel_id);
			continue;
		}
		AWVideoInput_CatchJpegConfig(p_jpg_config);
		cur_len = bufLen;
		ret = AWVideoInput_CatchJpeg(buf, &cur_len, p_jpg_config->channel_id);

		aw_logd("channel %d, catch jpeg: buf = %p, size = %d, ret = %d, w = %d, h = %d, cnt = %d\n", p_jpg_config->channel_id,
			buf, cur_len, ret, p_jpg_config->width, p_jpg_config->height, jpg_num);
		usleep(200*1000);

		if(ret != 0) {
			aw_loge("channel %d catch jpeg failed\n", p_jpg_config->channel_id);
			free(buf);
			return -1;
		}
		jpg_num--;
	}

	FILE* file = fopen(path, "wb");
	if(file == NULL)
	{
		aw_logd("fopen failed\n");
		return -1;
	}

	fwrite(buf, 1, bufLen, file);

	fclose(file);

	free(buf);

	return 0;
}

static int runPdet(int channel, VideoInputConfig* config, MotionPdetParam *pMotionPdetParam)
{
	SamplePdetInfo *pPdetInfo = pMotionPdetParam->pPdetInfo;
	SampleDewbInfo *pDewbInfo = pMotionPdetParam->pDewbInfo;
	MotionDetectRectInfo *pMotionLastData = &pMotionPdetParam->mMotionLastData;

	int ret = 0;
	VideoYuvFrame mYuvFrame;
	int cnt = mparam.encoder_num;
	uint64_t time_1 = 0, time_2 = 0, time_3 = 0, time_4 = 0;
	unsigned int pdet_run_intv = PDET_RUN_INTV;
	static int pdet_cnt = 0;

	aw_logd("runPdet begin!\n");


	while(cnt > 0)
	{
		if (AWVideoInput_Check_Wait_Start(channel)) {
			usleep(200*1000);
			aw_logd("wait start");
			continue;
		}

		aw_logv("ret = %d, cnt = %d; frame info: w&h = %d, %d; phyAddr = %p, %p, %p, virAddr = %p, %p, %p time %lld\n",
				ret, cnt, mYuvFrame.widht, mYuvFrame.height,
				mYuvFrame.phyAddr[0], mYuvFrame.phyAddr[1], mYuvFrame.phyAddr[2],
				mYuvFrame.virAddr[0], mYuvFrame.virAddr[1], mYuvFrame.virAddr[2], get_cur_time_us());

		memset(&mYuvFrame, 0, sizeof(VideoYuvFrame));
		ret = AWVideoInput_GetYuvFrame(channel, &mYuvFrame);
		if (ret != 0) {
			aw_loge("Getting yuv failed, break!");
			break;
		}
		else if(0 == cnt % pdet_run_intv)
		{
			/* DE use VIN dma_buf */
			pDewbInfo->mInputInfo.mIonFd = mYuvFrame.fd;

			ret = motion_pdet_prepare(pMotionPdetParam, mYuvFrame.virAddr[0]);
			if(ret < 0)
			{
				aw_loge("fatal error! motion_pdet_prepare fail! \n");
				AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);
				continue;
			}
			AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);

			motion_pdet_run(pMotionPdetParam, pMotionLastData);

			if (pdet_cnt == 0) {
				kernel_fwrite("dmesg: motion_pdet_run first time! \n");
				time_pdet_end = get_cur_time_us();
				aw_logw("time of first motion_pdet_run: %lld.%lldms",  time_pdet_end/1000, time_pdet_end%1000);
				pdet_cnt++;
			}
		}
		else
		{
			AWVideoInput_ReleaseYuvFrame(channel, &mYuvFrame);
		}

		cnt--;
	}

	return 0;
}

#if ENABLE_GET_BIN_IMAGE_DATA
static int get_bin_image_data(int channel, VideoInputConfig* config)
{
	int ret = 0;
	FILE* file = fopen(OUT_PUT_FILE_BIN_IMAGE, "wb");
	if(file == NULL)
	{
		aw_logd("fopen failed");
		return -1;
	}

	int ctu_size = 32;
	int log2_ctu_size_sqrt = 5;
	//int w_in_4ctu_align = 0;
	int w_in_ctu = 0;
	int h_in_ctu = 0;

	//w_in_4ctu_align = (ALIGN_XXB(ctu_size*4, config->width)) >> log2_ctu_size_sqrt;
	h_in_ctu = (rt_ALIGN_XXB(ctu_size, config->height)) >> log2_ctu_size_sqrt;
	w_in_ctu = (rt_ALIGN_XXB(ctu_size, config->width)) >> log2_ctu_size_sqrt;

	unsigned int buf_size = rt_ALIGN_XXB(2, w_in_ctu * h_in_ctu) * 2;

	unsigned char* tmp_buf = malloc(buf_size);
	if(tmp_buf == NULL)
	{
		aw_logd("malloc failed\n");
		abort();
	}
	memset(tmp_buf, 0, buf_size);

	ret = AWVideoInput_GetBinImageData(channel, tmp_buf, buf_size);

	aw_logd("get_bin_image_data: buf_size = %d, ret = %d\n", buf_size, ret);

	//* analyze the bin image info
	int x = 0;
	int y = 0;
	unsigned char* data_buf = tmp_buf;
	int count = 0;
	for(y = 0; y < h_in_ctu; y++)
	{
		//* 1ctu(32x32) = 16x8x8 : 8x8 mb need 1 bit, every ctu need 2 bytes;
		for(x = 0; x < w_in_ctu; x++)
		{
			data_buf++;
			data_buf++;
			count += 2;
		}
	}
	aw_logd("get_bin_image_data: analyze count = %d\n", count);

	fwrite(tmp_buf, 1, buf_size, file);
	fclose(file);
	free(tmp_buf);

	return 0;
}
#endif

#if ENABLE_GET_MV_INFO_DATA
static int get_mv_info_data_h264(int channel, VideoInputConfig* config)
{
	int ret = 0;
	FILE* file = fopen(OUT_PUT_FILE_MV_INFO, "wb");
	if(file == NULL)
	{
		aw_logd("fopen failed");
		return -1;
	}

	unsigned char* tmp_buf = NULL;
	unsigned int mv_info_len = 0;

	int widthMb = (rt_ALIGN_XXB(16, config->width)) >> 4;
	int heightMb = (rt_ALIGN_XXB(16, config->height)) >> 4;
	int widthMb_align4 = rt_ALIGN_XXB(4, widthMb); //((widthMb + 3) & (~3));
	mv_info_len = widthMb_align4 * heightMb * 8;

	tmp_buf = malloc(mv_info_len);
	if(tmp_buf == NULL)
	{
		aw_logd("malloc failed\n");
		abort();
	}
	memset(tmp_buf, 0, mv_info_len);

	ret = AWVideoInput_GetMvInfoData(channel, tmp_buf, mv_info_len);

	aw_logd("get_mv_info_data_h264: mv_info_len = %d, ret = %d\n", mv_info_len, ret);

	//* analyze the mv_info
	long long *mv_info_parcel;
	int mvx, mvy, mb_type;
	int w, h, k;
	k = 0;

	for(h = 0; h < heightMb; h++)
	{
		for(w = 0; w < widthMb_align4; w++)
		{
			mv_info_parcel = (long long *)(tmp_buf) + k;
			k++;
			if(w < widthMb)// inside the picture
			{
				mb_type = (((*mv_info_parcel) >> 55) & 0x1); // intra: 1;	inter: 0
				mvx = ((*mv_info_parcel) >> 47) & (0x00ff);
				mvy = ((*mv_info_parcel) >> 40) & (0x007f);
				mvx = (mvx & 0x80) ? (mvx | (~0xff)) : mvx;
				mvy = (mvy & 0x40) ? (mvy | (~0x7f)) : mvy;
			}
		}
	}

	aw_logd("get_mv_info_data_h264: analyze mv info, k = %d\n", k);

	fwrite(tmp_buf, 1, mv_info_len, file);
	fclose(file);
	free(tmp_buf);

	return 0;
}


static int get_mv_info_data_h265(int channel, VideoInputConfig* config)
{
	int ret = 0;
	FILE* file = fopen(OUT_PUT_FILE_MV_INFO, "wb");
	if(file == NULL)
	{
		aw_logd("fopen failed");
		return -1;
	}

	unsigned char* tmp_buf = NULL;
	unsigned int mv_info_len = 0;

	int ctu_size = 32;
	int log2_ctu_size_sqrt = 5;
	int w_in_4ctu_align = 0;
	int h_in_ctu = 0;
	w_in_4ctu_align = (rt_ALIGN_XXB(ctu_size*4, config->width)) >> log2_ctu_size_sqrt;
	h_in_ctu = (rt_ALIGN_XXB(ctu_size, config->height)) >> log2_ctu_size_sqrt;

	unsigned int width_in_ctu_16align = rt_ALIGN_XXB(16, w_in_4ctu_align);
	mv_info_len = width_in_ctu_16align * h_in_ctu * 16;

	tmp_buf = malloc(mv_info_len);
	if(tmp_buf == NULL)
	{
		aw_logd("malloc failed\n");
		abort();
	}
	memset(tmp_buf, 0, mv_info_len);

	ret = AWVideoInput_GetMvInfoData(channel, tmp_buf, mv_info_len);

	aw_logd("get_mv_info_data_h265: mv_info_len = %d, ret = %d\n", mv_info_len, ret);

	//* analyze the mv_info
	int mvx, mvy, mb_type;
	int w, h, k, n;
	k = 0;
	unsigned int *mv_info_parcel;
	int ctu_width = width_in_ctu_16align;
	int ctu_height = h_in_ctu;

	for(h = 0; h < ctu_height; h++)
	{
		for(w = 0; w < ctu_width; w++)
		{
			for(n = 0; n < 4; n++) // 4 16x16 block in ctu
			{
				int curx = 32 * w + (n % 2) * 16;
				int cury = 32 * h + (n / 2) * 16;
				mv_info_parcel = (unsigned int *)tmp_buf + k;
				if(curx < config->width && cury < config->height) // inside the picture
				{
					mb_type = (((*mv_info_parcel) >> 19) & 0x1); // intra: 1;    inter: 0
					mvx = ((*mv_info_parcel) >> 0) & (0x00ff);
					mvy = ((*mv_info_parcel) >> 10) & (0x007f);
					mvx = (mvx & 0x80) ? (mvx | (~0xff)) : mvx;
					mvy = (mvy & 0x40) ? (mvy | (~0x7f)) : mvy;
				}
				k++;
			} // n
		} // w
	} // h

	aw_logd("get_mv_info_data_h265: analyze mv info, k = %d\n", k);

	fwrite(tmp_buf, 1, mv_info_len, file);
	fclose(file);
	free(tmp_buf);

	return 0;
}
#endif

static int reset_size(int channel_id, VideoInputOSD *pOverlayInfo)
{
	int loop_cnt = 1;
	int reset_w = 1920;
	int reset_h = 1080;

	aw_logd("start reset size");
	//usleep(1*1000*1000);

	while(loop_cnt > 0)
	{
		reset_w = 1280;
		reset_h = 720;

		AWVideoInput_Start(channel_id, 0);
		AWVideoInput_ResetSize(channel_id, reset_w, reset_h);

		aw_logd("reset size[%dx%d], loop_cnt = %d",reset_w, reset_h, loop_cnt);

		AWVideoInput_Start(channel_id, 1);

		usleep(2*1000*1000);

		#if ENABLE_OSD_FUNCTION
		AWVideoInput_SetOSD(channel_id, pOverlayInfo);
		#endif

		#if 1
		usleep(1*1000*1000);

		reset_w = 1920;
		reset_h = 1080;
		AWVideoInput_Start(channel_id, 0);
		AWVideoInput_ResetSize(channel_id, reset_w, reset_h);

		aw_logd("reset size[%dx%d], loop_cnt = %d",reset_w, reset_h, loop_cnt);

		AWVideoInput_Start(channel_id, 1);

		#if ENABLE_OSD_FUNCTION
		AWVideoInput_SetOSD(channel_id, pOverlayInfo);
		#endif

		usleep(1*1000*1000);
		#endif
		loop_cnt--;
	}

	return 0;
}

static void init_roi(VencROIConfig *sRoiConfig)
{
    sRoiConfig[0].bEnable = 1;
    sRoiConfig[0].index = 0;
    sRoiConfig[0].nQPoffset = -10;
    sRoiConfig[0].sRect.nLeft = 0;
    sRoiConfig[0].sRect.nTop = 0;
    sRoiConfig[0].sRect.nWidth = 150;
    sRoiConfig[0].sRect.nHeight = 500;

    sRoiConfig[1].bEnable = 1;
    sRoiConfig[1].index = 1;
    sRoiConfig[1].nQPoffset = -5;
    sRoiConfig[1].sRect.nLeft = 320;
    sRoiConfig[1].sRect.nTop = 180;
    sRoiConfig[1].sRect.nWidth = 320;
    sRoiConfig[1].sRect.nHeight = 180;

    sRoiConfig[2].bEnable = 1;
    sRoiConfig[2].index = 2;
    sRoiConfig[2].nQPoffset = -5;
    sRoiConfig[2].sRect.nLeft = 320;
    sRoiConfig[2].sRect.nTop = 180;
    sRoiConfig[2].sRect.nWidth = 320;
    sRoiConfig[2].sRect.nHeight = 180;

    sRoiConfig[3].bEnable = 1;
    sRoiConfig[3].index = 3;
    sRoiConfig[3].nQPoffset = -5;
    sRoiConfig[3].sRect.nLeft = 320;
    sRoiConfig[3].sRect.nTop = 180;
    sRoiConfig[3].sRect.nWidth = 320;
    sRoiConfig[3].sRect.nHeight = 180;
}

static void init_2d_param(s2DfilterParam *p2DfilterParam)
{
    //init 2dfilter(2dnr) is open
    p2DfilterParam->enable_2d_filter = 1;
    p2DfilterParam->filter_strength_y = 127;
    p2DfilterParam->filter_strength_uv = 128;
    p2DfilterParam->filter_th_y = 11;
    p2DfilterParam->filter_th_uv = 7;
	return ;
}

#if ENABLE_GET_MOTION_SEARCH_RESULT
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
#endif

static void init_wbyuv_param_info(sWbYuvParam *pWbYuvParam, WbYuvFuncInfo *pWbYuvFuncInfo)
{
	pWbYuvParam->bEnableWbYuv = 1;
	pWbYuvParam->nWbBufferNum = 2;
	pWbYuvParam->scalerRatio  = VENC_ISP_SCALER_0;
	pWbYuvParam->bEnableCrop  = 0;
	pWbYuvParam->sWbYuvcrop.nHeight  = 640;
	pWbYuvParam->sWbYuvcrop.nWidth  = 640;

	pWbYuvFuncInfo->enable_wbyuv = 1;
	pWbYuvFuncInfo->get_num = 5;
	return ;
}

static void setParamBeforeStart(const demo_video_param* pmparam, int channel_id)
{
	if (pmparam->rotate_angle != 0)
		AWVideoInput_SetRotate(channel_id, pmparam->rotate_angle);

	if (pmparam->enable_gray)
		AWVideoInput_SetChmoraGray(channel_id, pmparam->enable_gray);

	if (pmparam->enable_wbyuv) {
		WbYuvFuncInfo *pWbYuvFuncInfo = NULL;
		sWbYuvParam mWbYuvParam;

		pWbYuvFuncInfo = calloc(1, sizeof(WbYuvFuncInfo));
		memset(&mWbYuvParam, 0, sizeof(sWbYuvParam));

		init_wbyuv_param_info(&mWbYuvParam, pWbYuvFuncInfo);
		if (pmparam->c0_dst_w && pmparam->c0_dst_h)
			AWVideoInput_SetWbYuv(channel_id, pWbYuvFuncInfo, &mWbYuvParam, pmparam->c0_dst_w, pmparam->c0_dst_h);
		else
			AWVideoInput_SetWbYuv(channel_id, pWbYuvFuncInfo, &mWbYuvParam, pmparam->c0_src_w, pmparam->c0_src_h);
	}

	int nRegionLinkEn = 0, nRegionLinkTexDetectEn = 0, nRegionLinkMotionDetectEn = 0;
	sRegionLinkParam region_link_param;
	memset(&region_link_param, 0, sizeof(sRegionLinkParam));
	AWVideoInput_GetRegionLink(channel_id, &region_link_param);

	if (region_link_param.mStaticParam.region_link_en != nRegionLinkEn)
		region_link_param.mStaticParam.region_link_en = nRegionLinkEn;
	if (region_link_param.mStaticParam.tex_detect_en != nRegionLinkTexDetectEn)
		region_link_param.mStaticParam.tex_detect_en = nRegionLinkTexDetectEn;
	if (region_link_param.mStaticParam.motion_detect_en != nRegionLinkMotionDetectEn)
		region_link_param.mStaticParam.motion_detect_en = nRegionLinkMotionDetectEn;

	AWVideoInput_SetRegionLink(channel_id, &region_link_param);

	return ;
}

static int queue_outside_yuv(VideoInputConfig* pConfig, unsigned char* yuv_data, int size)
{
    unsigned char file_name[160] = {0};
	int cal_yuv_size = pConfig->width*pConfig->height*3/2;
	VideoYuvFrame mYuvFrame;
	int channel_id = pConfig->channelId;
	int ret = 0;

	KERNEL_VBV_BUFFER_INFO vbv_info;
	memset(&vbv_info, 0, sizeof(vbv_info));
	ret = AWVideoInput_GetVbvBufferInfo(channel_id, &vbv_info);
	if (ret)
	    aw_loge("fatal error! channel %d get vbv buffer info fail!", channel_id);
    void *vbv_buf = mmap(NULL, vbv_info.size, PROT_READ | PROT_WRITE, MAP_SHARED, vbv_info.share_fd, 0);
    if (MAP_FAILED == vbv_buf) {
       aw_loge("mmap vbv share fd %d fail!", vbv_info.share_fd);
       return -1;
    }

    sps_pps_data_info sps_pps;
    memset(&sps_pps, 0, sizeof(sps_pps));
    AWVideoInput_GetSpsPpsInfo(channel_id, &sps_pps);

	cal_yuv_size = rt_cal_input_buffer_size(pConfig->width, pConfig->height, pConfig->pixelformat, 0);
	if (size > cal_yuv_size) {
		aw_loge("size(%d) > cal_yuv_size(%d) is null", size, cal_yuv_size);
		return -1;
	}
	if (size != cal_yuv_size)
		aw_logw("take care, size(%d) cal_yuv_size(%d) is diff", size, cal_yuv_size);
	aw_logd("* size %d cal_yuv_size = %d, w&h = %d, %d", size, cal_yuv_size, pConfig->width, pConfig->height);

    sprintf(file_name, "%s%d_%d.h264", mparam.OutputFilePath, channel_id, save_file_cnt_1);
    aw_logd("save new file, cnt = %d, file_name = %s", stream_count_1, file_name);
    if(out_file_1) {
        fclose(out_file_1);
    }
    out_file_1 = fopen(file_name, "wb");

	while (1)
	{
		if(video_finish_flag == 1)
			break;

		memset(&mYuvFrame, 0, sizeof(VideoYuvFrame));
		ret = AWVideoInput_RequestEmptyYuvFrame(channel_id, &mYuvFrame);
		if(ret == 0)
		{
			if (yuv_data) {
				//aw_logw("memcpy yuv_data");
				memcpy(mYuvFrame.virAddr[0], yuv_data, size);
			}
			else {
				aw_loge("yuv_data is null");
				//memset(mYuvFrame.virAddr[0], 0x08, size);//only test
			}
			AWVideoInput_SubmitFilledYuvFrame(channel_id, &mYuvFrame, size);
		}
		else {
			usleep(50*1000);
            continue;
		}

        for (int i = 0; i < 5; i++) {
            AWVideoInput_StreamInfo stream_data;
            memset(&stream_data, 0, sizeof(stream_data));
            ret = AWVideoInput_GetStreamData(channel_id, &stream_data);
            if (ret == 0) {

                if (out_file_1) {
                    if (stream_data.keyframe_flag)
                        fwrite(sps_pps.buf, 1, sps_pps.size, out_file_1);
                    if (stream_data.size0)
                        fwrite(stream_data.data0, stream_data.size0, 1, out_file_1);
                    if (stream_data.size1)
                        fwrite(stream_data.data1, stream_data.size1, 1, out_file_1);
                    if (stream_data.size2)
                        fwrite(stream_data.data2, stream_data.size2, 1, out_file_1);
                }

                aw_logd("get stream data len [%d-%d-%d] vbv %p", stream_data.size0, stream_data.size1, stream_data.size2, vbv_buf);
                AWVideoInput_ReturnStreamData(channel_id, &stream_data);
                break;
            } else {
                usleep(50*1000);
            }
        }
	}
    if (out_file_1) {
        fclose(out_file_1);
        out_file_1 = NULL;
    }
    munmap(vbv_buf, vbv_info.share_fd);
	return 0;
}

static int encode_file_yuv_test(demo_video_param *mparam, int channel_id, VideoInputConfig* pConfig)
{
    int ret;
    unsigned char file_name[160] = {0};

    aw_logd("encode file yuv test input %s size %dx%d",
        mparam->InputFileName, pConfig->width, pConfig->height);

	KERNEL_VBV_BUFFER_INFO vbv_info;
	memset(&vbv_info, 0, sizeof(vbv_info));
	ret = AWVideoInput_GetVbvBufferInfo(channel_id, &vbv_info);
	if (ret)
	    aw_loge("fatal error! channel %d get vbv buffer info fail!", channel_id);
    void *vbv_buf = mmap(NULL, vbv_info.size, PROT_READ | PROT_WRITE, MAP_SHARED, vbv_info.share_fd, 0);
    if (MAP_FAILED == vbv_buf) {
       aw_loge("mmap vbv share fd %d fail!", vbv_info.share_fd);
       return -1;
    }

    sps_pps_data_info sps_pps;
    memset(&sps_pps, 0, sizeof(sps_pps));
    AWVideoInput_GetSpsPpsInfo(channel_id, &sps_pps);

    if (mparam->c0_encoder_format == RT_VENC_CODEC_H264) {
		sprintf(file_name, "%s%d_%d.h264", mparam->OutputFilePath, channel_id, save_file_cnt);
	} else if (mparam->c0_encoder_format == RT_VENC_CODEC_JPEG) {
		if (mparam->jpg_mode)
			sprintf(file_name, "%s%d_%d.mjpeg", mparam->OutputFilePath, channel_id, save_file_cnt);
		else
			sprintf(file_name, "%s%d_%d.jpg", mparam->OutputFilePath, channel_id, save_file_cnt);
	} else if (mparam->c0_encoder_format == RT_VENC_CODEC_H265)
		sprintf(file_name, "%s%d_%d.h265", mparam->OutputFilePath, channel_id, save_file_cnt);
	aw_logd("save new file, cnt = %d, file_name = %s", stream_count_0, file_name);
	out_file_0 = fopen(file_name, "wb");

    FILE * in_yuv_fp = fopen(mparam->InputFileName, "rb");
    aw_logd("fopen %s w&h = %d, %d", mparam->InputFileName, pConfig->width, pConfig->height);
    if(in_yuv_fp == NULL) {
        aw_loge("fopen failed: %s", mparam->InputFileName);
    } else {
        int yuv_size = pConfig->width*pConfig->height*3/2;
        VideoYuvFrame mYuvFrame;

        yuv_size = rt_cal_input_buffer_size(pConfig->width, pConfig->height, pConfig->pixelformat, 1);
        aw_logd("* yuv_size = %d, w&h = %d, %d", yuv_size, pConfig->width, pConfig->height);
        while (1) {
            if(stream_count_0 >= max_bitstream_count && !video_finish_flag) {
                video_finish_flag = 1;
                sem_post(&finish_sem);
                break;
            }

            memset(&mYuvFrame, 0, sizeof(VideoYuvFrame));
            ret = AWVideoInput_RequestEmptyYuvFrame(channel_id, &mYuvFrame);
            if (ret == 0) {
                ret = fread(mYuvFrame.virAddr[0], 1, yuv_size, in_yuv_fp);
                if (ret != yuv_size) {
                    fseek(in_yuv_fp, 0, SEEK_SET);
                    fread(mYuvFrame.virAddr[0], 1, yuv_size, in_yuv_fp);
                }
                AWVideoInput_SubmitFilledYuvFrame(channel_id, &mYuvFrame, yuv_size);

                for (int i = 0; i < 5; i++) {
                    AWVideoInput_StreamInfo stream_data;
                    memset(&stream_data, 0, sizeof(stream_data));
                    ret = AWVideoInput_GetStreamData(channel_id, &stream_data);
                    if (ret == 0) {

                        if (out_file_0) {
                            if (stream_data.keyframe_flag)
	                            fwrite(sps_pps.buf, 1, sps_pps.size, out_file_0);
                            if (stream_data.size0)
                                fwrite(stream_data.data0, stream_data.size0, 1, out_file_0);
                            if (stream_data.size1)
                                fwrite(stream_data.data1, stream_data.size1, 1, out_file_0);
                            if (stream_data.size2)
                                fwrite(stream_data.data2, stream_data.size2, 1, out_file_0);
                        }

                        aw_logv("get stream data len [%d-%d-%d] vbv %p", stream_data.size0, stream_data.size1, stream_data.size2, vbv_buf);
                        AWVideoInput_ReturnStreamData(channel_id, &stream_data);
                        stream_count_0++;
                        break;
                    } else {
                        usleep(50*1000);
                    }
                }
            } else {
                usleep(50*1000);
            }
        }
        fclose(in_yuv_fp);
    }
    if (out_file_0) {
        fclose(out_file_0);
        out_file_0 = NULL;
    }
    munmap(vbv_buf, vbv_info.share_fd);
    return 0;
}

static int setParam(demo_video_param* mparam, int channel_id, VideoInputConfig* pConfig)
{
	int ret = 0;
	if (mparam->enable_crop) {
		VencCropCfg rt_crop_info;
		rt_crop_info.bEnable = 1;
		rt_crop_info.Rect.nLeft = 80;
		rt_crop_info.Rect.nTop = 64;
		rt_crop_info.Rect.nWidth = 640;
		rt_crop_info.Rect.nHeight = 480;
		AWVideoInput_SetCrop(channel_id, &rt_crop_info);
		aw_logd("awChn[%d] set crop:%d-%d-%dx%d", channel_id, rt_crop_info.Rect.nLeft, rt_crop_info.Rect.nTop,
			rt_crop_info.Rect.nWidth, rt_crop_info.Rect.nHeight);
	#if TEST_CROP_FUNC
		usleep(1000*1000);
		rt_crop_info.bEnable = 1;
		rt_crop_info.Rect.nLeft = 80;
		rt_crop_info.Rect.nTop = 64;
		rt_crop_info.Rect.nWidth = 560;
		rt_crop_info.Rect.nHeight = 320;
		AWVideoInput_SetCrop(channel_id, &rt_crop_info);
		aw_logd("awChn[%d] set crop:%d-%d-%dx%d", channel_id, rt_crop_info.Rect.nLeft, rt_crop_info.Rect.nTop,
			rt_crop_info.Rect.nWidth, rt_crop_info.Rect.nHeight);
		usleep(1000*1000);
		rt_crop_info.bEnable = 1;
		rt_crop_info.Rect.nLeft = 80;
		rt_crop_info.Rect.nTop = 64;
		rt_crop_info.Rect.nWidth = 480;
		rt_crop_info.Rect.nHeight = 272;
		AWVideoInput_SetCrop(channel_id, &rt_crop_info);
		aw_logd("awChn[%d] set crop:%d-%d-%dx%d", channel_id, rt_crop_info.Rect.nLeft, rt_crop_info.Rect.nTop,
			rt_crop_info.Rect.nWidth, rt_crop_info.Rect.nHeight);
		usleep(1000*1000);
		rt_crop_info.bEnable = 0;
		AWVideoInput_SetCrop(channel_id, &rt_crop_info);
		aw_logd("awChn[%d] disable crop", channel_id);
	#endif
	}

	if (mparam->en_2d_nr) {
		s2DfilterParam m2DfilterParam;
		init_2d_param(&m2DfilterParam);
		AWVideoInput_Set2dNR(channel_id, &m2DfilterParam);
	}

	aw_logd("awChn[%d] 3dnr:%d", channel_id, mparam->en_3d_nr);
	AWVideoInput_Set3dNR(channel_id, mparam->en_3d_nr);

	if (mparam->enable_p_intra_refresh) {
		VencCyclicIntraRefresh sIntraRefresh;
		sIntraRefresh.bEnable = 1;
		sIntraRefresh.nBlockNumber = 10;
		AWVideoInput_SetPIntraRefresh(channel_id, &sIntraRefresh);
	}

#if ENABLE_GET_MOTION_SEARCH_RESULT
	if (mparam->enable_motion_search) {
		if (pConfig->encodeType == 0 || pConfig->encodeType == 2) {
			init_motion_search_param(&mparam->motion_search_param, mparam->enable_motion_search_use_default_cfg);
			AWVideoInput_SetMotionSearchParam(channel_id, &mparam->motion_search_param);
		}
	}
#endif
#if TESET_ROI_FUNC
	VencROIConfig   stRoiConfigs[MAX_ROI_AREA];
	init_roi(stRoiConfigs);
	AWVideoInput_SetRoi(channel_id, stRoiConfigs);
#endif
#if ENABLE_RESET_ENCODER_TYPE
	AWVideoInput_Start(0, 0);
	AWVideoInput_ResetEncoderType(0, 2);

	fclose(out_file_0);
	out_file_0 = fopen(OUT_PUT_FILE_3, "wb");
	aw_logd("reset encodertype -- reopen : %p, path = %s", out_file_0, OUT_PUT_FILE_3);

	AWVideoInput_Start(0, 1);
#endif

#if ENABLE_GET_BIN_IMAGE_DATA
	get_bin_image_data(channel_id, pConfig);
#endif

#if ENABLE_GET_MV_INFO_DATA
	if(pConfig->encodeType == 0)//* h264
		get_mv_info_data_h264(channel_id, pConfig);
	else if(pConfig->encodeType == 2)//* h265
		get_mv_info_data_h265(channel_id, pConfig);
#endif

#if ENABLE_SET_HFLIP
	usleep(1000*1000);
	aw_logd("set h flip, channelId = %d\n", channel_id);
	AWVideoInput_SetHFlip(channel_id, 1);
#endif

#if ENABLE_SET_VFLIP
	usleep(1000*1000);
	aw_logd("set v flip, channelId = %d\n", channel_id);
	AWVideoInput_SetVFlip(channel_id, 1);
#endif

#if ENABLE_SET_PLF
	AWVideoInput_SetPowerLineFreq(channel_id, RT_FREQUENCY_50HZ);
#endif

#if ENABLE_DYNAMIC_SET_QP_AND_BITRATE_AND_FPS
	VencQPRange mqp_range;
	mqp_range.nMinqp = 35;
	mqp_range.nMaxqp = 51;
	mqp_range.nMinPqp = 35;
	mqp_range.nMaxPqp = 51;
	mqp_range.nQpInit = 35;
	mqp_range.bEnMbQpLimit = 0;

	AWVideoInput_SetQpRange(channel_id, &mqp_range);
	AWVideoInput_SetBitrate(channel_id, 1536*1024);
	AWVideoInput_SetFps(channel_id, 13);

	memset(&mqp_range, 0, sizeof(VencQPRange));
	AWVideoInput_GetQpRange(channel_id, &mqp_range);
	int bitrate = AWVideoInput_GetBitrate(channel_id);
	int fps = AWVideoInput_GetFps(channel_id);
	aw_logd("get info: i_min&max_qp = %d, %d, p_min&max_qp = %d, %d, bitrate = %d, fps = %d",
		mqp_range.nMinqp, mqp_range.nMaxqp, mqp_range.nMinPqp, mqp_range.nMaxPqp,
		bitrate, fps);

	usleep(3*1000*1000);
	AWVideoInput_SetFps(channel_id, 15);
#endif


#if ENABLE_OSD_FUNCTION
    VideoInputOSD OverlayInfo;
	int index = 0;
    memset(&OverlayInfo, 0, sizeof(VideoInputOSD));

	OverlayInfo.osd_num = 3;

	OverlayInfo.item_info[index].osd_type = NORMAL_OVERLAY;
	OverlayInfo.item_info[index].start_x = 16;
	OverlayInfo.item_info[index].start_y = 752;
	OverlayInfo.item_info[index].widht  = 464;
	OverlayInfo.item_info[index].height = 32;
	ret = init_overlay_info(&OverlayInfo, index);

	index = 1;
	OverlayInfo.item_info[index].osd_type = LUMA_REVERSE_OVERLAY;
	OverlayInfo.item_info[index].start_x = 480;
	OverlayInfo.item_info[index].start_y = 784;
	OverlayInfo.item_info[index].widht  = 464;
	OverlayInfo.item_info[index].height = 32;
	OverlayInfo.invert_mode = 3;
	OverlayInfo.invert_threshold = 90;
	ret = init_overlay_info(&OverlayInfo, index);

	index = 2;
	OverlayInfo.item_info[index].osd_type = COVER_OVERLAY;
	OverlayInfo.item_info[index].start_x = 800;
	OverlayInfo.item_info[index].start_y = 512;
	OverlayInfo.item_info[index].widht  = 464;
	OverlayInfo.item_info[index].height = 32;
	OverlayInfo.item_info[index].cover_yuv.cover_y = 0;
	OverlayInfo.item_info[index].cover_yuv.cover_u = 0;
	OverlayInfo.item_info[index].cover_yuv.cover_v = 0x64;
	ret |= init_overlay_info(&OverlayInfo, index);

	if(ret == 0)
		AWVideoInput_SetOSD(channel_id, &OverlayInfo);

	usleep(2*1000*1000);
	//AWVideoInput_SetOSD(channel_id, &OverlayInfo);

	#if 0
	unsigned int g2d_data_size = 464*32*4;
	unsigned char* g2d_data = malloc(g2d_data_size);
	AWVideoInput_GetG2DData(channelId_0, g2d_data);

	FILE *g2d_file = NULL;
	g2d_file = fopen("/tmp/g2d.dat", "wb");
	fwrite(g2d_data, 1, g2d_data_size, g2d_file);
	usleep(200*1000);
	fclose(g2d_file);
	#endif

#endif


#if ENABLE_RESET_SIZE
	reset_size(channel_id, &OverlayInfo);
#endif

    if(mparam->encode_local_yuv)
    {
        encode_file_yuv_test(mparam, channel_id, pConfig);
    }

#if ENABLE_SET_VBR_PARAM
	VencVbrParam mVbrParam;
	memset(&mVbrParam, 0, sizeof(VencVbrParam));
	mVbrParam.uMaxBitRate = 2048*1024;
	mVbrParam.nMovingTh = 20;
	mVbrParam.nQuality = 10;
	mVbrParam.nIFrmBitsCoef = 10;
	mVbrParam.nPFrmBitsCoef = 10;

	AWVideoInput_SetVbrParam(channel_id, &mVbrParam);

	memset(&mVbrParam, 0, sizeof(VencVbrParam));

	AWVideoInput_GetVbrParam(channel_id, &mVbrParam);
	aw_logd("get vbr param: MaxBitRate = %d, MovingTh = %d, quality = %d, I&PFrmBitsCoef = %d, %d",
		mVbrParam.uMaxBitRate, mVbrParam.nMovingTh,
		mVbrParam.nQuality, mVbrParam.nIFrmBitsCoef, mVbrParam.nPFrmBitsCoef);
#endif

#if ENABLE_GET_SUM_MAD
	usleep(2*1000*1000);
	int sum_mad = AWVideoInput_GetSumMad(channel_id);
	aw_logd("sum_mad = %d",sum_mad);
#endif

#if ENABLE_GET_LV_SET_IR
	ret = AWVideoInput_GetLuminance(channel_id);
	aw_logd("the lv is : %d\n", ret);
	RTIrParam mIrParam;
	memset(&mIrParam, 0, sizeof(RTIrParam));
	mIrParam.grey = 1;
	mIrParam.ir_on = 1;
	mIrParam.ir_flash_on = 0;

	AWVideoInput_SetIrParam(channel_id, &mIrParam);
#endif

#if ENABLE_SET_SUPER_FRAME_PARAM
	VencSuperFrameConfig mSuperConfig;

	memset(&mSuperConfig, 0, sizeof(VencSuperFrameConfig));
	mSuperConfig.eSuperFrameMode = VENC_SUPERFRAME_NONE;
	mSuperConfig.nMaxRencodeTimes = 0;
	mSuperConfig.nMaxIFrameBits  = 200*1024*8; //* 200 KB
	mSuperConfig.nMaxPFrameBits  = mSuperConfig.nMaxIFrameBits / 3;
	mSuperConfig.nMaxP2IFrameBitsRatio = 0.33;

	AWVideoInput_SetSuperFrameParam(channel_id, &mSuperConfig);

#endif

	return 0;
}

static void* catch_jpeg_thread(void* param)
{

#if ENABLE_CATCH_JPEG
	catch_jpeg_config jpg_config = *((catch_jpeg_config *)param);

	catch_jpeg(&jpg_config, 5, OUT_PUT_FILE_JPEG);
#endif

	return 0;
}

static void exit_demo()
{
	int i = 0;
	AWVideoInput_DeInit();
	aw_logd("exit: deInit end\n");

	sem_destroy(&finish_sem);

	for(i = 0; i < MAX_BITMAP_NUM; i++)
	{
		if(bit_map_info[i].argb_addr)
		{
			free(bit_map_info[i].argb_addr);
			bit_map_info[i].argb_addr = NULL;
		}
	}

	if(out_file_0)
	{
		fclose(out_file_0);
		out_file_0 = NULL;
	}

	if(out_file_1)
	{
		fclose(out_file_1);
		out_file_1 = NULL;
	}

	aw_logw("aw_demo, finish!\n");
	return ;
}

static void init_color_space(VencH264VideoSignal *pvenc_video_signal, int eColorSpace)
{
	pvenc_video_signal->video_format = DEFAULT;
	switch(eColorSpace)
	{
		case V4L2_COLORSPACE_JPEG:
		{
			pvenc_video_signal->full_range_flag = 1;
			pvenc_video_signal->src_colour_primaries = VENC_YCC;
			pvenc_video_signal->dst_colour_primaries = VENC_YCC;
			break;
		}
		case V4L2_COLORSPACE_REC709:
		{
			pvenc_video_signal->full_range_flag = 1;
			pvenc_video_signal->src_colour_primaries = VENC_BT709;
			pvenc_video_signal->dst_colour_primaries = VENC_BT709;
			break;
		}
		case V4L2_COLORSPACE_REC709_PART_RANGE:
		{
			pvenc_video_signal->full_range_flag = 0;
			pvenc_video_signal->src_colour_primaries = VENC_BT709;
			pvenc_video_signal->dst_colour_primaries = VENC_BT709;
			break;
		}
		default:
		{
			pvenc_video_signal->full_range_flag = 1;
			pvenc_video_signal->src_colour_primaries = VENC_BT709;
			pvenc_video_signal->dst_colour_primaries = VENC_BT709;
			break;
		}
	}
}

void handler(int sig)
{
    aw_logw("rev sig=%d\n", sig);
	if (SIGSEGV == sig) {
		exit_demo();
		_exit(1);
	}
}

static void signal_handlers(int sig, siginfo_t *info, void *context)
{
	const char *signal_name = "Unknown signal";
	switch(sig)
	{
	case SIGINT:	signal_name = "SIGINT (Ctrl+C)"; break;
	case SIGILL:	signal_name = "SIGILL"; break;
	case SIGABRT:	signal_name = "SIGABRT"; break;
	case SIGBUS:	signal_name = "SIGBUS"; break;
	case SIGFPE:	signal_name = "SIGFPE"; break;
	case SIGSEGV:	signal_name = "SIGSEGV"; break;
	case SIGTERM:	signal_name = "SIGTERM"; break;
	}
	aw_logd("Received signal: %s (%d)", signal_name, sig);
	aw_logd("From process: %d (User: %d)", info->si_pid, info->si_uid);
	aw_logd("signo:%d, errno:%d, code:%d", info->si_signo, info->si_errno, info->si_code);

	aw_logd("2. Signal source:");
	switch(info->si_code)
	{
	case SI_USER:	aw_logd("   Source: sent by kill()"); break;
	case SI_KERNEL: aw_logd("   Source: sent by kernel"); break;
	case SI_QUEUE:	aw_logd("   Source: sent by sigqueue()"); break;
	case SI_TIMER:	aw_logd("   Source: timer expiration"); break;
	case SI_ASYNCIO:aw_logd("   Source: asynchronous I/O completion"); break;
	case SI_MESGQ:	aw_logd("   Source: message queue"); break;
	default:		aw_logd("   Source code: %d", info->si_code);
	}

	if (SIGINT == sig)
	{
		sem_post(&finish_sem);
	}
}

// Initialize signal handlers
static int init_signal_handlers(void)
{
	struct sigaction sa;
	//{SIGINT, SIGILL, SIGABRT, SIGBUS, SIGFPE, SIGSEGV, SIGTERM};
	int signals[] = {SIGINT};
	int num_signals = sizeof(signals) / sizeof(signals[0]);

	memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = signal_handlers;
	sa.sa_flags = SA_SIGINFO | SA_RESTART;	// Restart interrupted system calls

	// Set signal mask: block other signals while handling one signal
	sigemptyset(&sa.sa_mask);
	for (int i = 0; i < num_signals; i++)
	{
		sigaddset(&sa.sa_mask, signals[i]);
	}

	// Register all signals
	for (int i = 0; i < num_signals; i++)
	{
		if (sigaction(signals[i], &sa, NULL) == -1)
		{
			aw_loge("Failed to register signal %d: %s", signals[i], strerror(errno));
			return -1;
		}
	}

	aw_logd("Signal handlers initialized successfully");
	return 0;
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
	kernel_fwrite("dmesg: demo_video_in test start!\n");
	demo_SetLogLevel(AW_LOG_LEVEL_WARN);
	AWVideoInput_SetLogLevel(AWRT_LOG_LEVEL_WARN);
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
	aw_logw("aw_demo start, OUT_PUT_FILE_PREFIX = %s time: %lld clock_gettime: %lld", OUT_PUT_FILE_PREFIX, get_timeofday(), get_cur_time_us());
#if 0
	int tmp_size = 10*1024*1024;
	unsigned char* tmp_buf = malloc(tmp_size);
	memset(tmp_buf, 0xf, tmp_size);
#endif

	pthread_t		   thread = 0;
	int i = 0;
	int ret = 0;
	int channelId_0 = MAIN_CHANNEL_CHANNEL_ID;
	int channelId_1 = 4;
	int channelId_2 = 4;
	VideoInputConfig config_1;
	memset(&config_1, 0, sizeof(VideoInputConfig));

	thread_exit_flag = 0;

	stream_count_1 = 0;
	stream_count_0 = 0;
	video_finish_flag = 0;
	save_file_cnt = 0;
	need_save_new_file = 0;
	save_file_cnt_1 = 0;
	need_save_new_file_1 = 0;

	SampleDewbInfo mDewbInfo;
	memset(&mDewbInfo, 0, sizeof(SampleDewbInfo));
	SamplePdetInfo mPdetInfo;
	memset(&mPdetInfo, 0, sizeof(SamplePdetInfo));

	MotionPdetParam *pMotionPdetParam = (MotionPdetParam *)malloc(sizeof(MotionPdetParam));
	if (!pMotionPdetParam)
	{
		aw_loge("malloc pMotionPdetParam fail\n");
		return -1;
	}

	memset(&mparam, 0, sizeof(demo_video_param));
	memset(bit_map_info, 0, MAX_BITMAP_NUM*sizeof(BitMapInfoS));
	mparam.c0_encoder_format = -1;
	mparam.c1_encoder_format = -1;
	mparam.pixelformat = RT_PIXEL_NUM;
	mparam.pixelformat_1 = RT_PIXEL_NUM;
	mparam.pixelformat_2 = RT_PIXEL_NUM;
	mparam.use_vipp_num = 0;
	mparam.use_vipp_num_1 = 4;
	mparam.use_vipp_num_2 = 4;
	mparam.jpg_width = JPEG_WIDTH;
	mparam.jpg_heigh = JPEG_HEIGHT;

	mparam.share_buf_num = 2;
	mparam.share_buf_num_1 = 2;
	mparam.enable_sharp = 0;
	mparam.enable_tdm_raw = MAIN_CHANNEL_TDM_RAW_ENABLE;
	mparam.tdm_rxbuf_cnt = MAIN_CHANNEL_TDM_RXBUF_CNT;
	strcpy(mparam.OutputFilePath, OUT_PUT_FILE_PREFIX);
	mparam.src_fps = MAIN_CHANNEL_FPS;
	mparam.product_mode = MAIN_CHANNEL_PRODUCT_MODE;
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
		//return 0;
	}

	check_param(&mparam);

	aw_logd("*demo param: c0: w&h = %d, %d; encode_format = %d, bitrate = %d",
			mparam.c0_src_w, mparam.c0_src_h, mparam.c0_encoder_format, mparam.c0_bitrate);
	aw_logd("*demo param: c1: w&h = %d, %d; encode_format = %d, bitrate = %d",
			mparam.c1_src_w, mparam.c1_src_h, mparam.c1_encoder_format, mparam.c1_bitrate);

	time_start = get_cur_time_us();

	if(mparam.encoder_num > 0)
		max_bitstream_count = mparam.encoder_num;
	else
		max_bitstream_count = SAVE_BITSTREAM_COUNT;
	channelId_0 = mparam.use_vipp_num;
	channelId_1 = mparam.use_vipp_num_1;
	channelId_2 = mparam.use_vipp_num_2;
	VideoInputConfig config_0;
	memset(&config_0, 0, sizeof(VideoInputConfig));
	config_0.channelId = channelId_0;
	config_0.fps     = mparam.src_fps;
	config_0.dst_fps = mparam.dst_fps;
	config_0.gop     = MAIN_CHANNEL_GOP;
	config_0.product_mode = mparam.product_mode;
	config_0.mRcMode = MAIN_CHANNEL_RC_MODE;
	if (config_0.mRcMode == AW_VBR) {
		config_0.vbr_param.uMaxBitRate = mparam.c0_bitrate;
		config_0.vbr_param.nMovingTh = 20;
		config_0.vbr_param.nQuality = 10;
		config_0.vbr_param.nIFrmBitsCoef = 10;
		config_0.vbr_param.nPFrmBitsCoef = 10;
		config_0.vbr_opt_enable = 1;
	}
#if ENABLE_GET_MOTION_SEARCH_RESULT
    if (!(config_0.mRcMode == AW_VBR ||
        PRODUCT_STATIC_IPC == config_0.product_mode ||
        PRODUCT_MOVING_IPC == config_0.product_mode ||
        PRODUCT_DOORBELL == config_0.product_mode))
    {
        aw_logw("channel %d MOTION SEARCH only for VBR mode or IPC or DOORBELL, vbr=%d, product_mode=%d",
            channelId_0, config_0.mRcMode, config_0.product_mode);
    }
#endif
	config_0.qp_range.nMinqp = MAIN_CHANNEL_I_MIN_QP;
	config_0.qp_range.nMaxqp = MAIN_CHANNEL_I_MAX_QP;
	config_0.qp_range.nMinPqp = MAIN_CHANNEL_P_MIN_QP;
	config_0.qp_range.nMaxPqp = MAIN_CHANNEL_P_MAX_QP;
	config_0.qp_range.nQpInit = MAIN_CHANNEL_INIT_QP;
	config_0.profile = VENC_H264ProfileMain;
	config_0.level   = VENC_H264Level51;
    config_0.pixelformat = mparam.pixelformat;
    config_0.enable_sharp = mparam.enable_sharp;
	config_0.vin_buf_num = mparam.vin_buf_num;
	config_0.bonline_channel = mparam.bonline_channel;
	config_0.share_buf_num = mparam.share_buf_num;
	config_0.en_16_align_fill_data = 0;
	config_0.breduce_refrecmem = MAIN_CHANNEL_REDUCE_REFREC_MEM;
	config_0.enable_tdm_raw = mparam.enable_tdm_raw;
	config_0.tdm_rxbuf_cnt = mparam.tdm_rxbuf_cnt;
	aw_logd("ch%d enable_tdm_raw:%d, tdm_rxbuf_cnt:%d", config_0.channelId,
		config_0.enable_tdm_raw, config_0.tdm_rxbuf_cnt);
	init_color_space(&config_0.venc_video_signal, mparam.color_space);

	if (mparam.tdm_spdn_en) {
		aw_logd("ch%d enable_tdm_spdn_en, tdm_spdn_vaild_num:%d, tdm_spdn_invaild_num:%d", config_0.channelId,
				mparam.tdm_spdn_vaild_num,  mparam.tdm_spdn_invaild_num);
		config_0.tdm_spdn_cfg.tdm_speed_down_en = 1;
		config_0.tdm_spdn_cfg.tdm_tx_valid_num = mparam.tdm_spdn_vaild_num;
		config_0.tdm_spdn_cfg.tdm_tx_invalid_num = mparam.tdm_spdn_invaild_num;
	}

	if(mparam.encode_local_yuv)
	{
		config_0.qp_range.nMinqp = 20;
		config_0.qp_range.nMaxqp = 45;
		config_0.qp_range.nMinPqp = 20;
		config_0.qp_range.nMaxPqp = 45;
		config_0.qp_range.nQpInit = 20;
		config_0.output_mode = OUTPUT_MODE_ENCODE_FILE_YUV;

		mparam.en_second_channel = 0;
		mparam.en_third_channel = 0;
	}
	else
	{
		config_0.output_mode = OUTPUT_MODE_STREAM;
	}
	config_0.width      = mparam.c0_src_w;
	config_0.height     = mparam.c0_src_h;
	config_0.dst_width      = mparam.c0_dst_w;
	config_0.dst_height     = mparam.c0_dst_h;
	config_0.bitrate    = mparam.c0_bitrate;
	config_0.encodeType = mparam.c0_encoder_format;
	config_0.drop_frame_num = 0;
	config_0.enable_wdr = 0;
	config_0.dma_merge_mode = mparam.dma_merge_mode;
	aw_logd("mparam.dma_merge_mode = %d\n", mparam.dma_merge_mode);
	if (config_0.bonline_channel && (config_0.dma_merge_mode >= DMA_STITCH_2IN1_LINNER)) {
		config_0.bEnableMultiOnlineSensor = 1;
		config_0.bEnableImageStitching = 1;
	}
	/* Only RTVI_DMA_STITCH_VERTICAL support insert dma overlay */
	if (config_0.dma_merge_mode == DMA_STITCH_VERTICAL) {
		if (mparam.dma_overlay_enable) {
			config_0.dma_overlay_ctx.dma_overlay_en = 1;
			if (mparam.dma_overlay_width == 0 || mparam.dma_overlay_height == 0) {
				aw_logd("mparam.dma_overlay: (%d, %d), set default 1920*336!\n", mparam.dma_overlay_width, mparam.dma_overlay_height);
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
		aw_logd("channelId:%d, SensorA: %dx%d, SensorB: %dx%d\n", config_0.channelId, config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.width,
			config_0.dma_merge_scaler_cfg.sensorA_scaler_cfg.height, config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.width,
			config_0.dma_merge_scaler_cfg.sensorB_scaler_cfg.height);
	}

#if ENABLE_TEST_SET_CAMERA_MOVE_STATUS
	config_0.enable_isp2ve_linkage = 1;
	config_0.enable_ve2isp_linkage = 1;
#else
	config_0.enable_isp2ve_linkage = 1;
	config_0.enable_ve2isp_linkage = 1;
#endif
	if (config_0.encodeType == 1) {//jpg encode
		config_0.jpg_quality = 80;
		if (mparam.encoder_num > 1) {//mjpg
			config_0.jpg_mode = mparam.jpg_mode = 1;
			config_0.bitrate = 12*1024*1024;
			config_0.bit_rate_range.bitRateMin = 10*1024*1024;
			config_0.bit_rate_range.bitRateMax = 14*1024*1024;
		}
	}
#if ENABLE_GET_BIN_IMAGE_DATA
	config_0.enable_bin_image = 1;
	config_0.bin_image_moving_th = 20;
#endif

#if ENABLE_GET_MV_INFO_DATA
	config_0.enable_mv_info = 1;
#endif

	time_end = get_cur_time_us();
	//aw_logd("init start, time = %lld, max_count = %d\n",time_end - time_start, max_bitstream_count);
	/*
	struct sigaction act;
	act.sa_handler = handler;
	sigemptyset(&act.sa_mask);
	act.sa_flags = 0;

	if (sigaction(SIGTERM, &act, NULL) < 0)
		aw_loge("install signal error\n");
	if (sigaction(SIGINT, &act, NULL) < 0)
		aw_loge("install signal error\n");
	if (sigaction(SIGABRT, &act, NULL) < 0)
		aw_loge("install signal error\n");
	if (sigaction(SIGSEGV, &act, NULL) < 0)
		aw_loge("install signal error\n");
	*/
	init_signal_handlers();

	AWVideoInput_Init();
	sem_init(&finish_sem, 0, 0);
	int64_t time_end1 = get_cur_time_us();
	aw_logd("time of aw_init:  %lld\n",time_end1 - time_end);

	if(AWVideoInput_Configure(channelId_0, &config_0))
	{
		aw_loge("config err, exit!");
		goto _exit;
	}
	setParamBeforeStart(&mparam, channelId_0);
	int64_t time_end2 = get_cur_time_us();
	aw_logd("time of aw_config: = %lld\n",time_end2 - time_end1);

   	AWVideoInput_CallBack(channelId_0, video_stream_cb, 1);
	AWVideoInput_SetChannelCallback(channelId_0, ChnCbImpl_AWVideoInputCallback, NULL);
	AWVideoInput_SetChannelThreadExitCb(channelId_0, channel_thread_exit);
   	int64_t time_end3 = get_cur_time_us();
   	//aw_logd("callback end, time = %lld\n",time_end3 - time_end2);
	ret = AWVideoInput_Start(channelId_0, 1);
	if (ret != 0)
	{
		aw_loge("fatal error! awChn[%d] start fail:%d", channelId_0, ret);
		while (1)
		{
			if (AWVideoInput_Get_channel_state(channelId_0) != VIDEO_INPUT_STATE_EXCUTING)
			{
				usleep(200*1000);
				aw_logw("awChn[%d] wait start continue", channelId_0);
				continue;
			}
			else
			{
				aw_logw("awChn[%d] wait start success", channelId_0);
				break;
			}
		}
	}

	int bSetupRecorder = AWVideoInput_GetSetupRecorderInKernelConfig();
	if (1 == bSetupRecorder)
	{
		PresetRtMediaChnConfig stPresetConfig;
		AWVideoInput_GetPresetConfig(channelId_0, &stPresetConfig);
		aw_logd("rt_media_chn[%d] presetConfig_valid:%d, catchjpg_en %d-%dx%d-%d", channelId_0, stPresetConfig.b_get_from_dts,
			stPresetConfig.catchjpg_en, stPresetConfig.jpg_w, stPresetConfig.jpg_h, stPresetConfig.jpg_qp);
		if (stPresetConfig.b_get_from_dts && stPresetConfig.catchjpg_en)
		{
			catch_jpeg_config jpg_config;
			memset(&jpg_config, 0, sizeof(jpg_config));
			jpg_config.channel_id = channelId_0;
			jpg_config.width = stPresetConfig.jpg_w;
			jpg_config.height = stPresetConfig.jpg_h;
			if (stPresetConfig.jpg_w > 0 && stPresetConfig.jpg_h > 0)
			{
				jpg_config.width = stPresetConfig.jpg_w;
				jpg_config.height = stPresetConfig.jpg_h;
			}
			else
			{
				aw_logw("rt_media_chn[%d] jpg w[%d]/h[%d] err, set as res_size[%dx%d]", channelId_0, stPresetConfig.jpg_w,
					stPresetConfig.jpg_h, stPresetConfig.res_w, stPresetConfig.res_h);
				jpg_config.width = stPresetConfig.res_w;
				jpg_config.height = stPresetConfig.res_h;
			}
			jpg_config.qp = stPresetConfig.jpg_qp;
			catch_jpeg(&jpg_config, 1, OUT_PUT_FILE_JPEG);
		}
	}

	int64_t time_end4 = get_cur_time_us();
	aw_logd("time of aw_start: = %lld, total_time = %lld\n",
	         time_end4 - time_end3,
	         time_end4 - time_start);

	time_aw_start = time_end4;

	VideoChannelInfo mChannelInfo;
	memset(&mChannelInfo, 0, sizeof(VideoChannelInfo));

	AWVideoInput_GetChannelInfo(channelId_0, &mChannelInfo);
	aw_logd("state = %d, w&h = %d,%d, bitrate = %d bps, fps = %d, i_qp = %d~%d, p_qp = %d~%d",
			mChannelInfo.state,
			mChannelInfo.mConfig.width, mChannelInfo.mConfig.height,
			mChannelInfo.mConfig.bitrate, mChannelInfo.mConfig.fps,
			mChannelInfo.mConfig.qp_range.nMinqp, mChannelInfo.mConfig.qp_range.nMaxqp,
			mChannelInfo.mConfig.qp_range.nMinPqp, mChannelInfo.mConfig.qp_range.nMaxPqp);

	if (mparam.en_second_channel) {
		config_1.channelId = channelId_1;
		config_1.fps     = 15;
		config_1.gop     = 30;
		config_1.product_mode = 0;
		config_1.mRcMode     = 0;
		if (config_1.mRcMode == AW_VBR) {
			config_1.vbr_param.uMaxBitRate = mparam.c1_bitrate;
			config_1.vbr_param.nMovingTh = 20;
			config_1.vbr_param.nQuality = 10;
			config_1.vbr_param.nIFrmBitsCoef = 10;
			config_1.vbr_param.nPFrmBitsCoef = 10;
			config_1.vbr_opt_enable = 1;
		}
		config_1.qp_range.nMinqp = 25;
		config_1.qp_range.nMaxqp = 45;
		config_1.qp_range.nMinPqp = 25;
		config_1.qp_range.nMaxPqp = 45;
		config_1.qp_range.nQpInit = 35;
		config_1.profile = VENC_H264ProfileMain;
		config_1.level   = VENC_H264Level51;
	#if TEST_OUTSIDE_YUV
		config_1.output_mode = OUTPUT_MODE_ENCODE_OUTSIDE_YUV;
	#else
		config_1.output_mode = OUTPUT_MODE_STREAM;
	#endif
		config_1.width      = mparam.c1_src_w;
		config_1.height     = mparam.c1_src_h;
		config_1.bitrate    = mparam.c1_bitrate;
		config_1.encodeType = mparam.c1_encoder_format;
		config_1.pixelformat = mparam.pixelformat_1;
		config_1.enable_sharp = 1;
		config_1.bonline_channel = mparam.bonline_channel_1;
		config_1.share_buf_num = mparam.share_buf_num_1;
		config_1.vin_buf_num = mparam.vin_buf_num;//for example, not set, kernel will set to 3
		config_1.breduce_refrecmem = 1;
#if ENABLE_TEST_SET_CAMERA_MOVE_STATUS
		config_1.enable_isp2ve_linkage = 1;
		config_1.enable_ve2isp_linkage = 0; //only main channel need enable ve2isp
#else
		config_1.enable_isp2ve_linkage = 1;
		config_1.enable_ve2isp_linkage = 0;
#endif
		// if (mparam.c0_src_w)
		// 	config_1.ve_encpp_sharp_atten_coef_per = 100 * mparam.c1_src_w / mparam.c0_src_w;
		// else
		// 	config_1.ve_encpp_sharp_atten_coef_per = 100;

		config_1.dma_merge_mode = mparam.dma_merge_mode_1;
		aw_logd("config_1.dma_merge_mode = %d\n", config_1.dma_merge_mode);
		if (config_1.bonline_channel && (config_1.dma_merge_mode >= DMA_STITCH_HORIZONTAL)) {
			config_1.bEnableMultiOnlineSensor = 1;
			config_1.bEnableImageStitching = 1;
		}
		config_1.dma_merge_scaler_cfg.scaler_en = mparam.scaler_en_1;
		config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.width = mparam.dma_merge_scaler_sensorA_width_1;
		config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.height = mparam.dma_merge_scaler_sensorA_height_1;
		config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.width = mparam.dma_merge_scaler_sensorB_width_1;
		config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.height = mparam.dma_merge_scaler_sensorB_height_1;
		aw_logd("channelId:%d, SensorA: %dx%d, SensorB: %dx%d\n", config_1.channelId, config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.width,
			config_1.dma_merge_scaler_cfg.sensorA_scaler_cfg.height, config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.width,
			config_1.dma_merge_scaler_cfg.sensorB_scaler_cfg.height);

		init_color_space(&config_1.venc_video_signal, mparam.color_space);
		AWVideoInput_Configure(channelId_1, &config_1);
		AWVideoInput_CallBack(channelId_1, video_stream_cb_1, 1);
		AWVideoInput_Start(channelId_1, 1);
	}

	VideoInputConfig config_2;
	memset(&config_2, 0, sizeof(VideoInputConfig));

	if (mparam.enable_pdet || mparam.en_third_channel) {
		config_2.channelId = channelId_2;
		config_2.encodeType = 0;
		config_2.width = JPEG_WIDTH;
		config_2.height = JPEG_HEIGHT;
		config_2.fps   = 15;
		config_2.bitrate = 0;
		config_2.gop = 0;
		config_2.mRcMode = 0;
		config_2.output_mode = OUTPUT_MODE_YUV;
		config_2.pixelformat = mparam.pixelformat_2;
		config_2.enable_sharp = 0;
		aw_logd("ch%d, %dx%d\n", channelId_2, config_2.width, config_2.height);

		init_color_space(&config_2.venc_video_signal, mparam.color_space);

		AWVideoInput_Configure(channelId_2, &config_2);

		AWVideoInput_Start(channelId_2, 1);
	}

	if (mparam.enable_pdet) {
		mDewbInfo.mInputInfo.mWidth = config_2.width;
		mDewbInfo.mInputInfo.mHeight = config_2.height;
		mDewbInfo.mOutputInfo.mWidth = PDET_INPUT_W;
		mDewbInfo.mOutputInfo.mHeight = PDET_INPUT_H;

		mPdetInfo.pdet_conf_thres = 0.3;
		mPdetInfo.pdet_input_w = PDET_INPUT_W;
		mPdetInfo.pdet_input_h = PDET_INPUT_H;
		mPdetInfo.pdet_input_c = PDET_INPUT_C;

		MotionDetectContext *pMotionDetectContext = &pMotionPdetParam->mMotionDetectContext;

		pMotionPdetParam->pDewbInfo = &mDewbInfo;
		pMotionPdetParam->pPdetInfo = &mPdetInfo;

		pMotionDetectContext->mMdStaCfg.nPicWidth = rt_ALIGN_XXB(16, config_2.width);
		pMotionDetectContext->mMdStaCfg.nPicStride = rt_ALIGN_XXB(16, config_2.width);
		pMotionDetectContext->mMdStaCfg.nPicHeight = rt_ALIGN_XXB(16, config_2.height);
		pMotionDetectContext->mMdDynCfg.nHorRegionNum = pMotionDetectContext->mMdStaCfg.nPicWidth / 16;
		pMotionDetectContext->mMdDynCfg.nVerRegionNum = pMotionDetectContext->mMdStaCfg.nPicHeight / 16;
		pMotionDetectContext->mMdDynCfg.bDefaultCfgDis = 1;
		pMotionDetectContext->mMdDynCfg.bMorphologEn = 0;
		pMotionDetectContext->mMdDynCfg.nLargeMadTh = 10;
		pMotionDetectContext->mMdDynCfg.nBackgroundWeight = 0;
		pMotionDetectContext->mMdDynCfg.fLargeMadRatioTh = 10.0;

		pMotionDetectContext->mJudgeMotionNum = 50;
		pMotionDetectContext->mMotionDynamicThres = 0.43;
		pMotionDetectContext->mMotionPdetThres = 0.4;

		motion_pdet_set_sensitivity(pMotionPdetParam, MOTION_PDET_SENSITIVITY_MIDDLE);

		aw_logd("mDewbInfo, in w:%d, h:%d, out w:%d, h:%d\n", mDewbInfo.mInputInfo.mWidth, mDewbInfo.mInputInfo.mHeight,
					mDewbInfo.mOutputInfo.mWidth, mDewbInfo.mOutputInfo.mHeight);
		aw_logd("mPdetInfo, w:%d h:%d\n", mPdetInfo.pdet_input_w, mPdetInfo.pdet_input_h);

		motion_pdet_init(pMotionPdetParam);

		if (runPdet(channelId_2, &config_2, pMotionPdetParam) != 0) {
			goto _exit;
		}
	}

	if (mparam.en_third_channel) {
		static catch_jpeg_config jpg_config;
		memset(&jpg_config, 0, sizeof(catch_jpeg_config));
		jpg_config.channel_id = channelId_2;
		jpg_config.width = mparam.jpg_width;
		jpg_config.height = mparam.jpg_heigh;
		jpg_config.qp = 80;

#if ENABLE_OSD_FUNCTION
		memset(&jpg_config.overlay_info, 0, sizeof(VideoInputOSD));
		jpg_config.overlay_info.osd_num = 1;

		int index = 0;
		jpg_config.overlay_info.item_info[index].osd_type = COVER_OVERLAY;
		jpg_config.overlay_info.item_info[index].start_x = 64;
		jpg_config.overlay_info.item_info[index].start_y = 128;
		jpg_config.overlay_info.item_info[index].widht	= 64;
		jpg_config.overlay_info.item_info[index].height = 32;
		jpg_config.overlay_info.item_info[index].cover_yuv.cover_y = 0;
		jpg_config.overlay_info.item_info[index].cover_yuv.cover_u = 0;
		jpg_config.overlay_info.item_info[index].cover_yuv.cover_v = 0x64;
		ret |= init_overlay_info(&jpg_config.overlay_info, index);
#endif

		pthread_create(&thread, NULL, catch_jpeg_thread, (void*)&jpg_config);

	}

	setParam(&mparam, channelId_0, &config_0);

#if TEST_OUTSIDE_YUV
	//use snd channel to test. this only a demo, Please modify according to the buffer source
	FILE * in_yuv_fp = fopen(mparam.InputFileName, "rb");
	if (in_yuv_fp) {
		int cal_yuv_size = rt_cal_input_buffer_size(config_1.width, config_1.height, config_1.pixelformat, 0);
		unsigned char* vir_addr = malloc(cal_yuv_size);
		if (!vir_addr)
			aw_loge("malloc buffer len %d fail!", cal_yuv_size);
		memset(vir_addr, 0, cal_yuv_size);
		fread(vir_addr, 1, config_1.width*config_1.height*3/2, in_yuv_fp);
		fclose(in_yuv_fp);

		if (OUTPUT_MODE_ENCODE_OUTSIDE_YUV == config_1.output_mode)
			queue_outside_yuv(&config_1, vir_addr, cal_yuv_size);
		if (vir_addr)
			free(vir_addr);
	} else {
		aw_logd("fopen failed!");
	}
#endif

#if ENABLE_GET_MOTION_SEARCH_RESULT
	if (mparam.enable_motion_search) {
		pthread_t motion_thread = 0;
		pthread_create(&motion_thread, NULL, motion_search_thread, (void*)&channelId_0);

		if(motion_thread != 0)
			pthread_join(motion_thread, (void**)&ret);
	}
#endif

	if(thread != 0)
		pthread_join(thread, (void**)&ret);

#if ENABLE_TEST_SET_CAMERA_MOVE_STATUS
#if ENABLE_TEST_SET_CAMERA_ADAPTIVE_MOVING_AND_STATIC
	sleep(2);
	aw_logw("camera start to adapt moving and static");
	AWVideoInput_SetCameraMoveStatus(mparam.use_vipp_num, CAMERA_ADAPTIVE_MOVING_AND_STATIC);
#else
	sleep(2);
	aw_logw("camera start to moving");
	AWVideoInput_SetCameraMoveStatus(mparam.use_vipp_num, CAMERA_FORCE_MOVING);
	sleep(2);
	aw_logd("camera moving stop");
	/* necessary! must set RT_VENC_CAMERA_ADAPTIVE_STATIC */
	AWVideoInput_SetCameraMoveStatus(mparam.use_vipp_num, CAMERA_ADAPTIVE_STATIC);
#endif
#endif

#if TEST_DROP_FRAME
	sleep(2);
	aw_logd("AWChn[%d] begin to drop frame", channelId_0);
	AWVideoInput_DropFrame(channelId_0, 2);
#endif

	//* wait for finish
	sem_wait(&finish_sem);

#if ENABLE_ISP_REG_GET
	//ISP REG Get
	VIN_ISP_REG_GET_CFG isp_reg_get_cfg;
	memset(&isp_reg_get_cfg, 0, sizeof(isp_reg_get_cfg));
#if 1
	aw_logw("ISP REG action: [print]\n");
	isp_reg_get_cfg.flag = 0;
	AWVideoInput_GetISPReg(channelId_0, &isp_reg_get_cfg);
#else
	aw_logw("ISP REG action: [save]\n");
	isp_reg_get_cfg.flag = 1;
	isp_reg_get_cfg.path = ISP_REG_SAVE_FILE;
	isp_reg_get_cfg.len = strlen(isp_reg_get_cfg.path);
	AWVideoInput_GetISPReg(channelId_0, &isp_reg_get_cfg);
#endif
#endif

	thread_exit_flag = 1;

	aw_logd("exit, stream_count_0 = %d\n", stream_count_0);
	if (mparam.en_second_channel && mparam.en_third_channel) {
		AWVideoInput_Start(MAX3(channelId_0, channelId_1, channelId_2), 0);
		AWVideoInput_Start(MEDIAN3(channelId_0, channelId_1, channelId_2), 0);
		AWVideoInput_Start(MIN3(channelId_0, channelId_1, channelId_2), 0);
	} else if (mparam.en_second_channel) {
		AWVideoInput_Start(AWMAX(channelId_0, channelId_1), 0);
		AWVideoInput_Start(AWMIN(channelId_0, channelId_1), 0);
	} else if (mparam.en_third_channel || mparam.enable_pdet) {
		AWVideoInput_Start(AWMAX(channelId_0, channelId_2), 0);
		AWVideoInput_Start(AWMIN(channelId_0, channelId_2), 0);
	} else {
		AWVideoInput_Start(mparam.use_vipp_num, 0);
	}
_exit:
	if (mparam.enable_pdet)
	{
		motion_pdet_deinit(pMotionPdetParam);
	}

#if (ENABLE_ISP_PARAM)
	SENSOR_ISP_CONFIG_S sensor_isp_cfg0, sensor_isp_cfg1;
	isp_config_from_flash(&sensor_isp_cfg0, &sensor_isp_cfg1);
	aw_logw("[sensor_isp_cfg0] filp: %d, mirror: %d, ir_mode: %d, lv_liner_def: %d",
		sensor_isp_cfg0.filp, sensor_isp_cfg0.mirror, sensor_isp_cfg0.ir_mode, sensor_isp_cfg0.lv_liner_def);
	aw_logw("[sensor_isp_cfg1] filp: %d, mirror: %d, ir_mode: %d, lv_liner_def: %d",
		sensor_isp_cfg1.filp, sensor_isp_cfg1.mirror, sensor_isp_cfg1.ir_mode, sensor_isp_cfg1.lv_liner_def);
#endif

	exit_demo();

#if (ENABLE_ISP_PARAM)
	isp_config_to_flash();
#endif

#if (CONFIG_LOG_TOOL == LOG_TOOL_GLOG)
	log_quit();
#endif
	return 0;
}

