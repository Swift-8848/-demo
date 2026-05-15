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
#include <fcntl.h>
#include <stdio.h>
#include <pthread.h>

#include "awrt_log.h"
#include "aw_util.h"
//#include "uapi_rt_media.h"
#include "aw_message_queue.h"

argument_t ArgumentMapping[] =
{
	{ "-h",  "--help",    HELP,
		"Print this help" },
	{ "-n",  "--encode_frame_num",   ENCODE_FRAME_NUM,
		"After encoder n frames, encoder stop" },
	{ "-f0",  "--encode_format0",  ENCODE_FORMAT_0,
		"0:h264 encoder, 1:jpeg_encoder, 2:h265 encoder" },
	{ "-f1",  "--encode_format1",  ENCODE_FORMAT_1,
		"0:h264 encoder, 1:jpeg_encoder, 2:h265 encoder" },
	{ "-s0",  "--srcsize",  SRC_SIZE_0,
		"src_size,can be 1920x1080 or 2160,1080,720,480,288" },
	{ "-ds0",  "--dstsize",  DST_SIZE_0,
		"dst_size,can be 1920x1080 or 2160,1080,720,480,288" },
	{ "-s1",  "--srcsize",  SRC_SIZE_1,
		"src_size,can be 1920x1080 or 2160,1080,720,480,288" },
	{ "-b0",  "--bitrate",  BIT_RATE_0,
		"bitRate:bps" },
	{ "-b1",  "--bitrate",  BIT_RATE_1,
		"bitRate:kbps" },
	{ "-in",  "--inputfile",  INPUT_FILE_NAME,
		"inputfile: It is better to provide absolute paths" },
	{ "-out",  "--outputfile",  OUTPUT_FILE_NAME,
		"outputfile: It is better to provide absolute paths" },
	{ "-snd",  "--second",  SUPPORT_SECOND_CHANNEL,
		"second: support second channel, use to encode sub channel" },
	{ "-trd",  "--third",  SUPPORT_THIRD_CHANNEL,
		"third: support third channel, use to save yuv" },
	{ "-four",  "--four",  SUPPORT_FOUR_CHANNEL,
		"four: support four channel" },
	{ "-local",  "--local",  ENCODE_LOCAL_YUV,
		"local: only encode local yuv, disable isp" },
	{ "-pf",  "--pxlformat",  PIXEL_FORMAT,
        "pxlformat:set input yuv format NV12 = 0, NV21 = 1, YV12 = 2, YV21 = 3, LBC_25X = 4" },
	{ "-pf1",  "--pxlformat1",  PIXEL_FORMAT_1,
        "pxlformat:set input yuv format NV12 = 0, NV21 = 1, YV12 = 2, YV21 = 3, LBC_25X = 4" },
	{ "-pf2",  "--pxlformat2",  PIXEL_FORMAT_2,
        "pxlformat:set input yuv format NV12 = 0, NV21 = 1, YV12 = 2, YV21 = 3, LBC_25X = 4" },
	{ "-vn",  "--vippnum",  USE_VIPP_NUM,
		"vippnum: set channel 0 use vipp num" },
	{ "-vn1",  "--vippnum1",  USE_VIPP_NUM_1,
		"vippnum: set channel 1 use vipp num" },
	{ "-vn2",  "--vippnum1",  USE_VIPP_NUM_2,
		"vippnum: set channel 2 use vipp num" },
	{ "-sp",  "--sharp",  ENABLE_SHARP,
		"test sharp func" },
	{ "-js",  "--jpgsize",  JPG_SIZE,
		"set jpg size" },
	{ "-online",  "--online_mode",  ONLINE_MODE,
		"online mode" },
	{ "-sbn",  "--share_buf",  SHARE_BUF_NUM,
		"set online share buf num: 1 2" },
	{ "-roi",  "--roi",  ENABLE_ROI,
		"on/off roi" },
	{ "-fi",  "--force_i",  ENABLE_FORCE_I_FRAME,
		"on/off force i frame" },
	{ "-ms",  "--motion",  ENABLE_MOTION_SEARCH,
		"on/off motion_search" },
	{ "-ms_def",  "--motion_use_default",  ENABLE_MOTION_SEARCH_USE_DEFAULT_CFG,
		"motion_search use default configure" },
	{ "-osd",  "--osd",  ENABLE_OSD,
		"on/off osd" },
	{ "-orl",  "--orl",  ENABLE_ORL,
		"on/off orl" },
	{ "-rs",  "--reset",  ENABLE_RESET_SIZE,
		"on/off reset size" },
	//{ "-gdc",  "--gdc",  ENABLE_GDC,
	//	"on/off gdc" },
	{ "-cs",  "--colorspace",  COLOR_SPACE,
		"set color space" },
	{ "-ra",  "--rotate",  ROTATE_ANGEL,
		"set rotate angle, 0/90/180/270, other angel is not set"},
	{ "-vb",  "--vinbuf",  VIN_BUF_NUM,
		"for channel 1 set vin buf num, should set >= 3"},
	{ "-crop",  "--crop",  ENABLE_CROP,
		"crop test, default coordinate is, x:80, y:64, width:640, high:320"},
	{ "-gray",  "--gray",  ENABLE_GRAY,
		"gray test, enalbe to make stream gray"},
	{ "-wbyuv",  "--wbyuv",  ENABLE_WB_YUV_TEST,
		"setting wbyuv test"},
	{ "-pir",  "--pir",  P_INTRA_REFRESH,
		"P Frame Intra refresh test"},
	{ "-2dnr",  "--2dnr",  EN_2D_NR_TEST,
		"2d nr test"},
	{ "-3dnr",  "--3dnr",  EN_3D_NR_TEST,
		"3d nr test"},
	{ "-sfps",  "--srcfps",  SRC_FPS,
		"src fps"},
	{ "-dfps",  "--dstfps",  DST_FPS,
		"dst fps, to venc"},
	{ "-tdmraw",  "--tdmraw",  ENABLE_TDM_RAW,
		"enable tdmraw"},
	{ "-tdmbuf",  "--tdmbuf",  TDM_RXBUF_CNT,
		"tdm rx buf cnt"},
	{ "-argb_type",  "--argb_type",  ARGB_TYPE,
		"set argb_type"},
	{ "-online1",  "--online_mode1",  ONLINE_MODE_1,
		"online mode" },
	{ "-sbn1",  "--share_buf1",  SHARE_BUF_NUM_1,
		"set online share buf num: 1 2" },
	{ "-st",  "--show_time",  ST_SHOW_TIME,
		"stream file name add time stamp" },
	{ "-pm",  "--product_mode",  PRODUCT_MODE,
		"set product mode, 0:static ipc, 1:moving ipc, 2: doorbell, 3:cdr, 4:sdv, 5:projection, 6:UAV" },
	{ "-map",  "--map_test",  MAP_TEST,
		"test mode_map_en/lambda_map_en/qp_map_en/split_map_en" },
	{ "-rc",  "--rc_mode",  RC_MODE,
		"rc_mode, CBR = 0, VBR = 1, QPMAP = 3" },
	{ "-d_mrg",  "--dma_merge_mode",  DMA_MERGE_MODE,
		"set dma merge mode, 0:normal, 1:2in1, 2:horizontal stitch, 3: vertical stitch"},
	{ "-d_oly_en",  "--dma_overlay_en",  DMA_OVERLAY_ENABLE,
		"insert dma overlay, 0:not insert overlay, 1:insert overlay, must set overlay_width and overlay_hieght"},
	{ "-d_oly_w",  "--dma_overlay_width",  DMA_OVERLAY_WIDTH,
		"dma overlay width, set it when dma merge mode = vertical stitch and dma_overlay_en = 1"},
	{ "-d_oly_h",  "--dma_overlay_height",  DMA_OVERLAY_HEIGHT,
		"dma overlay height, set it when dma merge mode = vertical stitch and dma_overlay_en = 1"},
	{ "-sclr_en",  "--scaler_en",  DMA_MERGE_SCALER_EN,
		"enable sclaer, 0:disable, 1:enable"},
	{ "-sclr_A_w",  "--scaler_sensorA_w",  SCALER_SENSOR_A_WIDTH,
		"sensorA after sclaer's width, please set scaler_en to 1"},
	{ "-sclr_A_h",  "--scaler_sensorA_h",  SCALER_SENSOR_A_HEIGHT,
		"sensorA after sclaer's height, please se tscaler_en to 1"},
	{ "-sclr_B_w",  "--scaler_sensorB_w",  SCALER_SENSOR_B_WIDTH,
		"sensorB after sclaer's width, please set scaler_en to 1"},
	{ "-sclr_B_h",  "--scaler_sensorB_h",  SCALER_SENSOR_B_HEIGHT,
		"sensorB after sclaer's height, please set scaler_en to 1"},

	{ "-d_mrg1",  "--dma_merge_mode1",  DMA_MERGE_MODE_1,
		"set dma merge mode, 0:normal, 1:2in1, 2:horizontal stitch, 3: vertical stitch"},
	{ "-d_oly_en1",  "--dma_overlay_en",  DMA_OVERLAY_ENABLE_1,
		"insert dma overlay, 0:not insert overlay, 1:insert overlay, must set overlay_width and overlay_hieght"},
	{ "-d_oly_w1",  "--dma_overlay_width1",  DMA_OVERLAY_WIDTH_1,
		"dma overlay width, set it when dma merge mode = vertical stitch and dma_overlay_en = 1"},
	{ "-d_oly_h1",  "--dma_overlay_height1",  DMA_OVERLAY_HEIGHT_1,
		"dma overlay height, set it when dma merge mode = vertical stitch and dma_overlay_en = 1"},
	{ "-sclr_en1",  "--scaler_en1",  DMA_MERGE_SCALER_EN_1,
		"enable sclaer, 0:disable, 1:enable"},
	{ "-sclr_A_w1",  "--scaler_sensorA_w1",  SCALER_SENSOR_A_WIDTH_1,
		"sensorA after sclaer's width, please set scaler_en to 1"},
	{ "-sclr_A_h1",  "--scaler_sensorA_h1",  SCALER_SENSOR_A_HEIGHT_1,
		"sensorA after sclaer's height, please se tscaler_en to 1"},
	{ "-sclr_B_w1",  "--scaler_sensorB_w1",  SCALER_SENSOR_B_WIDTH_1,
		"sensorB after sclaer's width, please set scaler_en to 1"},
	{ "-sclr_B_h1",  "--scaler_sensorB_h1",  SCALER_SENSOR_B_HEIGHT_1,
		"sensorB after sclaer's height, please set scaler_en to 1"},

	{ "-l",  "--loop_cnt",  LOOP_CNT,
		"loop cnt for stress test"},
	{ "-lv",  "--loop_intv",  LOOP_INTERVAL,
		"loop interval for stress test"},
	{ "-pdet",  "--pdet",  ENABLE_PDET,
		"pdet test"},

	{ "-tdm_spdn_en",  "--tdm_spdn_en",  ENABLE_TDM_SPDN,
		"enable tdm_spdn"},
	{ "-spdn_vaild",  "--tdm_spdn_vaild_num",  TDM_SPDN_VAILD_NUM,
		"set tdm_spdn_vaild_num"},
	{ "-spdn_invaild",  "--tdm_spdn_invaild_num",  TDM_SPDN_INVAILD_NUM,
		"set tdm_spdn_vaild_num"},
};

