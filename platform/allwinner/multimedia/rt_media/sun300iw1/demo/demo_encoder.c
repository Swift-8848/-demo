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
  演示单路编码.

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
-fi,--force_i           测试强制I帧
```

测试命令示例：
单路编码：
./demo_encoder -n 150 -s0 1280x720 -f0 0 -vn 0 -pf 12 -sp 1 -b0 1500000 -cs 3 -out /mnt/extsd/stream

清空vbvBuffer，强制I帧：
./demo_encoder -n 450 -s0 1280x720 -f0 0 -vn 0 -pf 12 -sp 1 -b0 1500000 -cs 3 -fi 1 -out /mnt/extsd/stream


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

#include <linux/videodev2.h>
#include <media/sunxi_camera_v2.h>

#define LOG_TAG "demo_video"

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_log.h"

//#define TEST_FAST_OUTPUT_NEW_STREAM 0
#define TEST_FLIP (0)
//#define TEST_FORCE_I_FRAME (0)
#define TEST_TARGET_BITS (0)

#define OUT_PUT_FILE_PREFIX "/tmp/stream0_encoder"
//#define OUT_PUT_FILE_PREFIX_jpg "/tmp/jpg_0.jpg"
//#define OUT_PUT_FILE_PREFIX_mjpeg "/tmp/jpg_0.mjpeg"
static int max_bitstream_count = SAVE_BITSTREAM_COUNT;
FILE *out_file_0 = NULL;
FILE *out_file_1 = NULL;
FILE *out_file_2 = NULL;
FILE *out_file_3 = NULL;

static int stream_count_0 = 0;
static int stream_count_1 = 0;
static int stream_count_2 = 0;
static int stream_count_3 = 0;

static int save_file_cnt_0 = 0;
static int save_file_cnt_1 = 0;
static int save_file_cnt_2 = 0;
static int save_file_cnt_3 = 0;

static sem_t  finish_sem;
static int    video_finish_flag = 0;

demo_video_param mparam;

static uint64_t pre_pts = 0;
static int need_save_new_file = 0;

static int pre_pts_in_seconds = 0;
static int cb_stream_cnt_in_seconds = 0;

void video_stream_cb(const AWVideoInput_StreamInfo* stream_info)
{
	int keyframe = stream_info->keyframe_flag;
	int *p_cnt = NULL;
	FILE **p_file = NULL;
	int *file_cnt = NULL;
	if (stream_info->channel_id == 0) {
		p_cnt = &stream_count_0;
		p_file = &out_file_0;
		file_cnt = &save_file_cnt_0;
	}
	else if (stream_info->channel_id == 4) {
		p_cnt = &stream_count_1;
		p_file = &out_file_1;
		file_cnt = &save_file_cnt_1;
	}
	else if (stream_info->channel_id == 1) {
		p_cnt = &stream_count_2;
		p_file = &out_file_2;
		file_cnt = &save_file_cnt_2;
	}
	else if (stream_info->channel_id == 5) {
		p_cnt = &stream_count_3;
		p_file = &out_file_3;
		file_cnt = &save_file_cnt_3;
	}

	if (stream_info->size0 == 0 || stream_info->data0 == NULL) {
		aw_logd("stream data error: data = %p, len = %d",stream_info->data0, stream_info->size0);
		return ;
	}

	if(*p_cnt < max_bitstream_count)
	{

		uint64_t cur_time = get_cur_time_us();

		uint64_t pts = stream_info->pts;
		uint64_t pts_in_seconds = pts/1000/1000;
		unsigned char file_name[160] = {0};
		unsigned char new_file_name[160] = {0};

		if(*p_cnt%15 == 0)
		{
			aw_logd("ch %d *data = %p, len = %d, cnt = %d, kf = %d, pts = %llu us, %llu s; diff = %llu ms,  cur_time = %llu us, diff = %llu ms\n",
					stream_info->channel_id, stream_info->data0, stream_info->size0, *p_cnt, keyframe,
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

		if(*p_cnt%450 == 0)
			need_save_new_file = 1;

		if((need_save_new_file == 1 && keyframe == 1)
			|| *p_file == NULL)
		{
			if (mparam.c0_encoder_format == 0)
				sprintf(file_name, "%s_ch%d_%d.h264", mparam.OutputFilePath, stream_info->channel_id, *file_cnt);
			else if (mparam.c0_encoder_format == 1) {
				if (mparam.jpg_mode)
					sprintf(file_name, "%s_ch%d_%d.mjpeg", mparam.OutputFilePath, stream_info->channel_id, *file_cnt);
				else
					sprintf(file_name, "%s_ch%d_%d.jpg", mparam.OutputFilePath, stream_info->channel_id, *file_cnt);
			}
			else if (mparam.c0_encoder_format == 2)
				sprintf(file_name, "%s_ch%d_%d.h265", mparam.OutputFilePath, stream_info->channel_id, *file_cnt);
			aw_logd("save new file, cnt = %d, file_name = %s", *p_cnt, file_name);
			need_save_new_file = 0;

			if(*p_file)
			{
				fclose(*p_file);
			}
			*p_file = fopen(file_name, "wb");
			*file_cnt = *file_cnt + 1;
		}
		if(*p_file) {
			if (stream_info->b_insert_sps_pps && stream_info->sps_pps_size && stream_info->sps_pps_buf)
				fwrite(stream_info->sps_pps_buf, 1, stream_info->sps_pps_size, *p_file);

			fwrite(stream_info->data0, 1, stream_info->size0, *p_file);

			if (stream_info->size1)
				fwrite(stream_info->data1, 1, stream_info->size1, *p_file);
			if (stream_info->size2)
				fwrite(stream_info->data2, 1, stream_info->size2, *p_file);
		}
	}
	else
	{
		aw_logd("already arrive max_bitstream_count %d", max_bitstream_count);
		return ;
	}
	*p_cnt = *p_cnt + 1;
	if(*p_cnt >= max_bitstream_count && !video_finish_flag)
	{
		video_finish_flag = 1;
		sem_post(&finish_sem);
	}
}

static int ChnCbImpl_AWVideoInputCallback(void *pAppData, int channel, AWVideoInput_EventType event, int nData1, int nData2, void *pEventData)
{
	int result = 0;
	switch(event)
	{
		case AWVideoInput_Event_DropFrame:
		{
			int nDropNum = nData1;
			aw_logd("recorder[%d] receives dropFrameNum[%d] event, need control other recorder to drop frame!", channel, nDropNum);
			//int nOtherRecordChannel = <other record channel id>;
			//AWVideoInput_DropFrame(nOtherRecordChannel, nDropNum);
			result = 0;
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

static void reset_buffer_and_set_I_frame(int channel_id)
{
	AWVideoInput_Start(channel_id, 0);
	AWVideoInput_ResetInOutBuffer(channel_id);
	AWVideoInput_SetIFrame(channel_id, 0);
	AWVideoInput_Start(channel_id, 1);
}
#if TEST_TARGET_BITS
static void init_venc_target_bits_clip_param(VencTargetBitsClipParam *target_bits_clip_param)
{
	target_bits_clip_param->dis_default_para = 1;
	target_bits_clip_param->mode = 0;
	target_bits_clip_param->en_gop_clip = 0;
	target_bits_clip_param->gop_bit_ratio_th[0] = 0.58;
	target_bits_clip_param->gop_bit_ratio_th[1] = 0.64;
	target_bits_clip_param->gop_bit_ratio_th[2] = 1.25;
	target_bits_clip_param->coef_th[0][0] = -0.5;
	target_bits_clip_param->coef_th[0][1] = -0.2;
	target_bits_clip_param->coef_th[1][0] = -0.3;
	target_bits_clip_param->coef_th[1][1] = -0.1;
	target_bits_clip_param->coef_th[2][0] = -0.3;
	target_bits_clip_param->coef_th[2][1] = 0;
	target_bits_clip_param->coef_th[3][0] = -0.5;
	target_bits_clip_param->coef_th[3][1] = 0.1;
	target_bits_clip_param->coef_th[4][0] = 0.4;
	target_bits_clip_param->coef_th[4][1] = 0.7;
}
#endif

static void init_mb_test_param(RTVencMbMapParam *param)
{
	param->mb_md_ctl.mode_ctrl_en = 1;
	param->mb_md_ctl.qp_map_en = 1;
	param->mb_md_ctl.lambda_map_en = 1;
	param->mb_md_ctl.mode_map_en = 1;
	param->mb_md_ctl.split_map_en = 1;

	param->low32.qp = 30;
	param->low32.skip = 0;
	param->low32.lambda = 8;
	param->low32.skip_bias = 0;
	param->low32.skip_bias_en = 1;
	param->low32.inter_bias = 0;
	param->low32.inter_bias_en = 1;

	param->high32.inter8_cost_factor = 0;
	param->high32.inter16_cost_factor = 63;
	param->high32.inter_cost_factor_en = 1;
	param->high32.intra4_cost_factor = 0;
	param->high32.intra8_cost_factor = 63;
	param->high32.intra_cost_factor_en = 1;

	return ;
}

static void setParamBeforeStart(const demo_video_param* pmparam, int channel_id)
{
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

	if(out_file_1)
	{
		fclose(out_file_1);
		out_file_1 = NULL;
	}
	if(out_file_2)
	{
		fclose(out_file_2);
		out_file_2 = NULL;
	}
	if(out_file_3)
	{
		fclose(out_file_3);
		out_file_3 = NULL;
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

	aw_logw("encoder test start, time: %lld\n", get_cur_time_us());
	int i = 0;
	int ret = 0;
	int channelId_0 = 0;

	stream_count_0 = 0;
	video_finish_flag = 0;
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
	config_0.mRcMode = mparam.rc_mode;;
	config_0.qp_range.nMinqp = 35;
	config_0.qp_range.nMaxqp = 51;
	config_0.qp_range.nMinPqp = 35;
	config_0.qp_range.nMaxPqp = 51;
	config_0.qp_range.nQpInit = 35;
	config_0.pixelformat = mparam.pixelformat;
	config_0.enable_sharp = mparam.enable_sharp;
	config_0.en_16_align_fill_data = 0;
	config_0.bonline_channel = mparam.bonline_channel;
	config_0.share_buf_num = mparam.share_buf_num;
	config_0.breduce_refrecmem = 1;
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
	config_0.output_mode = OUTPUT_MODE_STREAM;
	config_0.width      = mparam.c0_src_w;
	config_0.height     = mparam.c0_src_h;
	config_0.dst_width      = mparam.c0_dst_w;
	config_0.dst_height     = mparam.c0_dst_h;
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

	if (mparam.map_test) {
		RTVencMbMapParam mb_param;
		memset(&mb_param, 0, sizeof(RTVencMbMapParam));
		init_mb_test_param(&mb_param);
		AWVideoInput_SetMbMapParam(channelId_0, &mb_param);
	}

	if (0 == config_0.encodeType || 2 == config_0.encodeType)
	{
		eVeLbcMode rec_lbc_mode = LBC_MODE_1_5X;
		aw_logd("rec_lbc_mode:%d", rec_lbc_mode);
		AWVideoInput_SetRecRefLbcMode(channelId_0, rec_lbc_mode);
	}

	if (0 == config_0.encodeType || 2 == config_0.encodeType)
	{
		RTVenWeakTextTh stWeakTextureTh;
		memset(&stWeakTextureTh, 0, sizeof(RTVenWeakTextTh));
		stWeakTextureTh.en_weak_text_th = 1;
		stWeakTextureTh.weak_text_th = 40; // [0,100]
		aw_logd("en_weak_text_th:%d, weak_text_th:%.2f", stWeakTextureTh.en_weak_text_th, stWeakTextureTh.weak_text_th);
		AWVideoInput_SetWeakTextTh(channelId_0, &stWeakTextureTh);
	}


	if (0 == config_0.encodeType || 2 == config_0.encodeType)
	{
		int nChromaQpOffset = 6; // [-12,12]
		aw_logd("nChromaQpOffset:%d", nChromaQpOffset);
		AWVideoInput_SetChromaQPOffset(channelId_0, nChromaQpOffset);
	}

	if (0 == config_0.encodeType)
	{
		VencH264ConstraintFlag stConstraintFlag;
		memset(&stConstraintFlag, 0, sizeof(VencH264ConstraintFlag));
		stConstraintFlag.constraint_0 = 1; // [0, 1]
		stConstraintFlag.constraint_1 = 1; // [0, 1]
		stConstraintFlag.constraint_2 = 1; // [0, 1]
		stConstraintFlag.constraint_3 = 0; // [0, 1]
		stConstraintFlag.constraint_4 = 0; // [0, 1]
		stConstraintFlag.constraint_5 = 0; // [0, 1]
		aw_logd("constraint:%d %d %d  %d %d %d", stConstraintFlag.constraint_0, stConstraintFlag.constraint_1,
			stConstraintFlag.constraint_2, stConstraintFlag.constraint_3, stConstraintFlag.constraint_4, stConstraintFlag.constraint_5);
		AWVideoInput_SetH264ConstraintFlag(channelId_0, &stConstraintFlag);
	}

	if (0 == config_0.encodeType || 2 == config_0.encodeType)
	{
		VencVe2IspD2DLimit stD2DLimit;
		memset(&stD2DLimit, 0, sizeof(VencVe2IspD2DLimit));
		stD2DLimit.en_d2d_limit = 1;
		stD2DLimit.d2d_level[0] = 768; // [1, 1024]
		stD2DLimit.d2d_level[1] = 640; // [1, 1024]
		stD2DLimit.d2d_level[2] = 512; // [1, 1024]
		stD2DLimit.d2d_level[3] = 448; // [1, 1024]
		stD2DLimit.d2d_level[4] = 384; // [1, 1024]
		stD2DLimit.d2d_level[5] = 320; // [1, 1024]
		aw_logd("en_d2d_limit:%d, d2d_level:%d %d %d %d %d %d", stD2DLimit.en_d2d_limit,
			stD2DLimit.d2d_level[0], stD2DLimit.d2d_level[1], stD2DLimit.d2d_level[2],
			stD2DLimit.d2d_level[3], stD2DLimit.d2d_level[4], stD2DLimit.d2d_level[5]);
		AWVideoInput_SetVe2IspD2DLimit(channelId_0, &stD2DLimit);
	}
#if TEST_TARGET_BITS
	if (0 == config_0.encodeType || 2 == config_0.encodeType)
	{
		VencTargetBitsClipParam venc_target_bits_clip_param;
		memset(&venc_target_bits_clip_param, 0, sizeof(VencTargetBitsClipParam));
		init_venc_target_bits_clip_param(&venc_target_bits_clip_param);
		AWVideoInput_SetVencTargetBitsClipParam(channelId_0, &venc_target_bits_clip_param);
	}
#endif
	setParamBeforeStart(&mparam, channelId_0);
	AWVideoInput_CallBack(channelId_0, video_stream_cb, 1);
	AWVideoInput_SetChannelCallback(channelId_0, ChnCbImpl_AWVideoInputCallback, NULL);
	AWVideoInput_Start(channelId_0, 1);

	if (mparam.en_second_channel) {
	//snd
		VideoInputConfig config_1;
		memcpy(&config_1, &config_0, sizeof(VideoInputConfig));
		config_1.channelId = CSI_SENSOR_0_VIPP_1;
		config_1.pixelformat = RT_PIXEL_YUV420SP;
		AWVideoInput_Configure(config_1.channelId, &config_1);
		setParamBeforeStart(&mparam, config_1.channelId);
		AWVideoInput_CallBack(config_1.channelId, video_stream_cb, 1);
		AWVideoInput_Start(config_1.channelId, 1);
	}
	if (mparam.en_third_channel) {
	//trd
		VideoInputConfig config_2;
		memcpy(&config_2, &config_0, sizeof(VideoInputConfig));
		config_2.channelId = CSI_SENSOR_1_VIPP_0;
		AWVideoInput_Configure(config_2.channelId, &config_2);
		setParamBeforeStart(&mparam, config_2.channelId);
		AWVideoInput_CallBack(config_2.channelId, video_stream_cb, 1);
		AWVideoInput_Start(config_2.channelId, 1);
	}
	if (mparam.en_four_channel) {
	//four
		VideoInputConfig config_3;
		memcpy(&config_3, &config_0, sizeof(VideoInputConfig));
		config_3.channelId = CSI_SENSOR_1_VIPP_1;
		config_3.pixelformat = RT_PIXEL_YUV420SP;
		AWVideoInput_Configure(config_3.channelId, &config_3);
		setParamBeforeStart(&mparam, config_3.channelId);
		AWVideoInput_CallBack(config_3.channelId, video_stream_cb, 1);
		AWVideoInput_Start(config_3.channelId, 1);
	}


//#if TEST_FAST_OUTPUT_NEW_STREAM
	if (mparam.enable_force_key_frame)
	{
		int test_cnt = 0;
		while(test_cnt < 10)
		{
			test_cnt++;
			if(test_cnt%5 == 0)
			{
				aw_logw("channel%d %ds reset stream buffer", channelId_0, test_cnt);
				reset_buffer_and_set_I_frame(channelId_0);
				// switch a new file after force set i frame
				need_save_new_file = 1;
			}
			usleep(1000*1000);
		}
	}
//#endif

	if(TEST_FLIP != 0)
	{
		sleep(2);
		AWVideoInput_State eState = AWVideoInput_Get_channel_state(channelId_0);
		if(VIDEO_INPUT_STATE_EXCUTING == eState || VIDEO_INPUT_STATE_PAUSE == eState)
		{
			aw_logd("hflip!");
			AWVideoInput_SetHFlip(channelId_0, 1);
			sleep(2);
			aw_logd("vflip!");
			AWVideoInput_SetVFlip(channelId_0, 1);
			sleep(2);
			aw_logd("revert hflip!");
			AWVideoInput_SetHFlip(channelId_0, 0);
			sleep(2);
			aw_logd("revert vflip!");
			AWVideoInput_SetVFlip(channelId_0, 0);
		}
		else
		{
			aw_loge("fatal error! state[%d] is wrong!", eState);
		}
	}

	//if(TEST_FORCE_I_FRAME != 0)
	if (mparam.enable_force_key_frame)
	{
		sleep(5);
		AWVideoInput_State eState = AWVideoInput_Get_channel_state(channelId_0);
		if(VIDEO_INPUT_STATE_EXCUTING == eState || VIDEO_INPUT_STATE_PAUSE == eState)
		{
			aw_logd("force I frame!");
			ret = AWVideoInput_SetIFrame(channelId_0, 0);
			if(ret != 0)
			{
				aw_loge("fatal error! force I frame fail[%d]", ret);
			}
		}
		else
		{
			aw_loge("fatal error! state[%d] is wrong!", eState);
		}
	}

	//* wait for finish
	sem_wait(&finish_sem);

	if (mparam.en_second_channel)
		AWVideoInput_Start(CSI_SENSOR_0_VIPP_1, 0);
	if (mparam.en_third_channel)
		AWVideoInput_Start(CSI_SENSOR_1_VIPP_0, 0);
	if (mparam.en_four_channel)
		AWVideoInput_Start(CSI_SENSOR_1_VIPP_1, 0);

	AWVideoInput_Start(mparam.use_vipp_num, 0);
_exit:
	exit_demo();
#if (CONFIG_LOG_TOOL == LOG_TOOL_GLOG)
	log_quit();
#endif

	return 0;
}

