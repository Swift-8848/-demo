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

#define LOG_TAG "demo_pdet"

#include <linux/videodev2.h>
#include <media/sunxi_camera_v2.h>

#include <ion_mem_alloc.h>
#include "rt_aiservice_pdet.h"
#include "rt_de_hw_scale.h"

#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "rt_motion_pdet.h"
#include "rt_motion_detect_common.h"
#include "aw_log.h"

//#include <linux/rpbuf.h>
#define OUT_PUT_FILE_2 "/tmp"
#define TEST_YUV_RESET_SIZE 0

#define PDET_INPUT_W (320)
#define PDET_INPUT_H (192)
#define PDET_INPUT_C (3)
#define PDET_RUN_INTV (5)

// #define DEBUG_PRINT_PDET_RUN_FIRST_TIME

static int max_bitstream_count = SAVE_BITSTREAM_COUNT;
FILE *out_file_0 = NULL;

static unsigned int getSysTickMs()
{
    unsigned int ms = 0;
    struct timeval tv;
    gettimeofday(&tv,NULL);
    ms = tv.tv_sec*1000 + tv.tv_usec/1000;
    return ms;
}


static demo_video_param mparam;
static struct SunxiMemOpsS *pMemops;

static int ion_memory_request(void **vir_addr, unsigned int mem_size)
{
	int fd = -1, ret = 0;
	pMemops = GetMemAdapterOpsS();
	ret = SunxiMemOpen(pMemops);
	if (ret < 0) {
		printf("%s(%d): ION Open failed\n", __func__, __LINE__);
		return ret;
	}

	*vir_addr = SunxiMemPalloc(pMemops, mem_size);
	if (*vir_addr == NULL) {
		printf("%s(%d): ION Malloc failed\n", __func__, __LINE__);
		return -1;
	}

	fd = SunxiMemGetBufferFd(pMemops, *vir_addr);
	if (fd < 0) {
		printf("%s(%d): ION get dmabuf-fd failed\n", __func__, __LINE__);
		return -1;
	}
	printf("%s(%d): ION_IOC_ALLOC succes, dmabuf-fd = %d, size = %d\n",
				__func__, __LINE__, fd, mem_size);

	return fd;
}

static void ion_memory_release(void *virt_addr)
{
	SunxiMemPfree(pMemops, virt_addr);
	SunxiMemClose(pMemops);
}

static void ion_flush_cache(void *virt_addr, unsigned int mem_size)
{
	printf("IonFlushCache!\n");
	SunxiMemFlushCache(pMemops, virt_addr, mem_size);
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

int main(int argc, char** argv)
{
	demo_SetLogLevel(AW_LOG_LEVEL_WARN);
	kernel_fwrite("dmesg: demo_pdet test start!\n");
	aw_logw("pdet test start, time: %lld\n", get_cur_time_us());
	int i = 0;
	int ret = 0;
	int channelId_0 = 0;
	unsigned int tm0 = 0, tm1 = 0;

	memset(&mparam, 0, sizeof(demo_video_param));
	mparam.c0_encoder_format = -1;
	mparam.pixelformat = RT_PIXEL_NUM;
	mparam.use_vipp_num = 4;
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
	config_0.bitrate    = mparam.c0_bitrate/1024; //* kb
	config_0.encodeType = mparam.c0_encoder_format;
	config_0.fps		= 15;
	config_0.dst_fps	= 15;

	tm0 = getSysTickMs();
	SampleDewbInfo mDewbInfo;
	memset(&mDewbInfo, 0, sizeof(SampleDewbInfo));
	mDewbInfo.mInputInfo.mWidth = config_0.width;
	mDewbInfo.mInputInfo.mHeight = config_0.height;
	mDewbInfo.mOutputInfo.mWidth = PDET_INPUT_W;
	mDewbInfo.mOutputInfo.mHeight = PDET_INPUT_H;

	tm1 = getSysTickMs();

	tm0 = getSysTickMs();
	SamplePdetInfo mPdetInfo;
	memset(&mPdetInfo, 0, sizeof(SamplePdetInfo));
	mPdetInfo.pdet_conf_thres = 0.3;
	mPdetInfo.pdet_input_w = PDET_INPUT_W;
	mPdetInfo.pdet_input_h = PDET_INPUT_H;
	mPdetInfo.pdet_input_c = PDET_INPUT_C;

	tm1 = getSysTickMs();


	AWVideoInput_Init();
	if(AWVideoInput_Configure(channelId_0, &config_0))
	{
		aw_loge("config err, exit!");
		goto _exit1;
	}

	AWVideoInput_Start(channelId_0, 1);

	MotionPdetParam *pMotionPdetParam = (MotionPdetParam *)malloc(sizeof(MotionPdetParam));
	MotionDetectContext *pMotionDetectContext = &pMotionPdetParam->mMotionDetectContext;

	pMotionPdetParam->pDewbInfo = &mDewbInfo;
	pMotionPdetParam->pPdetInfo = &mPdetInfo;

	pMotionDetectContext->mMdStaCfg.nPicWidth = rt_ALIGN_XXB(16, config_0.width);
	pMotionDetectContext->mMdStaCfg.nPicStride = rt_ALIGN_XXB(16, config_0.width);
	pMotionDetectContext->mMdStaCfg.nPicHeight = rt_ALIGN_XXB(16, config_0.height);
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

	if (runPdet(channelId_0, &config_0, pMotionPdetParam) != 0) {
		goto _exit1;
	}

	AWVideoInput_Start(channelId_0, 0);

_exit1:
	motion_pdet_deinit(pMotionPdetParam);

	exit_demo();

	return 0;
}