int check_param(demo_video_param *pparam)
{
	if(pparam->c0_src_w <=0 || pparam->c0_src_h <= 0)
	{
		pparam->c0_src_w = 2560;
		pparam->c0_src_h = 1440;
	}
	if(pparam->c0_dst_w <=0 || pparam->c0_dst_h <= 0)
	{
		pparam->c0_dst_w = pparam->c0_src_w;
		pparam->c0_dst_h = pparam->c0_src_h;
	}
	if(pparam->c0_bitrate <= 0)
		pparam->c0_bitrate = 1.5*1024*1024;

	if(pparam->c0_encoder_format < 0)
		pparam->c0_encoder_format = 0;

	if(pparam->c1_src_w <=0 || pparam->c1_src_h <= 0)
	{
		pparam->c1_src_w = 640;
		pparam->c1_src_h = 480;
	}

	if(pparam->c1_bitrate <= 0)
		pparam->c1_bitrate = 256*1024;

	if(pparam->c1_encoder_format < 0)
		pparam->c1_encoder_format = 0;

	return 0;
}

ARGUMENT_T GetArgument(char *name)
{
	int i = 0;
	int num = sizeof(ArgumentMapping) / sizeof(argument_t);
	while(i < num)
	{
		aw_logv("input_name:%s, i:%d, name:%s, short:%s, argument:%d, num:%d\n",
		        name,
		        i,
		        ArgumentMapping[i].Name,
		        ArgumentMapping[i].Short,
		        ArgumentMapping[i].argument,
		        num);
		if((0 == strcmp(ArgumentMapping[i].Name, name)) ||
		    ((0 == strcmp(ArgumentMapping[i].Short, name)) &&
		    (0 != strcmp(ArgumentMapping[i].Short, "--"))))
		{
			return ArgumentMapping[i].argument;
		}
		i++;
	}
	return INVALID;
}

void PrintDemoUsage(void)
{
	int i = 0;
	int num = sizeof(ArgumentMapping) / sizeof(argument_t);
	aw_logd("Usage:");
	while(i < num)
	{
		aw_logd("%-12s %-32s %s", ArgumentMapping[i].Short, ArgumentMapping[i].Name,
		        ArgumentMapping[i].Description);
		aw_logd("\n");
		i++;
	}
}

void ParseArgument(demo_video_param *param, char *argument, char *value)
{
	ARGUMENT_T arg;

	arg = GetArgument(argument);

	switch(arg)
	{
		case HELP:
			PrintDemoUsage();
			break;
		/*case ENABLE_GDC:
			sscanf(value, "%32u", &param->enable_gdc);
			aw_logd("enable_gdc:%u\n", param->enable_gdc);
			break;*/
		case ENABLE_RESET_SIZE:
			sscanf(value, "%32u", &param->enable_reset_size);
			aw_logd("enable_reset_size:%u\n", param->enable_reset_size);
			break;
		case ENABLE_ORL:
			sscanf(value, "%32u", &param->enable_orl);
			aw_logd("enable_orl:%u\n", param->enable_orl);
			break;
		case ENABLE_OSD:
			sscanf(value, "%32u", &param->enable_osd);
			aw_logd("enable_osd:%u\n", param->enable_osd);
			break;
		case ENABLE_FORCE_I_FRAME:
			sscanf(value, "%32u", &param->enable_force_key_frame);
			aw_logd("enable_force_key_frame:%u\n", param->enable_force_key_frame);
			break;
		case ENABLE_MOTION_SEARCH:
			sscanf(value, "%32u", &param->enable_motion_search);
			aw_logd("enable_motion_search:%u\n", param->enable_motion_search);
			break;
		case ENABLE_MOTION_SEARCH_USE_DEFAULT_CFG:
			sscanf(value, "%32u", &param->enable_motion_search_use_default_cfg);
			aw_logd("enable_motion_search_use_default_cfg:%u\n", param->enable_motion_search_use_default_cfg);
			break;
		case ENABLE_ROI:
			sscanf(value, "%32u", &param->enable_roi);
			aw_logd("enable_roi:%u\n", param->enable_roi);
			break;
		case JPG_SIZE:
			if(strlen(value) > 5)
			{
				sscanf(value, "%32ux%32u", &param->jpg_width,&param->jpg_heigh);
			}
			else
			{
				param->jpg_width = 640;
				param->jpg_heigh = 368;
			}
			aw_logd("jpg_size: %dx%d\n", param->jpg_width, param->jpg_heigh);
			break;
		case ENABLE_SHARP:
			sscanf(value, "%32u", &param->enable_sharp);
			aw_logd("enable_sharp:%u\n", param->enable_sharp);
			break;
		case ONLINE_MODE:
			sscanf(value, "%32u", &param->bonline_channel);
			aw_logd("bonline_channel:%u\n", param->bonline_channel);
			break;
		case SHARE_BUF_NUM:
			sscanf(value, "%32u", &param->share_buf_num);
			aw_logd("share_buf_num:%u\n", param->share_buf_num);
			break;
		case ONLINE_MODE_1:
			sscanf(value, "%32u", &param->bonline_channel_1);
			aw_logd("bonline_channel_1:%u\n", param->bonline_channel_1);
			break;
		case ST_SHOW_TIME:
			sscanf(value, "%32u", &param->stream_show_time);
			aw_logd("stream_show_time:%u\n", param->stream_show_time);
			break;
		case MAP_TEST:
			sscanf(value, "%32u", &param->map_test);
			aw_logd("map_test:%u\n", param->map_test);
			break;
		case RC_MODE:
			sscanf(value, "%32u", &param->rc_mode);
			aw_logd("rc_mode:%u\n", param->rc_mode);
			break;
		case PRODUCT_MODE:
			sscanf(value, "%32u", &param->product_mode);
			aw_logd("product_mode:%u\n", param->product_mode);
			break;
		case SHARE_BUF_NUM_1:
			sscanf(value, "%32u", &param->share_buf_num_1);
			aw_logd("share_buf_num_1:%u\n", param->share_buf_num_1);
			break;
		case USE_VIPP_NUM:
			sscanf(value, "%32u", &param->use_vipp_num);
			aw_logd("use_vipp_num:%u\n", param->use_vipp_num);
			break;
		case USE_VIPP_NUM_1:
			sscanf(value, "%32u", &param->use_vipp_num_1);
			aw_logd("use_vipp_num_1:%u\n", param->use_vipp_num_1);
			break;
		case USE_VIPP_NUM_2:
			sscanf(value, "%32u", &param->use_vipp_num_2);
			aw_logd("use_vipp_num_2:%u\n", param->use_vipp_num_2);
			break;
		case PIXEL_FORMAT:
			sscanf(value, "%32u", &param->pixelformat);
			aw_logd("pixelformat:%u\n", param->pixelformat);
			break;
		case PIXEL_FORMAT_1:
			sscanf(value, "%32u", &param->pixelformat_1);
			aw_logd("pixelformat_1:%u\n", param->pixelformat_1);
			break;
		case PIXEL_FORMAT_2:
			sscanf(value, "%32u", &param->pixelformat_2);
			aw_logd("pixelformat_2:%u\n", param->pixelformat_2);
			break;
		case ENCODE_LOCAL_YUV:
			sscanf(value, "%32u", &param->encode_local_yuv);
			aw_logd("encode_local_yuv:%u\n", param->encode_local_yuv);
			break;
		case SUPPORT_SECOND_CHANNEL:
			sscanf(value, "%32u", &param->en_second_channel);
			aw_logd("en_second_channel:%u\n", param->en_second_channel);
			break;
		case SUPPORT_THIRD_CHANNEL:
			sscanf(value, "%32u", &param->en_third_channel);
			aw_logd("en_third_channel:%u\n", param->en_third_channel);
			break;
		case SUPPORT_FOUR_CHANNEL:
			sscanf(value, "%32u", &param->en_four_channel);
			aw_logd("en_four_channel:%u\n", param->en_four_channel);
			break;
		case ENCODE_FRAME_NUM:
			sscanf(value, "%32u", &param->encoder_num);
			aw_logd("encode:%u frames\n", param->encoder_num);
			break;
		case INPUT_FILE_NAME:
            memset(param->InputFileName, 0, sizeof(param->InputFileName));
			sscanf(value, "%127s", param->InputFileName);
			aw_logd("input file name: %s\n", param->InputFileName);
			break;
		case OUTPUT_FILE_NAME:
            memset(param->OutputFilePath, 0, sizeof(param->OutputFilePath));
			sscanf(value, "%127s", param->OutputFilePath);
			aw_logd("output file path: %s\n", param->OutputFilePath);
			break;
		case ENCODE_FORMAT_0:
			sscanf(value, "%32u", &param->c0_encoder_format);
			aw_logd("c0_encode_format:%u 0:h264,1:jpeg,3:h265\n", param->c0_encoder_format);
			break;
		case ENCODE_FORMAT_1:
			sscanf(value, "%32u", &param->c1_encoder_format);
			aw_logd("c1_encode_format:%u 0:h264,1:jpeg,3:h265\n", param->c1_encoder_format);
			break;
		case SRC_SIZE_0:
			if(strlen(value) > 5)
			{
				sscanf(value, "%32ux%32u", &param->c0_src_w,&param->c0_src_h);
			}
			else
			{
				sscanf(value, "%32u", &param->c0_src_size);
				if(param->c0_src_size == 1080)
				{
					param->c0_src_w = 1920;
					param->c0_src_h = 1080;
				}
				else if(param->c0_src_size == 1088)
				{
					param->c0_src_w = 1920;
					param->c0_src_h = 1088;
				}
				else if(param->c0_src_size == 720)
				{
					param->c0_src_w = 1280;
					param->c0_src_h = 720;
				}
				else if(param->c0_src_size == 480)
				{
					param->c0_src_w = 640;
					param->c0_src_h = 480;
				}
			}
			break;
		case DST_SIZE_0:
			if(strlen(value) > 5)
			{
				sscanf(value, "%32ux%32u", &param->c0_dst_w,&param->c0_dst_h);
			}
			else
			{
				sscanf(value, "%32u", &param->c0_dst_size);
				if(param->c0_dst_size == 1080)
				{
					param->c0_dst_w = 1920;
					param->c0_dst_h = 1080;
				}
				else if(param->c0_dst_size == 1088)
				{
					param->c0_dst_w = 1920;
					param->c0_dst_h = 1088;
				}
				else if(param->c0_dst_size == 720)
				{
					param->c0_dst_w = 1280;
					param->c0_dst_h = 720;
				}
				else if(param->c0_dst_size == 480)
				{
					param->c0_dst_w = 640;
					param->c0_dst_h = 480;
				}
			}
			break;
		case SRC_SIZE_1:
			if(strlen(value) > 5)
			{
				sscanf(value, "%32ux%32u", &param->c1_src_w,&param->c1_src_h);
			}
			else
			{
				sscanf(value, "%32u", &param->c1_src_size);
				if(param->c1_src_size == 1080)
				{
					param->c1_src_w = 1920;
					param->c1_src_h = 1080;
				}
				else if(param->c1_src_size == 1088)
				{
					param->c1_src_w = 1920;
					param->c1_src_h = 1088;
				}
				else if(param->c1_src_size == 720)
				{
					param->c1_src_w = 1280;
					param->c1_src_h = 720;
				}
				else if(param->c1_src_size == 480)
				{
					param->c1_src_w = 640;
					param->c1_src_h = 480;
				}
			}
			break;
		case BIT_RATE_0:
			sscanf(value, "%32u", &param->c0_bitrate);
			aw_logd("c0_bitrate:%u \n", param->c0_bitrate);
			break;
		case BIT_RATE_1:
			sscanf(value, "%32u", &param->c1_bitrate);
			aw_logd("c1_bitrate:%u \n", param->c1_bitrate);
			break;
        case COLOR_SPACE:
        {
            sscanf(value, "%32u", &param->color_space);
            aw_logd("color space:%u \n", param->color_space);
            break;
        }
        case ROTATE_ANGEL:
        {
            sscanf(value, "%32u", &param->rotate_angle);
            aw_logd("rotate angle:%u \n", param->rotate_angle);
            break;
        }
        case VIN_BUF_NUM:
        {
            sscanf(value, "%32u", &param->vin_buf_num);
            aw_logd("vin_buf_num:%u \n", param->vin_buf_num);
            break;
        }
        case ENABLE_CROP:
        {
            sscanf(value, "%32u", &param->enable_crop);
            aw_logd("enable_crop:%u \n", param->enable_crop);
            break;
        }
        case ENABLE_GRAY:
        {
            sscanf(value, "%32u", &param->enable_gray);
            aw_logd("enable_gray:%u \n", param->enable_gray);
            break;
        }
        case ENABLE_WB_YUV_TEST:
        {
            sscanf(value, "%32u", &param->enable_wbyuv);
            aw_logd("enable_wbyuv:%u \n", param->enable_wbyuv);
            break;
        }
        case P_INTRA_REFRESH:
        {
            sscanf(value, "%32u", &param->enable_p_intra_refresh);
            aw_logd("enable_p_intra_refresh:%u \n", param->enable_p_intra_refresh);
            break;
        }
        case EN_2D_NR_TEST:
        {
            sscanf(value, "%32u", &param->en_2d_nr);
            aw_logd("en_2d_nr:%u \n", param->en_2d_nr);
            break;
        }
        case EN_3D_NR_TEST:
        {
            sscanf(value, "%32u", &param->en_3d_nr);
            aw_logd("en_3d_nr:%u \n", param->en_3d_nr);
            break;
        }
        case SRC_FPS:
        {
            sscanf(value, "%32u", &param->src_fps);
            aw_logd("SRC_FPS:%u", param->src_fps);
            break;
        }
        case DST_FPS:
        {
            sscanf(value, "%32u", &param->dst_fps);
            aw_logd("DST_FPS:%u \n", param->dst_fps);
            break;
        }
        case ARGB_TYPE:
        {
            sscanf(value, "%32u", &param->argb_type);
            aw_logd("argb_type:%u \n", param->argb_type);
            break;
        }
        case ENABLE_TDM_RAW:
        {
            sscanf(value, "%32u", &param->enable_tdm_raw);
            aw_logd("enable_tdm_raw:%u \n", param->enable_tdm_raw);
            break;
        }
        case TDM_RXBUF_CNT:
        {
            sscanf(value, "%32u", &param->tdm_rxbuf_cnt);
            aw_logd("tdm_rxbuf_cnt:%u \n", param->tdm_rxbuf_cnt);
            break;
        }
		case DMA_MERGE_MODE:
			sscanf(value, "%32u", &param->dma_merge_mode);
			aw_logd("dma_merge_mode %u", param->dma_merge_mode);
			break;
		case DMA_OVERLAY_ENABLE:
			sscanf(value, "%32u", &param->dma_overlay_enable);
			aw_logd("dma_overlay_en %u", param->dma_overlay_enable);
			break;
		case DMA_OVERLAY_WIDTH:
			sscanf(value, "%32u", &param->dma_overlay_width);
			aw_logd("d_o_w %u", param->dma_overlay_width);
			break;
		case DMA_OVERLAY_HEIGHT:
			sscanf(value, "%32u", &param->dma_overlay_height);
			aw_logd("d_o_h %u", param->dma_overlay_height);
			break;
		case DMA_MERGE_SCALER_EN:
			sscanf(value, "%32u", &param->scaler_en);
			aw_logd("scaler_en %u", param->scaler_en);
			break;
		case SCALER_SENSOR_A_WIDTH:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorA_width);
			aw_logd("sclr_sensorA_w %u", param->dma_merge_scaler_sensorA_width);
			break;
		case SCALER_SENSOR_A_HEIGHT:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorA_height);
			aw_logd("sclr_sensorA_h %u", param->dma_merge_scaler_sensorA_height);
			break;
		case SCALER_SENSOR_B_WIDTH:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorB_width);
			aw_logd("sclr_sensorB_w %u", param->dma_merge_scaler_sensorB_width);
			break;
		case SCALER_SENSOR_B_HEIGHT:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorB_height);
			aw_logd("sclr_sensorB_h %u", param->dma_merge_scaler_sensorB_height);
			break;

			case DMA_MERGE_MODE_1:
			sscanf(value, "%32u", &param->dma_merge_mode_1);
			aw_logd("dma_merge_mode %u", param->dma_merge_mode_1);
			break;
		case DMA_OVERLAY_ENABLE_1:
			sscanf(value, "%32u", &param->dma_overlay_enable_1);
			aw_logd("dma_overlay_en %u", param->dma_overlay_enable_1);
			break;
		case DMA_OVERLAY_WIDTH_1:
			sscanf(value, "%32u", &param->dma_overlay_width_1);
			aw_logd("d_o_w %u", param->dma_overlay_width_1);
			break;
		case DMA_OVERLAY_HEIGHT_1:
			sscanf(value, "%32u", &param->dma_overlay_height_1);
			aw_logd("d_o_h %u", param->dma_overlay_height_1);
			break;
		case DMA_MERGE_SCALER_EN_1:
			sscanf(value, "%32u", &param->scaler_en_1);
			aw_logd("scaler_en %u", param->scaler_en_1);
			break;
		case SCALER_SENSOR_A_WIDTH_1:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorA_width_1);
			aw_logd("sclr_sensorA_w %u", param->dma_merge_scaler_sensorA_width_1);
			break;
		case SCALER_SENSOR_A_HEIGHT_1:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorA_height_1);
			aw_logd("sclr_sensorA_h %u", param->dma_merge_scaler_sensorA_height_1);
			break;
		case SCALER_SENSOR_B_WIDTH_1:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorB_width_1);
			aw_logd("sclr_sensorB_w %u", param->dma_merge_scaler_sensorB_width_1);
			break;
		case SCALER_SENSOR_B_HEIGHT_1:
			sscanf(value, "%32u", &param->dma_merge_scaler_sensorB_height_1);
			aw_logd("sclr_sensorB_h %u", param->dma_merge_scaler_sensorB_height_1);
			break;

		case LOOP_CNT:
			sscanf(value, "%32u", &param->loop_cnt);
			aw_logd("loop_cnt %u", param->loop_cnt);
			break;
		case LOOP_INTERVAL:
			sscanf(value, "%32u", &param->loop_interval);
			aw_logd("loop_interval %u", param->loop_interval);
			break;
		case ENABLE_PDET:
			sscanf(value, "%32u", &param->enable_pdet);
			aw_logd("enable_pdet %u", param->enable_pdet);
			break;
		case ENABLE_TDM_SPDN:
			sscanf(value, "%32u", &param->tdm_spdn_en);
			aw_logd("tdm_spdn_en %u", param->tdm_spdn_en);
			break;
		case TDM_SPDN_VAILD_NUM:
			sscanf(value, "%32u", &param->tdm_spdn_vaild_num);
			aw_logd("tdm_spdn_vaild_num %u", param->tdm_spdn_vaild_num);
			break;
		case TDM_SPDN_INVAILD_NUM:
			sscanf(value, "%32u", &param->tdm_spdn_invaild_num);
			aw_logd("tdm_spdn_invaild_num %u", param->tdm_spdn_invaild_num);
			break;
		case INVALID:
		default:
			aw_logd("unknowed argument :  %s\n", argument);
			break;
	}
}

int rt_is_format422(rt_pixelformat_type  pixelformat)
{
	if (pixelformat >= RT_PIXEL_YUV422SP && pixelformat <= RT_PIXEL_VYUY422)
		return 1;
	else
		return 0;
}

int rt_cal_input_buffer_size(int w, int h, rt_pixelformat_type  pixelformat, int read_file)
{
	int buf_size = w*h*3/2;
	int y_stride		   = 0;
	int yc_stride		   = 0;
	int pic_width_32align      = rt_ALIGN_XXB(32, w);
	int pic_width_16align      = rt_ALIGN_XXB(16, w);
	int pic_height_16align     = rt_ALIGN_XXB(16, h);

	if (pixelformat == RT_PIXEL_LBC_25X || pixelformat == RT_PIXEL_LBC_2X) {

		if (pixelformat == RT_PIXEL_LBC_2X) {
			y_stride       = ((LBC_2X_COM_RATIO_EVEN * pic_width_32align * LBC_BIT_DEPTH / 1000 + 511) & (~511)) >> 3;
			yc_stride      = ((LBC_2X_COM_RATIO_ODD * pic_width_32align * LBC_BIT_DEPTH / 500 + 511) & (~511)) >> 3;
		} else if (pixelformat == RT_PIXEL_LBC_25X) {
			y_stride       = ((LBC_2_5X_COM_RATIO_EVEN * pic_width_32align * LBC_BIT_DEPTH / 1000 + 511) & (~511)) >> 3;
			yc_stride      = ((LBC_2_5X_COM_RATIO_ODD * pic_width_32align * LBC_BIT_DEPTH / 500 + 511) & (~511)) >> 3;
		} else {
			y_stride  = ((pic_width_32align * LBC_BIT_DEPTH + pic_width_32align / 16 * 2 + 511) & (~511)) >> 3;
			yc_stride = ((pic_width_32align * LBC_BIT_DEPTH * 2 + pic_width_32align / 16 * 4 + 511) & (~511)) >> 3;
		}

		buf_size = (y_stride + yc_stride) * pic_height_16align / 2;

		//* add more 1KB to fix ve-lbc-error
		buf_size += LBC_EXT_SIZE;

	} else if (rt_is_format422(pixelformat)) {
		if (read_file) {
			buf_size = w * h * 2;
		} else {
			buf_size = pic_width_16align * pic_height_16align * 2;
			if (pic_width_16align % 64 != 0)
				buf_size += 64;
		}
	} else {//default as yuv420, add other format please additionally add
		if (read_file) {
			buf_size = w * h * 3 / 2;
		} else {
			buf_size = pic_width_16align * pic_height_16align * 3 / 2;
			if (pic_width_16align % 64 != 0)
				buf_size += 64;
		}
	}

	return buf_size;
}

int bmp_32_to_argb8888(unsigned char* imageData, uint32_t* argbData, struct DIBHeader *dibHeader)
{
	int argb_idx = 0, pixel_num = 0;
	int width = dibHeader->width, height = dibHeader->height;
	int rowSize = ((width * dibHeader->bitsPerPixel + 31) / 32) * 4;
	for (int y = height - 1; y >= 0; y--) {
		for (int x = 0; x < width; x++) {
			pixel_num = y * rowSize + x * 4;
			uint8_t b = imageData[pixel_num];
			uint8_t g = imageData[pixel_num + 1];
			uint8_t r = imageData[pixel_num + 2];
			uint8_t a = imageData[pixel_num + 3];
			argbData[argb_idx++] = (a << 24) | (r << 16) | (g << 8) | b;
		}
	}
	return 0;
}

int bmp_24_to_argb8888(unsigned char* imageData, uint32_t* argbData, struct DIBHeader *dibHeader)
{
	int argb_idx = 0, pixel_num = 0;
	int width = dibHeader->width, height = dibHeader->height;
	int rowSize = ((width * dibHeader->bitsPerPixel + 31) / 32) * 4;
	rowSize = ((width * dibHeader->bitsPerPixel + 23) / 24) * 3;
	for (int y = height - 1; y >= 0; y--) {
		for (int x = 0; x < width; x++) {
			pixel_num = y * rowSize + x * 3;
			uint8_t b = imageData[pixel_num];
			uint8_t g = imageData[pixel_num + 1];
			uint8_t r = imageData[pixel_num + 2];
			argbData[argb_idx++] = (0xFF << 24) | (r << 16) | (g << 8) | b;
		}
	}
	return 0;
}

int bmp_32_to_argb1555(unsigned char* imageData, uint16_t *argbData, struct DIBHeader *dibHeader)
{
	int argb_idx = 0, pixel_num = 0;
	int width = dibHeader->width, height = dibHeader->height;
	int rowSize = ((width * dibHeader->bitsPerPixel + 31) / 32) * 4;
	for (int y = height - 1; y >= 0; y--) {
		for (int x = 0; x < width; x++) {
			pixel_num = y * rowSize + x * 4;
			uint8_t b = imageData[pixel_num] >> 3;
			uint8_t g = imageData[pixel_num + 1] >> 3;
			uint8_t r = imageData[pixel_num + 2] >> 3;
			uint8_t a = (imageData[pixel_num + 3] >= 128) ? 1 : 0;
			argbData[argb_idx++] = (a << 15) | (r << 10) | (g << 5) | b;
		}
	}
	return 0;
}

int bmp_24_to_argb1555(unsigned char* imageData, uint16_t* argbData, struct DIBHeader *dibHeader, int alpha)
{
	int argb_idx = 0, pixel_num = 0;
	int width = dibHeader->width, height = dibHeader->height;
	int rowSize = ((width * dibHeader->bitsPerPixel + 31) / 32) * 4;
	rowSize = ((width * dibHeader->bitsPerPixel + 23) / 24) * 3;
	for (int y = height - 1; y >= 0; y--) {
		for (int x = 0; x < width; x++) {
			pixel_num = y * rowSize + x * 3;
			uint8_t b = imageData[pixel_num] >> 3;
			uint8_t g = imageData[pixel_num + 1] >> 3;
			uint8_t r = imageData[pixel_num + 2] >> 3;
			argbData[argb_idx++] = (alpha << 15) | (r << 10) | (g << 5) | b;
		}
	}
	return 0;
}

unsigned char *deal_bmp_data(FILE* fd, VideoInputOSD *pOverlayInfo, int index)
{
	struct BMPHeader bmpHeader;
	struct DIBHeader dibHeader;
	int width  = pOverlayInfo->item_info[index].widht;
	int height = pOverlayInfo->item_info[index].height;
	unsigned char* imageData = NULL;
	int argb_size = 0;
	uint32_t* argbData = NULL;
	size_t num = 0;

	num = fread(&bmpHeader, sizeof(struct BMPHeader), 1, fd);
	num = fread(&dibHeader, sizeof(struct DIBHeader), 1, fd);
	if (dibHeader.bitsPerPixel != 32 && dibHeader.bitsPerPixel != 24) {
		aw_logw("not support bitcount %d", dibHeader.bitsPerPixel);
		return NULL;
	}

	width = pOverlayInfo->item_info[index].widht = dibHeader.width;
	height = pOverlayInfo->item_info[index].height = dibHeader.height;
	if (pOverlayInfo->argb_type == VENC_OVERLAY_ARGB8888)
		argb_size = width * height * 4;
	else
		argb_size = width * height * 2;
	aw_logw("The file is a BMP file. width %d height %d argb_type %d\n", width, height, pOverlayInfo->argb_type);
	fseek(fd, bmpHeader.dataOffset, SEEK_SET);
	if (dibHeader.imageSize == 0) {
		if (dibHeader.bitsPerPixel == 32)
			dibHeader.imageSize = width * height * 4;
		else if (dibHeader.bitsPerPixel == 24)
			dibHeader.imageSize = width * height * 3;
	}
	imageData = (unsigned char*)malloc(dibHeader.imageSize);
	if (!imageData) {
		aw_loge("malloc imageData failed!");
		goto _err0;
	}

	num = fread(imageData, dibHeader.imageSize, 1, fd);
	aw_logd("fileSize %d dataOffset %d", bmpHeader.fileSize, bmpHeader.dataOffset);
	aw_logd("argb_size %d imageSize %d width %d height %d\n", argb_size,\
		dibHeader.imageSize, width, height);
	aw_logd("bitsPerPixel %d compression %d\n", dibHeader.bitsPerPixel, dibHeader.compression);
	argbData = (uint32_t *)malloc(argb_size);
	if (!argbData) {
		aw_loge("malloc argbData failed!");
		goto _err1;
	}
	if (dibHeader.bitsPerPixel == 32) {
		if (pOverlayInfo->argb_type == VENC_OVERLAY_ARGB8888)
			bmp_32_to_argb8888(imageData, argbData, &dibHeader);
		else if (pOverlayInfo->argb_type == VENC_OVERLAY_ARGB1555) {
			uint16_t *argbData_1555 = (uint16_t *)argbData;
			bmp_32_to_argb1555(imageData, argbData_1555, &dibHeader);
		}
		else
			aw_loge("not support %d", pOverlayInfo->argb_type);
	} else if (dibHeader.bitsPerPixel == 24) {
		if (pOverlayInfo->argb_type == VENC_OVERLAY_ARGB8888)
			bmp_24_to_argb8888(imageData, argbData, &dibHeader);
		else if (pOverlayInfo->argb_type == VENC_OVERLAY_ARGB1555) {
			uint16_t *argbData_1555 = (uint16_t *)argbData;
			bmp_24_to_argb1555(imageData, argbData_1555, &dibHeader, 1);
		}
		else
			aw_loge("not support %d", pOverlayInfo->argb_type);
	} else {
		aw_logw("Unsupported image data format\n");
	}
#if 0//for debug save argb data.
	FILE *argbFile = fopen("output.argb", "wb");
	if (!argbFile) {
		aw_loge("Failed to create output file\n");
		return -1;
	}

	fwrite(argbData, argb_size, 1, argbFile);
	fclose(argbFile);
#endif
	free(imageData);
	return (unsigned char *)argbData;

_err1:
	if (imageData)
	{
		free(imageData);
		imageData = NULL;
	}
_err0:
	return NULL;
}

void init_motion_search_param(VencMotionSearchParam *motion_search_param, int use_default_cfg_en)
{
	if (NULL == motion_search_param) {
		aw_loge("fatal error! invalid input params!\n");
		return;
	}
	memset(motion_search_param, 0, sizeof(VencMotionSearchParam));
	if (use_default_cfg_en) {
		motion_search_param->en_motion_search = 1;
		motion_search_param->update_interval = 0; // default:0 means 1fps, only update if(frame_idx % interval == 0)
		motion_search_param->dis_default_para = 0;
		aw_logd("motion search use default param\n");
	} else {
		motion_search_param->en_motion_search = 1;
		motion_search_param->update_interval = 0; // default:0 means 1fps, only update if(frame_idx % interval == 0)
		motion_search_param->dis_default_para = 1;
		motion_search_param->hor_region_num = MOTION_SEARCH_HOR_NUM;
		motion_search_param->ver_region_num = MOTION_SEARCH_VER_NUM;
		motion_search_param->en_check_mv = 0;
		motion_search_param->en_check_mad = 1;
		motion_search_param->en_morpholog = 0;
		motion_search_param->large_mv_th = 20;
		motion_search_param->large_mad_th = 20;
		motion_search_param->background_weight = 0;
		motion_search_param->large_mv_ratio_th = 12.0f;
		motion_search_param->non_zero_mv_ratio_th = 20.0f;
		motion_search_param->large_mad_ratio_th = 10.0f;
	}
	return ;
}

int kernel_fwrite(const char *fmt, ...)
{
	FILE * stream = NULL;
	va_list ap;

	stream = fopen("/dev/kmsg", "w");
	if (!stream) {
		fprintf(stderr, "Cannot open:/dev/kmsg\n");
		return -EINVAL;
	}

	va_start(ap, fmt);
	if (vfprintf(stream, fmt, ap) == -1) {
		fprintf(stderr, "[err] vfprintf %s, ret = %d\n", fmt, errno);
		fclose(stream);
		return -EINVAL;
	}
	va_end(ap);

	fclose(stream);

	return 0;
}
int rt_ALIGN_XXB(int align, int src_value)
{
	if(align <= 0 || src_value <= 0)
	{
		aw_loge("param error: align = %d, src_value = %d\n", align, src_value);
		return -1;
	}

	while((src_value%align) != 0)
		src_value++;

	return src_value;
}

uint64_t get_cur_time_us()
{
    uint64_t curr;
    struct timespec t;

    memset(&t, 0, sizeof(struct timespec));
    t.tv_sec = t.tv_nsec = 0;
    clock_gettime(CLOCK_MONOTONIC, &t);
    curr = ((uint64_t)(t.tv_sec)*1000000000LL + t.tv_nsec)/1000LL;
    return curr;
}
int64_t get_timeofday(void)
{
    struct timeval tv;
    int64_t time;

    memset(&tv, 0, sizeof(struct timeval));
    gettimeofday(&tv,NULL);
    time = tv.tv_sec*1000000 + tv.tv_usec;
    return time;
}

