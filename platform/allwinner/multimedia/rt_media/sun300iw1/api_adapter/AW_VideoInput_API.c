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
#include <unistd.h>
#include <sys/ioctl.h>
//out/v853-perf1/compile_dir/target/linux-v853-perf1/linux-4.9.191/user_headers/include/asm-generic/ioctl.h
//                                                   linux-4.9.191 -> lichee/linux-4.9/
//glibc headers will include "user_headers/include/asm-generic/ioctl.h",
//but musl don't, musl will define _IOC/_IOWR self, and will lead to redefinition conflicts.
#ifndef _ASM_GENERIC_IOCTL_H

#ifdef _IOC
#undef _IOC
#endif
#ifdef _IO
#undef _IO
#endif
#ifdef _IOR
#undef _IOR
#endif
#ifdef _IOW
#undef _IOW
#endif
#ifdef _IOWR
#undef _IOWR
#endif

#endif //!_ASM_GENERIC_IOCTL_H

#include <linux/ioctl.h>

#include <sys/mman.h>
#include <sys/types.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/genetlink.h>

#include <flash_app/uapi_isp_param.h>
#include <media/vin_video_base.h>

#include <ion_mem_alloc.h>

#define LOG_TAG "aw_video02"
#include "AW_VideoInput_API.h"
#include "aw_util.h"
#include "aw_message_queue.h"
#if RT_MEDIA_SUPPORT_VENC_PARAM_DEBUG
#include "aw_config_param_parser.h"
#endif
#include "aw_common_isp.h"
#include "aw_tdm_raw_process.h"
#include "awrt_log.h"

#if 0
#define PTHREAD_MUTEX_LOCK(x) do {\
	aw_logw("lock mutex %p %s %d\n", x, __FUNCTION__, __LINE__);\
	pthread_mutex_lock(x);\
} while(0);
#else
#define PTHREAD_MUTEX_LOCK(x) pthread_mutex_lock(x)
#endif

#if 0
#define PTHREAD_MUTEX_UNLOCK(x) do {\
	aw_logw("unlock mutex %p %s %d", x, __FUNCTION__, __LINE__);\
	pthread_mutex_unlock(x);\
} while(0);
#else
#define PTHREAD_MUTEX_UNLOCK(x) pthread_mutex_unlock(x)
#endif
#if 0
#define ioctl_lock(dev_fd, cmd, arg, mutex) do {\
	aw_logw("lock mutex %p %s %d\n", mutex, __FUNCTION__, __LINE__);\
	pthread_mutex_lock(mutex);\
	if (ioctl(dev_fd, cmd, arg) != 0) {\
		aw_logw("unlock mutex %p %s %d", mutex, __FUNCTION__, __LINE__);\
		pthread_mutex_unlock(mutex);\
		aw_loge("ioctl %d failed!", cmd);\
		return -1;\
	}\
	aw_logw("unlock mutex %p %s %d", mutex, __FUNCTION__, __LINE__);\
	pthread_mutex_unlock(mutex);\
} while(0);
#else
#define ioctl_lock(dev_fd, cmd, arg, mutex) do {\
	pthread_mutex_lock(mutex);\
	if (ioctl(dev_fd, cmd, arg) != 0) {\
		pthread_mutex_unlock(mutex);\
		aw_loge("ioctl %d failed!", cmd);\
		return -1;\
	}\
	pthread_mutex_unlock(mutex);\
} while(0);
#endif

#define TMP_BUFFER_SIZE (4*256*1024)

#define RT_MEDIA_DEV_NAME ("/dev/rt-media")

#define MAX_SPS_PPS_SIZE (256)

#ifdef DEBUG_VIDEO
#define NOT_EXIT_WHEN_TIMEOUT
#endif

#define SEI_RTMEDIA_CHN_FILE "/tmp/sei_rtmedia_chn"

typedef enum AWVideoInput_Cmd
{
	VIDEO_INPUT_CMD_EXIT       = 0,
	VIDEO_INPUT_CMD_PAUSE      = 1,
	VIDEO_INPUT_CMD_EXCUTING   = 2,
}AWVideoInput_Cmd;

typedef enum AWRTCommonMsgType
{
	AWRTCommonMstType_Exit = 0,
	AWRTCommonMstType_SetState = 1,
}AWRTCommonMsgType;

typedef enum AWRTCommonState
{
	AWRTCommonState_Invalid = 0,
	AWRTCommonState_Idle = 1,
	AWRTCommonState_Executing = 2,
	AWRTCommonState_Pause = 3,
} AWRTCommonState;

//#define SEM_WAIT_REPLY_NUM (VIDEO_INPUT_CMD_EXCUTING + 1)

typedef struct vbv_buffer_info
{
	int            share_fd;
	int            fd;
	int            bInit;
	unsigned char* virBuf;
	int            size;
	int            handle;
}vbv_buffer_info;

typedef struct encoder_yuv_buf_info {
	unsigned char* phy_addr;
	unsigned char* vir_addr;
	int buf_size;
	int bInit_flag;
} encoder_yuv_buf_info;


typedef struct yuv_fd_info {
	int bset; //1: used to set fd and virBuf, 0: not used.
	int yuv_fd;
	unsigned char* virBuf;
	int            size;
} yuv_fd_info;

typedef struct AWChannel_cxt
{
	int                id;
	int                dev_fd;
	AWVideoInput_State state;
	VideoInputConfig   config;
	Video_Input_cb     callback;
	Channel_Thread_exit thread_exit_cb;
	AWVideoInputCallbackType mCallback;
	void* mpAppData;
	AWTdmBufferDoneCallback mTdmBufDoneCallback;
	pthread_t          thread;
	int                bThread_create_flag; ///< indicate if ChannelThread() has been created.
	vbv_buffer_info    vbv_buffer;
	sps_pps_data_info  sps_pps_data;
	pthread_mutex_t    mutex; //protect ioctl of cur_channel_cxt->dev_fd.
	pthread_mutex_t    ApiLock; //protect api calling.
	unsigned char*     tmp_buf;
	int                tmp_buf_size;
	catch_jpeg_config  jpeg_config;
	uint64_t 		   pre_pts;
	AwRtMessageQueue*	   mq;
	//sem_t              reply_sem[SEM_WAIT_REPLY_NUM];
	int mSockFd;
	unsigned int mSrcNLPortId; //netlink port id of AWChannel_cxt self. we set it to differentiate it from other AWChannel_cxts.
	encoder_yuv_buf_info enc_yuv_buf_info; //for OUTPUT_MODE_ENCODE_FILE_YUV or OUTPUT_MODE_ENCODE_OUTSIDE_YUV.
	//struct SunxiMemOpsS *memops;

	VideoInputOSD  video_osd_info;
	int            video_osd_need_process_flag; //indicate when AWVideoInput_Start(), process osd setting.
	VencVbrParam vbr_param;
	int demo_wait_csi_ready;
	WbYuvFuncInfo *p_wbyuv_info;
	int b_insert_sps_pps;
	int nVinBufnum; //decided by CONFIG_YUV_BUF_NUM or config.vin_buf_num. (not consider config.share_buf_num)
	yuv_fd_info *s_yuv_fd; //elem number is equal to nVinBufnum, not equal to [CONFIG_YUV_BUF_NUM].

	/*pthread_t GENL_thread;
	int bGENL_thread_create_flag;
	int GENL_thread_exit_flag;*/

	int enable_tdm_raw;
	int start_process_tdm_buf;
	pthread_t TdmRaw_thread;
	int bTdmRaw_thread_create_flag;
	int TdmRaw_thread_exit_flag;
	int bTdmRawProcess_thread_flag;
	unsigned int config_done;
	pthread_t TdmRawProcess_thread;

	pthread_t SeiDetectShellSet_thread;
	AwRtMessageQueue *pSeiMsgQueue;
	AWRTCommonState eSeiDetectShellSetThreadState;
	RT_VENC_SEI_ATTR stRtVencSeiAttr;
	AWVideoInput_SeiAttr stSeiAttr;

	//debug
	int nMaxStreamSize;
} AWChannel_cxt;


typedef struct AWVideoInput_cxt
{
	AWChannel_cxt channel_cxt[VIDEO_INPUT_CHANNEL_NUM];
	int valid_channel_num;
	//int ion_fd;
	struct SunxiMemOpsS *memops;
	unsigned short mGENLFamilyId; //generic netlink family id
	int nDevFd;
}AWVideoInput_cxt;

/*******************isp to flash**************************/
#define ISP0_PARAM_OFFSET 256  /*256 ~ 264 sector 3.5k*/
#define ISP1_PARAM_OFFSET 264  /*264 ~ 272 sector 3.5k*/

#define GENL_MSG_GET_WAIT_MAX_TIME_MS		(200)
#define GENL_MSG_CHECK_MAX_INTERVAL_US		(1*1000*1000)
#define GENL_MSG_CHECK_MAX_CNT			(10)

static AWVideoInput_cxt* g_videoInput_cxt = NULL;
AWRT_LOG_LEVEL_TYPE gAWRTGlobalLogLevel = AWRT_LOG_LEVEL_WARN;

int AWVideoInput_DeInit(void);

void *ChannelThread(void *param);
//void* GENLRecvThread(void *param);
void *TdmRawThread(void *param);
static void *SeiDetectShellSetThread(void *param);

int isp_config_to_flash(void);

static int aw_ion_mmap(int buf_fd, size_t len, unsigned char **pVirAddr)
{
    /* mmap to user */
    *pVirAddr = mmap(NULL, len, \
        PROT_READ|PROT_WRITE, MAP_SHARED, buf_fd, 0);
    if(MAP_FAILED == pVirAddr)
    {
    	printf("mmap failed\n");
        aw_loge("CdcIonMmap failed: %s\n", strerror(errno));
        return -errno;
    }

    return 0;
}

static int aw_ion_unmap(size_t len, unsigned char *pVirAddr)
{
    int ret;
    ret = munmap((void*)pVirAddr, len);
    if(ret)
    {
        aw_loge("aw_ion_unmap failed: %s, addr = %p\n", strerror(errno), pVirAddr);
        return -errno;
    }

    return 0;
}


static int callback_stream_data(AWChannel_cxt* channel_cxt, STREAM_DATA_INFO* stream_data)
{
	AWVideoInput_StreamInfo s_stream_info;
    memset(&s_stream_info, 0, sizeof(s_stream_info));
	unsigned char* vbv_start_buf = channel_cxt->vbv_buffer.virBuf;
	if(stream_data->keyframe_flag == 1)
	{
		aw_logv("stream: data = %p, %p, %p; size = %d, %d, %d; offset = %d, %d, %d, kf = %d, sizeof = %d",
				stream_data->data0, stream_data->data1, stream_data->data2,
				stream_data->size0, stream_data->size1, stream_data->size2,
				stream_data->offset0, stream_data->offset1, stream_data->offset2,
				stream_data->keyframe_flag, sizeof(STREAM_DATA_INFO));
	}
	if (channel_cxt->nMaxStreamSize < (stream_data->size0 + stream_data->size1 + stream_data->size2))
	{
		channel_cxt->nMaxStreamSize = stream_data->size0 + stream_data->size1 + stream_data->size2;
		aw_logd("awChn[%d] encType:%d, encframeSize[%dx%d->%dx%d], max stream size:[%d]bytes", channel_cxt->id,
			channel_cxt->config.encodeType, channel_cxt->config.width, channel_cxt->config.height, channel_cxt->config.dst_width,
			channel_cxt->config.dst_height, channel_cxt->nMaxStreamSize);
	}
	//* keyframe and buf ring case
	if(stream_data->keyframe_flag == 1
	   && (channel_cxt->config.encodeType == RT_VENC_CODEC_H264 || channel_cxt->config.encodeType == RT_VENC_CODEC_H265)
	   && channel_cxt->sps_pps_data.bInit == 1 && channel_cxt->b_insert_sps_pps)
		s_stream_info.b_insert_sps_pps = 1;
	else
		s_stream_info.b_insert_sps_pps = 0;

	//s_stream_info.pts = (uint64_t)stream_data->tv.tv_sec*1000000 + (uint64_t)stream_data->tv.tv_usec;
	s_stream_info.pts = stream_data->pts;
    if(stream_data->size0 > 0)
    {
    	s_stream_info.data0 = vbv_start_buf + stream_data->offset0;
    	s_stream_info.size0 = stream_data->size0;
    }
    else
    {
        aw_loge("fatal error! why size0 is 0?");
    }
    if(stream_data->size1 > 0)
    {
    	s_stream_info.data1 = vbv_start_buf + stream_data->offset1;
    	s_stream_info.size1 = stream_data->size1;
    }
    if(stream_data->size2 > 0)
    {
    	s_stream_info.data2 = vbv_start_buf + stream_data->offset2;
    	s_stream_info.size2 = stream_data->size2;
    }
	s_stream_info.sps_pps_buf = channel_cxt->sps_pps_data.buf;
	s_stream_info.sps_pps_size = channel_cxt->sps_pps_data.size;
	s_stream_info.keyframe_flag = stream_data->keyframe_flag;
	//s_stream_info.stream_data = stream_data;
	s_stream_info.id = stream_data->id;
	s_stream_info.nDataNum = stream_data->nDataNum;
	memcpy(s_stream_info.stPackInfo, stream_data->stPackInfo, sizeof(s_stream_info.stPackInfo));
	s_stream_info.exposureTime = stream_data->exposureTime;
	s_stream_info.channel_id = channel_cxt->id;
	//* callback to caller
	if (channel_cxt->callback) {
		channel_cxt->callback(&s_stream_info);
	} else {
		aw_logw("Be careful! AWChn[%d] not register Video_Input_cb callback", channel_cxt->id);
	}

	return 0;
}

static int get_sps_pps_data(AWChannel_cxt* channel_cxt)
{
	int size = 0;
	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_STREAM_HEADER_SIZE, &size, &channel_cxt->mutex);
	aw_logv("get stream header size = %d\n",size);

	if(size <= 0 || size > MAX_SPS_PPS_SIZE)
	{
		aw_loge("size of sps_pps_data is error: %d\n",size);
		return -1;
	}

	if(channel_cxt->sps_pps_data.buf)
		free(channel_cxt->sps_pps_data.buf);

	channel_cxt->sps_pps_data.size = size;
	channel_cxt->sps_pps_data.buf  = (unsigned char*)malloc(size);
	memset(channel_cxt->sps_pps_data.buf, 0, size);
	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_STREAM_HEADER_DATA, channel_cxt->sps_pps_data.buf,
		&channel_cxt->mutex);
	aw_logd("get stream data = %x %x %x %x %x %x\n",
	        channel_cxt->sps_pps_data.buf[0],
	        channel_cxt->sps_pps_data.buf[1],
	        channel_cxt->sps_pps_data.buf[2],
	        channel_cxt->sps_pps_data.buf[3],
	        channel_cxt->sps_pps_data.buf[4],
	        channel_cxt->sps_pps_data.buf[5]);
	channel_cxt->sps_pps_data.bInit = 1;

	return 0;
}

static int init_vbv_buffer(AWChannel_cxt* channel_cxt)
{
	int ret = 0;

	KERNEL_VBV_BUFFER_INFO kernel_vbv_buf;
	memset(&kernel_vbv_buf, 0, sizeof(KERNEL_VBV_BUFFER_INFO));
	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_VBV_BUFFER_INFO, &kernel_vbv_buf, &channel_cxt->mutex);
	channel_cxt->vbv_buffer.bInit     = 1;
	channel_cxt->vbv_buffer.size      = kernel_vbv_buf.size;
	channel_cxt->vbv_buffer.share_fd = kernel_vbv_buf.share_fd;

	ret = aw_ion_mmap(channel_cxt->vbv_buffer.share_fd,
	            channel_cxt->vbv_buffer.size,
	            &channel_cxt->vbv_buffer.virBuf);
	aw_logd("ret %d mmap: virBuf = %p, share_fd = %d",
	         ret, channel_cxt->vbv_buffer.virBuf,
	         channel_cxt->vbv_buffer.share_fd);

	aw_logv("init vbv_buffer: share_fd = %d, handle = %d, virBuf = %p, fd = %d\n",
	         channel_cxt->vbv_buffer.share_fd, channel_cxt->vbv_buffer.handle,
	         channel_cxt->vbv_buffer.virBuf, channel_cxt->vbv_buffer.fd);
	return 0;
}

static void destroy_vbv_buffer(vbv_buffer_info* vbv_buf_info)
{
	int ret;
	aw_ion_unmap(vbv_buf_info->size, vbv_buf_info->virBuf);
	ret = close(vbv_buf_info->share_fd);
	if (ret != 0) {
		aw_loge("fatal error! close vbv fd[%d] fail[%d-%d-%s]", vbv_buf_info->share_fd, ret, errno, strerror(errno));
	}

	aw_logd("cclose the share fd = %d, fd = %d", vbv_buf_info->share_fd, vbv_buf_info->fd);

	vbv_buf_info->virBuf = NULL;
	vbv_buf_info->bInit  = 0;
}

static void destroy_yuv_buffer(yuv_fd_info* yuv_buf_info)
{
	int ret;
	if (yuv_buf_info->bset) {
		aw_ion_unmap(yuv_buf_info->size, yuv_buf_info->virBuf);
		ret = close(yuv_buf_info->yuv_fd);
		if (ret != 0) {
			aw_loge("fatal error! close yuv fd[%d] fail[%d-%d-%s]", yuv_buf_info->yuv_fd, ret, errno, strerror(errno));
		}
		aw_logd("close the share fd = %d virBuf %p", yuv_buf_info->yuv_fd, yuv_buf_info->virBuf);

		yuv_buf_info->yuv_fd = -1;
		yuv_buf_info->virBuf = NULL;
		yuv_buf_info->size = 0;
		yuv_buf_info->bset  = 0;
	}
}

static int delay_setup_osd_info(AWChannel_cxt* channel_cxt, VideoInputOSD *src_osd)
{
	int i = 0;
	VideoInputOSD* dst_osd = &channel_cxt->video_osd_info;

	aw_logv("osd_num = %d", src_osd->osd_num);

	for(i = 0; i < dst_osd->osd_num; i++)
	{
		if(dst_osd->item_info[i].data_buf)
		{
			free(dst_osd->item_info[i].data_buf);
			dst_osd->item_info[i].data_buf = NULL;
		}
	}

	for(i = 0; i < src_osd->osd_num; i++)
	{
		dst_osd->item_info[i].start_x   = src_osd->item_info[i].start_x;
		dst_osd->item_info[i].start_y   = src_osd->item_info[i].start_y;
		dst_osd->item_info[i].widht     = src_osd->item_info[i].widht;
		dst_osd->item_info[i].height    = src_osd->item_info[i].height;
		dst_osd->item_info[i].data_size = src_osd->item_info[i].data_size;
		dst_osd->item_info[i].osd_type  = src_osd->item_info[i].osd_type;
		memcpy(&dst_osd->item_info[i].cover_yuv, &src_osd->item_info[i].cover_yuv, sizeof(VencOverlayCoverYuvS));

		dst_osd->item_info[i].data_buf = malloc(dst_osd->item_info[i].data_size);
		if(dst_osd->item_info[i].data_buf == NULL)
		{
			aw_loge("malloc failed, size = %d", dst_osd->item_info[i].data_size);
			return -1;
		}
		memcpy(dst_osd->item_info[i].data_buf, src_osd->item_info[i].data_buf,
			   dst_osd->item_info[i].data_size);
	}
	dst_osd->osd_num = src_osd->osd_num;
	dst_osd->argb_type = src_osd->argb_type;
	channel_cxt->video_osd_need_process_flag = 1;

	return 0;
}

#define INI_PATH "/tmp/"
static struct tunning_sensor_cfg SensorCfg[VIDEO_INPUT_CHANNEL_NUM];

static int save_ini_tuning_file(AWChannel_cxt* channel_cxt, char *path, int isp_id,int w, int h, int fps, int wdr)
{
	char isp_cfg_path[128], command[160];
	struct tunning_ctl_data TunningCtlData;
	int status = 0;

	if (strcmp(path, "")) {
		sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/", path, isp_id, w, h, fps, wdr);
		if (access(isp_cfg_path, F_OK) == 0) {
			sprintf(command, "rm -rf %s", isp_cfg_path);
			status = system(command);
		}
		sprintf(command, "mkdir %s", isp_cfg_path);
		status = system(command);

		TunningCtlData.cfg_id = ISP_CTRL_GET_ISP_PARAM;
		sprintf(TunningCtlData.path, "%sisp%d_%d_%d_%d_%d/", path, isp_id, w, h, fps, wdr);
		ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_TUNNING_CTL_DATA, &TunningCtlData,
			&channel_cxt->mutex);
		//log
		sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/LOG/", path, isp_id, w, h, fps, wdr);
		sprintf(command, "mkdir %s", isp_cfg_path);
		status = system(command);
		sprintf(command, "touch %sflag", isp_cfg_path);
		status = system(command);
		sprintf(command, "echo 0 > %sflag", isp_cfg_path);
		status = system(command);

		//3a stat
		sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/3a_stat/", path, isp_id, w, h, fps, wdr);
		sprintf(command, "mkdir %s", isp_cfg_path);
		status = system(command);
		sprintf(command, "touch %sflag", isp_cfg_path);
		status = system(command);
		sprintf(command, "echo 0 > %sflag", isp_cfg_path);
		status = system(command);

		//creat isp_tuning file
		sprintf(command, "touch %sisp_tuning_isp%d", path, isp_id);
		status = system(command);
		sprintf(command, "echo 1 > %sisp_tuning_isp%d", path, isp_id);
		status = system(command);
	} else {
		printf("[ISP_TUNNING]: isp%d sensor path is invalid\n", isp_id);
		return -1;
	}
	return 0;
}

static int load_ini_tuning_file(AWChannel_cxt* channel_cxt, char *path, int isp_id, int w, int h, int fps, int wdr)
{
	int i, ret = 0, encoder_width, encoder_height;
	char isp_cfg_path[160], buf[50], pic_path[128], rdval = 1;
	struct tunning_ctl_data TunningCtlData;
	static unsigned char delay_cnt = 0;
	FILE *fd = NULL;
	int status = 0;
	char *cc = NULL;

	if (strcmp(path, "")) {
		sprintf(isp_cfg_path, "%sisp_tuning_isp%d", path, isp_id);

		fd = fopen(isp_cfg_path, "r");
		if (fd) {
			if (fgets(buf, 50, fd) != NULL) {
				rdval = atoi(buf);
			}
			fclose(fd);
			fd = NULL;
		} else {
			printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
			return ret;
		}

		if (!rdval) {
			//cfg ir colorspace
			TunningCtlData.cfg_id = ISP_CTRL_SET_ISP_PARAM;
			sprintf(TunningCtlData.path, "%sisp%d_%d_%d_%d_%d/", path, isp_id, w, h, fps, wdr);
			ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_TUNNING_CTL_DATA, &TunningCtlData,
				&channel_cxt->mutex);
			//update isp_tuning flag
			sprintf(isp_cfg_path, "echo 1 > %sisp_tuning_isp%d", path, isp_id);
			status = system(isp_cfg_path);
		} else {
			ret = 1;
		}

		//log
		sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/LOG/flag", path, isp_id, w, h, fps, wdr);
		fd = fopen(isp_cfg_path, "r");
		if (fd) {
			if (fgets(buf, 50, fd) != NULL) {
				rdval = atoi(buf);
			}
			fclose(fd);
			fd = NULL;
		} else {
			printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
		}

		if (!rdval) {
			TunningCtlData.cfg_id = ISP_CTRL_GET_LOG;
			sprintf(TunningCtlData.path, "%sisp%d_%d_%d_%d_%d/", path, isp_id, w, h, fps, wdr);
			ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_TUNNING_CTL_DATA, &TunningCtlData,
				&channel_cxt->mutex);
			sprintf(isp_cfg_path, "echo 1 > %sisp%d_%d_%d_%d_%d/LOG/flag", path, isp_id, w, h, fps, wdr);
			status = system(isp_cfg_path);
		}

		//3a_stat
		sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/3a_stat/flag", path, isp_id, w, h, fps, wdr);
		fd = fopen(isp_cfg_path, "r");
		if (fd) {
			if (fgets(buf, 50, fd) != NULL) {
				rdval = atoi(buf);
			}
			fclose(fd);
			fd = NULL;
		} else {
			printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
		}

		if (!rdval) {
			TunningCtlData.cfg_id = ISP_CTRL_GET_3A_STAT;
			sprintf(TunningCtlData.path, "%sisp%d_%d_%d_%d_%d/", path, isp_id, w, h, fps, wdr);
			ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_TUNNING_CTL_DATA, &TunningCtlData,
				&channel_cxt->mutex);
			sprintf(isp_cfg_path, "echo 1 > %sisp%d_%d_%d_%d_%d/3a_stat/flag", path, isp_id, w, h, fps, wdr);
			status = system(isp_cfg_path);
		}

		//encpp
		sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/encpp/encpp_flag", path, isp_id, w, h, fps, wdr);
		if (access(isp_cfg_path, F_OK) == 0) {
			sWbYuvParam WbYuvParam;
			RTVencThumbInfo mThumbInfo;
			memset(&WbYuvParam, 0, sizeof(sWbYuvParam));
			memset(&mThumbInfo, 0, sizeof(RTVencThumbInfo));

			fd = fopen(isp_cfg_path, "r");
			if (fd) {
				cc = fgets(pic_path, 128, fd);
				fclose(fd);
				fd = NULL;
			} else {
				printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
				return ret;
			}
			sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/encpp/encpp_width", path, isp_id, w, h, fps, wdr);
			fd = fopen(isp_cfg_path, "r");
			if (fd) {
				if (fgets(buf, 50, fd) != NULL) {
					WbYuvParam.sWbYuvcrop.nWidth = atoi(buf);
				}
				fclose(fd);
				fd = NULL;
			} else {
				printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
				return ret;
			}
			sprintf(isp_cfg_path, "%sisp%d_%d_%d_%d_%d/encpp/encpp_height", path, isp_id, w, h, fps, wdr);
			fd = fopen(isp_cfg_path, "r");
			if (fd) {
				if (fgets(buf, 50, fd) != NULL) {
					WbYuvParam.sWbYuvcrop.nHeight = atoi(buf);
				}
				fclose(fd);
				fd = NULL;
			} else {
				printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
				return ret;
			}

			if (!channel_cxt->config.dst_width || !channel_cxt->config.dst_height) {
				encoder_width = channel_cxt->config.width;
				encoder_height = channel_cxt->config.height;
			} else {
				encoder_width = channel_cxt->config.dst_width;
				encoder_height = channel_cxt->config.dst_height;
			}
			if (WbYuvParam.sWbYuvcrop.nWidth > encoder_width || WbYuvParam.sWbYuvcrop.nHeight > encoder_height) {
				printf("[ISP_TUNNING]: resolution(%dx%d) > encoder_resolution(%dx%d)! \n", WbYuvParam.sWbYuvcrop.nWidth, WbYuvParam.sWbYuvcrop.nHeight,
					encoder_width, encoder_height);
				return ret;
			}

			WbYuvParam.bEnableWbYuv = 1;
			WbYuvParam.nWbBufferNum = 1;
			WbYuvParam.scalerRatio  = VENC_ISP_SCALER_0;
			if (WbYuvParam.sWbYuvcrop.nWidth == encoder_width && WbYuvParam.sWbYuvcrop.nHeight == encoder_height) {
				WbYuvParam.bEnableCrop = 0;
			} else {
				WbYuvParam.bEnableCrop = 1;
				WbYuvParam.sWbYuvcrop.nTop = (rt_ALIGN_XXB(16, encoder_height)/2 - WbYuvParam.sWbYuvcrop.nHeight/2);
				WbYuvParam.sWbYuvcrop.nLeft = (rt_ALIGN_XXB(16, encoder_width)/2 - WbYuvParam.sWbYuvcrop.nWidth/2);
			}
			int nAlignW = rt_ALIGN_XXB(16, WbYuvParam.sWbYuvcrop.nWidth);
			int nAlignH = rt_ALIGN_XXB(16, WbYuvParam.sWbYuvcrop.nHeight);

			if (channel_cxt->p_wbyuv_info == NULL) {
				channel_cxt->p_wbyuv_info = calloc(1, sizeof(WbYuvFuncInfo));
				memset(channel_cxt->p_wbyuv_info, 0, sizeof(WbYuvFuncInfo));
			}

			if (delay_cnt-- > 0) {
				if (!channel_cxt->p_wbyuv_info->enable_wbyuv || channel_cxt->p_wbyuv_info->yuvSize != nAlignW*nAlignH*3/2) {
					printf("Init encpp cfg(Left=%d, Top=%d, Width=%d, Height=%d)\n", WbYuvParam.sWbYuvcrop.nLeft, WbYuvParam.sWbYuvcrop.nTop, WbYuvParam.sWbYuvcrop.nWidth, WbYuvParam.sWbYuvcrop.nHeight);
					ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_WB_YUV, &WbYuvParam, &channel_cxt->mutex);
					channel_cxt->p_wbyuv_info->enable_wbyuv = 1;
					channel_cxt->p_wbyuv_info->yuvSize = nAlignW*nAlignH*3/2;
					if (channel_cxt->p_wbyuv_info->yuvBuf != NULL)
						free(channel_cxt->p_wbyuv_info->yuvBuf);

					channel_cxt->p_wbyuv_info->yuvBuf = calloc(1, channel_cxt->p_wbyuv_info->yuvSize);
					delay_cnt = 3;//delay 3 frames
				} else {
					mThumbInfo.pThumbBuf    = channel_cxt->p_wbyuv_info->yuvBuf;
					mThumbInfo.nThumbSize   = channel_cxt->p_wbyuv_info->yuvSize;
					mThumbInfo.bWriteToFile = 0;

					ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_WB_YUV, &mThumbInfo,
						&channel_cxt->mutex);
					sprintf(isp_cfg_path, "%s/encpp_frame", pic_path);
					fd = fopen(isp_cfg_path, "w+");
					if (fd) {
						fwrite(channel_cxt->p_wbyuv_info->yuvBuf, 1, channel_cxt->p_wbyuv_info->yuvSize, fd);
						fclose(fd);
						fd = NULL;
					} else {
						printf("[ISP_TUNNING]: %s open failed\n", isp_cfg_path);
						return ret;
					}

					sprintf(isp_cfg_path, "rm %sisp%d_%d_%d_%d_%d/encpp/encpp_flag", path, isp_id, w, h, fps, wdr);
					status = system(isp_cfg_path);
				}
			}
		}
	} else {
		printf("[ISP_TUNNING]: isp%d sensor path is invalid\n", isp_id);
		return ret;
	}
	return ret;
}

static int isp_ini_tuning_run(AWChannel_cxt* channel_cxt)
{
	static unsigned char ch_tuning_en = 0;
	struct tunning_ctl_data TunningCtlData;
	int i, ret = 0, channel_en;

	if (!channel_cxt)
		return 0;
	channel_en = ch_tuning_en & (0x1 << channel_cxt->id);
	if (!channel_en && access(INI_PATH"isp_tuning", F_OK) == 0) {
		if (channel_cxt->id > 3)
			return 0;
		if (SensorCfg[channel_cxt->id].act_fps == 0xffff)
			return 0;

		TunningCtlData.cfg_id = ISP_CTRL_GET_SENSOR_CFG;
		ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_TUNNING_CTL_DATA, &TunningCtlData,
			&channel_cxt->mutex);
		for (i = 0; i < VIDEO_INPUT_CHANNEL_NUM; i++) {
			if (!memcmp(&SensorCfg[i], &TunningCtlData.sensor_cfg, sizeof(struct tunning_sensor_cfg))) {
				printf("[ISP_TUNNING]: ch%d->isp%d has been initialized.\n", channel_cxt->id, TunningCtlData.sensor_cfg.isp_id);
				SensorCfg[channel_cxt->id].act_fps = 0xffff;
				return 0;
			}
		}
		TunningCtlData.cfg_id = ISP_CTRL_RPBUF_INIT;
		ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_TUNNING_CTL_DATA, &TunningCtlData,
			&channel_cxt->mutex);
		ch_tuning_en |= (0x1 << channel_cxt->id);
		SensorCfg[channel_cxt->id] = TunningCtlData.sensor_cfg;
		save_ini_tuning_file(channel_cxt, INI_PATH, TunningCtlData.sensor_cfg.isp_id,TunningCtlData.sensor_cfg.sensor_width,
					TunningCtlData.sensor_cfg.sensor_height, TunningCtlData.sensor_cfg.act_fps, TunningCtlData.sensor_cfg.wdr);
		printf("[ISP_TUNNING]: ch%d->isp%d init ini tuning cfg OK!\n", channel_cxt->id, TunningCtlData.sensor_cfg.isp_id);
	}

	if (channel_en) {
		ret = load_ini_tuning_file(channel_cxt, INI_PATH, TunningCtlData.sensor_cfg.isp_id, TunningCtlData.sensor_cfg.sensor_width,
			TunningCtlData.sensor_cfg.sensor_height, TunningCtlData.sensor_cfg.act_fps, TunningCtlData.sensor_cfg.wdr);
		if (!ret)
			printf("[ISP_TUNNING]: ch%d->isp%d read ini tuning cfg OK!\n", channel_cxt->id, TunningCtlData.sensor_cfg.isp_id);
	}
	return 0;
}

#define RT_MEDIA_SOCKET_MAX_SIZE (1024)
/**
  send GEneric_NetLink_message to kernel. generic netlink family is defined upon NETLINK_GENERIC, user can define many
  different families.

  This function only accepts one NetLink Attribute. But in fact, one GENL message can contain many nla(NetLink Attribute)s.

  @param nSockFd
    client socket file descriptor, it must be created with NETLINK_GENERIC protocol.
  @param genlFamilyId
    generic netlink family id on generic netlink.
  @param nlmsgFlags
    NLM_F_REQUEST, NLM_F_ACK
  @param nlmsgPortId
    sending-client's port id.
  @param genlCmd
    command of generic netlink family
  @param genlVersion
    associated protocol version of the command, same to generic netlink family version.
  @param nlaType,nlaData,nlaDataLen
    netlink attribute of generic netlink family

  @return:
    0: success
   -1: fail
*/
static int awVideoInput_SendGENLMessage(int nSockFd, unsigned short genlFamilyId, unsigned short nlmsgFlags,
					unsigned int nlmsgPortId, unsigned char genlCmd, unsigned char genlVersion,
					unsigned short nlaType, void *nlaData, unsigned short nlaDataLen)
{
	struct sockaddr_nl skDstAddr;
	int rc = 0;
	int ret;

	int nlaAttrSize = NLA_HDRLEN + nlaDataLen;
	int nlaTotalSize = NLA_ALIGN(nlaAttrSize);
	int genlmsg_MsgSize = GENL_HDRLEN + nlaTotalSize;
	int genlmsg_TotalSize = NLMSG_ALIGN(genlmsg_MsgSize);
	int nlmsg_MsgSize = NLMSG_HDRLEN + genlmsg_TotalSize;
	int nlmsg_TotalSize = NLMSG_ALIGN(nlmsg_MsgSize);
	//NLMSG_ALIGN(NLMSG_HDRLEN + NLMSG_ALIGN(GENL_HDRLEN + NLA_ALIGN(NLA_HDRLEN + nlaDataLen)))

	char *buf = malloc(nlmsg_TotalSize);
	if(NULL == buf)
	{
		aw_loge("fatal error! malloc %d bytes fail.", nlmsg_TotalSize);
		return -1;
	}
	memset(buf, 0, nlmsg_TotalSize);
	struct nlmsghdr *nlh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gnlh = NLMSG_DATA(nlh);
	nlh->nlmsg_len = nlmsg_TotalSize;
	nlh->nlmsg_type = genlFamilyId;
	nlh->nlmsg_flags = nlmsgFlags;
	nlh->nlmsg_seq = 0;
	nlh->nlmsg_pid = nlmsgPortId;
	gnlh->cmd = genlCmd;
	gnlh->version = genlVersion;
	struct nlattr *nla =  (struct nlattr *)((char *)gnlh + GENL_HDRLEN);
	nla->nla_type = nlaType;
	nla->nla_len = nlaAttrSize;
	memcpy((char *)nla + NLA_HDRLEN, nlaData, nlaDataLen);

	memset(&skDstAddr, 0, sizeof(skDstAddr));
	skDstAddr.nl_family = AF_NETLINK;
	skDstAddr.nl_pid = 0;
	skDstAddr.nl_groups = 0;

	ret = sendto(nSockFd, buf, nlmsg_TotalSize, 0, (struct sockaddr *)&skDstAddr, sizeof(skDstAddr));
	if(ret < nlmsg_TotalSize)
	{
		aw_loge("fatal error! sendto() not send all data:%d<%d", ret, nlmsg_TotalSize);
		rc = -1;
	}
	free(buf);

	return rc;
}

/**
  try to get generic netlink user-defined family id by family name.

  @return
    family id.
    -1: failure
*/
static unsigned short awVideoInput_GetGENLFamilyId(int nSockFd, unsigned int nNLPortId, char *pFamilyName)
{
	unsigned short genlFamilyId = -1;
	int rc = awVideoInput_SendGENLMessage(nSockFd, GENL_ID_CTRL, NLM_F_REQUEST, nNLPortId, CTRL_CMD_GETFAMILY, 0,
				CTRL_ATTR_FAMILY_NAME, (void *)pFamilyName, strlen(pFamilyName)+1);
	if(rc != 0)
	{
		aw_loge("fatal error! send genl message to get family id fail");
		return -1;
	}
	char *pBuf = (char *)malloc(RT_MEDIA_SOCKET_MAX_SIZE);
	if(NULL == pBuf)
	{
		aw_loge("fatal error! malloc fail!");
		return -1;
	}
	memset(pBuf, 0, RT_MEDIA_SOCKET_MAX_SIZE);
	struct nlmsghdr *nlh;
	struct genlmsghdr *gnlh;
	struct nlattr *nla;
	struct sockaddr_nl skSrcAddr;
	socklen_t addrlen = sizeof(struct sockaddr_nl);
	memset(&skSrcAddr, 0, addrlen);
	int nRespLen = recvfrom(nSockFd, pBuf, RT_MEDIA_SOCKET_MAX_SIZE, 0, (struct sockaddr *)&skSrcAddr, &addrlen);
	if (nRespLen >= 0)
	{
		//aw_logd("receive family info respLen:%d, sockaddr_nl:%d-%d-%d-%d,%d", nRespLen,
		//	skSrcAddr.nl_family, skSrcAddr.nl_pad, skSrcAddr.nl_pid, skSrcAddr.nl_groups, addrlen);
		nlh = (struct nlmsghdr *)pBuf;
		if (nlh->nlmsg_type == NLMSG_ERROR || !NLMSG_OK(nlh, nRespLen))
		{
			aw_loge("fatal error! nlmsg wrong:[%d,%d-%d]", nlh->nlmsg_type, nlh->nlmsg_len, nRespLen);
			if(nlh->nlmsg_type == NLMSG_ERROR)
			{
				struct nlmsgerr *errmsg = NLMSG_DATA(nlh);
				aw_loge("fatal error! nlmsg err:[%d]", errmsg->error);
			}
			genlFamilyId = -1;
		}
		else
		{
			if(GENL_ID_CTRL == nlh->nlmsg_type)
			{
				//ref to ctrl_fill_info() in lichee/linux-4.9/net/netlink/genetlink.c
				unsigned char genlCtrlCmd;
				unsigned char genlCtrlVersion;
				char genlFamilyName[GENL_NAMSIZ];
				unsigned int genlFamilyVersion = 0;
				unsigned int genlFamilyHdrSize = 0;
				unsigned int genlFamilyMaxAttr = 0;

				gnlh = NLMSG_DATA(nlh);
				genlCtrlCmd = gnlh->cmd;
				genlCtrlVersion = gnlh->version;

				nla = (struct nlattr *)((char *)gnlh + GENL_HDRLEN);
				if(CTRL_ATTR_FAMILY_NAME == nla->nla_type)
				{
					if(nla->nla_len - NLA_HDRLEN > GENL_NAMSIZ)
					{
						aw_loge("fatal error! nla wrong:[%d-%d]", nla->nla_type, nla->nla_len);
					}
					memcpy(genlFamilyName, (char *)nla + NLA_HDRLEN, nla->nla_len - NLA_HDRLEN);
				}
				else
				{
					aw_loge("fatal error! nla is not our respect:[%d-%d]", nla->nla_type, nla->nla_len);
				}
				nla = (struct nlattr *)((char *)nla + NLA_ALIGN(nla->nla_len));
				if(CTRL_ATTR_FAMILY_ID == nla->nla_type)
				{
					if(nla->nla_len - NLA_HDRLEN != 2)
					{
						aw_loge("fatal error! nla wrong:[%d-%d]", nla->nla_type, nla->nla_len);
					}
					genlFamilyId = *(unsigned short*)((char *)nla + NLA_HDRLEN);
				}
				else
				{
					aw_loge("fatal error! nla is not our respect:[%d-%d]", nla->nla_type, nla->nla_len);
				}
				nla = (struct nlattr *)((char *)nla + NLA_ALIGN(nla->nla_len));
				if(CTRL_ATTR_VERSION == nla->nla_type)
				{
					if(nla->nla_len - NLA_HDRLEN != 4)
					{
						aw_loge("fatal error! nla wrong:[%d-%d]", nla->nla_type, nla->nla_len);
					}
					genlFamilyVersion = *(unsigned int*)((char *)nla + NLA_HDRLEN);
				}
				else
				{
					aw_loge("fatal error! nla is not our respect:[%d-%d]", nla->nla_type, nla->nla_len);
				}
				nla = (struct nlattr *)((char *)nla + NLA_ALIGN(nla->nla_len));
				if(CTRL_ATTR_HDRSIZE == nla->nla_type)
				{
					if(nla->nla_len - NLA_HDRLEN != 4)
					{
						aw_loge("fatal error! nla wrong:[%d-%d]", nla->nla_type, nla->nla_len);
					}
					genlFamilyHdrSize = *(unsigned int*)((char *)nla + NLA_HDRLEN);
				}
				else
				{
					aw_loge("fatal error! nla is not our respect:[%d-%d]", nla->nla_type, nla->nla_len);
				}
				nla = (struct nlattr *)((char *)nla + NLA_ALIGN(nla->nla_len));
				if(CTRL_ATTR_MAXATTR == nla->nla_type)
				{
					if(nla->nla_len - NLA_HDRLEN != 4)
					{
						aw_loge("fatal error! nla wrong:[%d-%d]", nla->nla_type, nla->nla_len);
					}
					genlFamilyMaxAttr = *(unsigned int*)((char *)nla + NLA_HDRLEN);
				}
				else
				{
					aw_loge("fatal error! nla is not our respect:[%d-%d]", nla->nla_type, nla->nla_len);
				}
				aw_logd("receive ctrl family cmd-version:[%d-%d], parse genlmsg family info:[%s-%d-%d-%d-%d]", genlCtrlCmd, genlCtrlVersion,
					genlFamilyName, genlFamilyId, genlFamilyVersion, genlFamilyHdrSize, genlFamilyMaxAttr);
			}
			else
			{
				aw_loge("fatal error! nlmsg type wrong:[%d]", nlh->nlmsg_type);
				genlFamilyId = -1;
			}
		}
	}
	else
	{
		aw_loge("fatal error! receive response message fail:[%d,%s]", nRespLen, strerror(errno));
		genlFamilyId = -1;
	}
	free(pBuf);
	return genlFamilyId;
}

/**
  every AWChannel_cxt need set its NLPortId to rt_media in kernel, so send channelId to rt_media, rt_media will receive
  channelId and sending socket's portId.

  @return
    0: success
    -1: failure
*/
static int awVideoInput_GENLSocketConnectRtMedia(AWChannel_cxt *pChannel)
{
	int rc = 0;
	int nChannelId = pChannel->id;
	rc = awVideoInput_SendGENLMessage(pChannel->mSockFd, g_videoInput_cxt->mGENLFamilyId, NLM_F_REQUEST | NLM_F_ACK,
									pChannel->mSrcNLPortId, RT_MEDIA_CMD_SEND, RT_MEDIA_GENL_VERSION,
									RT_MEDIA_CMD_ATTR_CHNID, (void *)&nChannelId, sizeof(nChannelId));
	if(rc != 0)
	{
		aw_loge("fatal error! send genl message to trasport channel id fail");
		return -1;
	}
	char *pBuf = (char *)malloc(RT_MEDIA_SOCKET_MAX_SIZE);
	if(NULL == pBuf)
	{
		aw_loge("fatal error! malloc fail!");
		return -1;
	}
	memset(pBuf, 0, RT_MEDIA_SOCKET_MAX_SIZE);
	struct nlmsghdr *nlh;
	struct genlmsghdr *gnlh;
	struct nlattr *nla;
	struct sockaddr_nl skSrcAddr;
	socklen_t addrlen = sizeof(struct sockaddr_nl);
	memset(&skSrcAddr, 0, addrlen);
	int nRespLen = recvfrom(pChannel->mSockFd, pBuf, RT_MEDIA_SOCKET_MAX_SIZE, 0, (struct sockaddr *)&skSrcAddr, &addrlen);
	if (nRespLen >= 0)
	{
		//aw_logd("receive rt_media respLen:%d, sockaddr_nl:%d-%d-%d-%d,%d", nRespLen,
		//	skSrcAddr.nl_family, skSrcAddr.nl_pad, skSrcAddr.nl_pid, skSrcAddr.nl_groups, addrlen);
		nlh = (struct nlmsghdr *)pBuf;
		if (NLMSG_ERROR == nlh->nlmsg_type || !NLMSG_OK(nlh, nRespLen))
		{
			if(NLMSG_ERROR == nlh->nlmsg_type)
			{
				struct nlmsgerr *errmsg = NLMSG_DATA(nlh);
				if(0 == errmsg->error)
				{
					//aw_logd("we receive rt_media_cmd successful ack!");
					rc = 0;
				}
				else
				{
					aw_loge("fatal error! nlmsg err:[%d]", errmsg->error);
					rc = -1;
				}
			}
			else
			{
				aw_loge("fatal error! nlmsg wrong:[%d,%d-%d]", nlh->nlmsg_type, nlh->nlmsg_len, nRespLen);
				rc = -1;
			}
		}
		else
		{
			aw_loge("fatal error! check code! nlmsg type[%d] is not what we want.", nlh->nlmsg_type);
			rc = -1;
		}
	}
	else
	{
		aw_loge("fatal error! receive response message fail:[%d,%s]", nRespLen, strerror(errno));
		rc = -1;
	}
	free(pBuf);
	return rc;
}

/**
  receive generic netlink message from kernel, we use rt_media genl family.

  @return
    0: success
    -1: fail
*/
static int awVideoInput_ReceiveGENLRTCbEvent(AWChannel_cxt *pChannel, RTCbEvent *pEvent)
{
	int ret = 0;
	if(NULL == pEvent)
	{
		return -1;
	}
	int nlaDataLen = sizeof(RTCbEvent);
	int nlaAttrSize = NLA_HDRLEN + nlaDataLen;
	int nlaTotalSize = NLA_ALIGN(nlaAttrSize);
	int genlmsg_MsgSize = GENL_HDRLEN + nlaTotalSize;
	int genlmsg_TotalSize = NLMSG_ALIGN(genlmsg_MsgSize);
	int nlmsg_MsgSize = NLMSG_HDRLEN + genlmsg_TotalSize;
	int nlmsg_TotalSize = NLMSG_ALIGN(nlmsg_MsgSize);

	//create message
	struct nlmsghdr *nlh = (struct nlmsghdr *)malloc(nlmsg_TotalSize);
	if(!nlh)
	{
		aw_loge("fatal error! nlmsg malloc fail");
		return -1;
	}
	struct genlmsghdr *gnlh;
	struct nlattr *nla;
	struct sockaddr_nl skSrcAddr;
	socklen_t addrlen = sizeof(struct sockaddr_nl);
	memset(&skSrcAddr, 0, addrlen);
	int nRespLen = recvfrom(pChannel->mSockFd, (void*)nlh, nlmsg_TotalSize, 0, (struct sockaddr *)&skSrcAddr, (socklen_t *)&addrlen);
	if(nRespLen >= 0)
	{
		//aw_logd("recorder[%d] receive generic netlink message from kernel! respLen:%d, sockaddr_nl:[%d-%d-%d-%d,%d]",
		//	pChannel->id, pChannel->config.channelId  nRespLen, skSrcAddr.nl_family, skSrcAddr.nl_pad, skSrcAddr.nl_pid, skSrcAddr.nl_groups, addrlen);
		if (nlh->nlmsg_type == NLMSG_ERROR || !NLMSG_OK(nlh, nRespLen))
		{
			aw_loge("fatal error! nlmsg wrong:[%d,%d-%d]", nlh->nlmsg_type, nlh->nlmsg_len, nRespLen);
			if(nlh->nlmsg_type == NLMSG_ERROR)
			{
				struct nlmsgerr *errmsg = NLMSG_DATA(nlh);
				aw_loge("fatal error! nlmsg err:[%d]", errmsg->error);
			}
			ret = -1;
		}
		else
		{
			if(g_videoInput_cxt->mGENLFamilyId == nlh->nlmsg_type)
			{
				//ref to rt_media_send_genl_RTCbEvent() in lichee/linux-4.9/driver/media/rt-media/rt_media.c
				gnlh = NLMSG_DATA(nlh);
				if(RT_MEDIA_CMD_CB_EVENT == gnlh->cmd)
				{
					nla = (struct nlattr *)((char *)gnlh + GENL_HDRLEN);
					if(RT_MEDIA_CMD_ATTR_RTCBEVENT == nla->nla_type)
					{
						if(nla->nla_len - NLA_HDRLEN != nlaDataLen)
						{
							aw_loge("fatal error! nla wrong:[%d-%d,%d]", nla->nla_type, nla->nla_len, nlaDataLen);
						}
						memcpy((void *)pEvent, (char *)nla + NLA_HDRLEN, nlaDataLen);
						//aw_logd("recorder[%d] event info:type:%d, data1:%d", pChannel->id, pEvent->eEventType,  pEvent->nData1);
						ret = 0;
					}
					else
					{
						aw_loge("fatal error! nla is not our respect:[%d-%d]", nla->nla_type, nla->nla_len);
						ret = -1;
					}
				}
				else
				{
					aw_loge("fatal error! unknown rt_media genl family command:%d,%d, ignore", gnlh->cmd, gnlh->version);
					ret = -1;
				}
			}
			else
			{
				aw_loge("fatal error! nlmsg type wrong:[%d!=%d]", nlh->nlmsg_type, g_videoInput_cxt->mGENLFamilyId);
				ret = -1;
			}
		}
	}
	else
	{
		aw_loge("fatal error! receive rt media genlmsg fail:[%d,%s]", nRespLen, strerror(errno));
		ret = -1;
	}
	free(nlh);

	return ret;
}

/**
  config RT_VENC_SEI_ATTR to set to kernel rt_media.
  pAttr->eSeiEnableSetting must be disable or enable, when it is followShellSet, use bSeiEnable to set.
*/
static int config_RT_VENC_SEI_ATTR_By_AWVideoInput_SeiAttr(RT_VENC_SEI_ATTR *pRtVencSeiAttr,
	AWVideoInput_SeiAttr *pAttr, bool bSeiEnable)
{
	int ret = 0;
	switch (pAttr->eSeiEnableSetting)
	{
	case AWVideoInput_SeiDisable:
		pRtVencSeiAttr->bEnable = false;
		break;
	case AWVideoInput_SeiEnable:
		pRtVencSeiAttr->bEnable = true;
		break;
	case AWVideoInput_SeiFollowShellSet:
		aw_logd("config RT_VENC_SEI_ATTR in followShellSet, seiEnable:%d", bSeiEnable);
		pRtVencSeiAttr->bEnable = bSeiEnable;
		break;
	}
	pRtVencSeiAttr->nSeiDataTypeFlags = pAttr->nSeiDataTypeFlags;
	pRtVencSeiAttr->nFrameIntervalForISPLevel1 = pAttr->nFrameIntervalForISPLevel1;
	pRtVencSeiAttr->nFrameIntervalForISPLevel2 = pAttr->nFrameIntervalForISPLevel2;
	pRtVencSeiAttr->nFrameIntervalForISPLevel3 = pAttr->nFrameIntervalForISPLevel3;
	pRtVencSeiAttr->nFrameIntervalForVIPP = pAttr->nFrameIntervalForVIPP;
	pRtVencSeiAttr->nFrameIntervalForVencLevel1 = pAttr->nFrameIntervalForVencLevel1;
	pRtVencSeiAttr->nFrameIntervalForVencLevel2 = pAttr->nFrameIntervalForVencLevel2;
	return ret;
}

/**
  compare specific params of SeiAttr

  @return
    0: same
    -1: not same.
*/
static int compareSeiAttr(RT_VENC_SEI_ATTR *pRtVencSeiAttr, AWVideoInput_SeiAttr *pAttr)
{
	if ((pRtVencSeiAttr->nSeiDataTypeFlags == pAttr->nSeiDataTypeFlags)
		&& (pRtVencSeiAttr->nFrameIntervalForISPLevel1 == pAttr->nFrameIntervalForISPLevel1)
		&& (pRtVencSeiAttr->nFrameIntervalForISPLevel2 == pAttr->nFrameIntervalForISPLevel2)
		&& (pRtVencSeiAttr->nFrameIntervalForISPLevel3 == pAttr->nFrameIntervalForISPLevel3)
		&& (pRtVencSeiAttr->nFrameIntervalForVIPP == pAttr->nFrameIntervalForVIPP)
		&& (pRtVencSeiAttr->nFrameIntervalForVencLevel1 == pAttr->nFrameIntervalForVencLevel1)
		&& (pRtVencSeiAttr->nFrameIntervalForVencLevel2 == pAttr->nFrameIntervalForVencLevel2))
	{
		return 0;
	}
	else
	{
		return -1;
	}
}

void AWVideoInput_SetLogLevel(AWRT_LOG_LEVEL_TYPE elogLevel)
{
	gAWRTGlobalLogLevel = elogLevel;
}

AWRT_LOG_LEVEL_TYPE AWVideoInput_GetLogLevel()
{
	return gAWRTGlobalLogLevel;
}

int AWVideoInput_Init(void)
{
	int result = 0;
	int ret;
	int i = 0, j = 0;
	AWChannel_cxt* channel_cxt = NULL;

	if(g_videoInput_cxt != NULL)
	{
		aw_logw("the g_videoInput_cxt had inited");
		return -1;
	}

	g_videoInput_cxt = (AWVideoInput_cxt*)malloc(sizeof(AWVideoInput_cxt));
	memset(g_videoInput_cxt, 0, sizeof(AWVideoInput_cxt));
	g_videoInput_cxt->nDevFd = open(RT_MEDIA_DEV_NAME, O_RDWR);
	if(g_videoInput_cxt->nDevFd < 0)
	{
		aw_loge("fatal error! open rt-media driver[%s] failed, devFd=%d", RT_MEDIA_DEV_NAME, g_videoInput_cxt->nDevFd);
		result = -1;
		goto error_exit;
	}
	g_videoInput_cxt->memops = GetMemAdapterOpsS();
	ret = SunxiMemOpen(g_videoInput_cxt->memops);
	if (ret != 0)
	{
		aw_loge("fatal error! sunxi mem open fail[%d]", ret);
	}

	for(i = 0; i < VIDEO_INPUT_CHANNEL_NUM; i++)
	{
		channel_cxt = &g_videoInput_cxt->channel_cxt[i];
		channel_cxt->id     = i;
		channel_cxt->dev_fd = -1;
		channel_cxt->state  = VIDEO_INPUT_STATE_IDLE;
		channel_cxt->mSockFd = -1;
	}
	//get rt_media's generic netlink family id.
	int nSockFd = socket(AF_NETLINK, SOCK_RAW, NETLINK_GENERIC);
	if(nSockFd >= 0)
	{
		unsigned int nSrcNLPortId = getpid() | 0xFF<<16;
		struct sockaddr_nl stSrcAddr;
		memset(&stSrcAddr, 0, sizeof(struct sockaddr_nl));
		stSrcAddr.nl_family = AF_NETLINK;
		stSrcAddr.nl_pid = nSrcNLPortId;
		ret = bind(nSockFd, (struct sockaddr*)&stSrcAddr, sizeof(struct sockaddr_nl));
		if(ret != 0)
		{
			aw_loge("fatal error! bind sockaddr to socket fd fail:[%d,%s]", ret, strerror(errno));
		}
		if(0 == g_videoInput_cxt->mGENLFamilyId)
		{
			if(strlen(RT_MEDIA_GENL_NAME) + 1 > GENL_NAMSIZ)
			{
				aw_loge("fatal error! genl rt_media family name[%s] too long, must reduce it!", RT_MEDIA_GENL_NAME);
			}
			g_videoInput_cxt->mGENLFamilyId = awVideoInput_GetGENLFamilyId(nSockFd, nSrcNLPortId, RT_MEDIA_GENL_NAME);
			aw_logd("get rt_media generic netlink family id:%d", g_videoInput_cxt->mGENLFamilyId);
		}
		close(nSockFd);
		nSockFd = -1;
	}
	else
	{
		aw_loge("fatal error! create socket fail:[%d,%s]", nSockFd, strerror(errno));
	}
	return result;

error_exit:
	//AWVideoInput_DeInit();
	free(g_videoInput_cxt);
	g_videoInput_cxt = NULL;
	return result;
}

int AWVideoInput_Configure(int channel, VideoInputConfig *pCfg)
{
	int result = 0;
	int i = 0;
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call configure\n");
		return -1;
	}

	aw_logd("configure: channel = %d, pixelformat = %d\n",channel, pCfg->pixelformat);

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("configure: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* cur_channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	if (cur_channel_cxt->state != VIDEO_INPUT_STATE_IDLE)
	{
		aw_loge("fatal error! AWChannel[%d] state[%d] wrong in Configure!", channel, cur_channel_cxt->state);
		return -1;
	}
	pthread_mutex_init(&cur_channel_cxt->mutex, NULL);
	pthread_mutex_init(&cur_channel_cxt->ApiLock, NULL);

	PTHREAD_MUTEX_LOCK(&cur_channel_cxt->mutex);

	cur_channel_cxt->mq = aw_message_queue_create(16, "aw_video_in");

//	for(i = 0; i < SEM_WAIT_REPLY_NUM; i++)
//	{
//		sem_init(&cur_channel_cxt->reply_sem[i], 0, 0);
//	}
	cur_channel_cxt->mSockFd = socket(AF_NETLINK, SOCK_RAW, NETLINK_GENERIC);
	if(cur_channel_cxt->mSockFd >= 0)
	{
		aw_logd("create socket success:[%d]", cur_channel_cxt->mSockFd);
		cur_channel_cxt->mSrcNLPortId = getpid() | cur_channel_cxt->id<<16;
		struct sockaddr_nl stSrcAddr;
		memset(&stSrcAddr, 0, sizeof(struct sockaddr_nl));
		stSrcAddr.nl_family = AF_NETLINK;
		stSrcAddr.nl_pid = cur_channel_cxt->mSrcNLPortId;
		ret = bind(cur_channel_cxt->mSockFd, (struct sockaddr*)&stSrcAddr, sizeof(struct sockaddr_nl));
		if(ret != 0)
		{
			aw_loge("fatal error! bind sockaddr to socket fd fail:[%d,%s]", ret, strerror(errno));
		}
//		if(0 == g_videoInput_cxt->mGENLFamilyId)
//		{
//			if(strlen(RT_MEDIA_GENL_NAME) + 1 > GENL_NAMSIZ)
//			{
//				aw_loge("fatal error! genl rt_media family name[%s] too long, must reduce it!", RT_MEDIA_GENL_NAME);
//			}
//			g_videoInput_cxt->mGENLFamilyId = awVideoInput_GetGENLFamilyId(cur_channel_cxt->mSockFd,
//							cur_channel_cxt->mSrcNLPortId, RT_MEDIA_GENL_NAME);
//		}
	}
	else
	{
		aw_loge("fatal error! create socket fail:[%d,%s]", cur_channel_cxt->mSockFd, strerror(errno));
	}

	if(cur_channel_cxt->dev_fd == -1)
	{
		cur_channel_cxt->dev_fd = open(RT_MEDIA_DEV_NAME, O_RDWR);
		if(cur_channel_cxt->dev_fd < 0)
		{
			aw_loge("open rt-media failed: %d\n",cur_channel_cxt->dev_fd);
			PTHREAD_MUTEX_UNLOCK(&cur_channel_cxt->mutex);
			return -1;
		}
	}

	VideoInputConfig* cur_config = &cur_channel_cxt->config;
	cur_config->demo_start = 1;
	memcpy(cur_config, pCfg, sizeof(VideoInputConfig));
#if RT_MEDIA_SUPPORT_VENC_PARAM_DEBUG
	check_ve_param_file(VE_PARAM_STATIC, cur_config, cur_config->channelId);
#endif
	aw_logd("wdr_enable = %d, enable_tdm_raw = %d", cur_config->enable_wdr, cur_config->enable_tdm_raw);

	cur_channel_cxt->enable_tdm_raw = cur_config->enable_tdm_raw;

	if (ioctl(cur_channel_cxt->dev_fd, IOCTL_CONFIG, cur_config))
	{
		aw_loge("IOCTL_CONFIG failed");
		return -1;
	}
#if 0
	rt_yuv_info s_yuv_info;
	unsigned char* vir_addr = NULL;
	memset(&s_yuv_info, 0, sizeof(rt_yuv_info));
	ret = ioctl(cur_channel_cxt->dev_fd, IOCTL_REQUEST_YUV_FRAME, &s_yuv_info);
	aw_logd("ret = %d", ret);
	ret = aw_ion_mmap(s_yuv_info.fd, 1024, &vir_addr);
	aw_logd("ret = %d %px", ret, vir_addr);
	if (vir_addr) {
		aw_logd("vir_addr[n] = %c %c", vir_addr[0], vir_addr[1]);
		aw_logd("vir_addr = %s", vir_addr);
	}
#endif

	ret = awVideoInput_GENLSocketConnectRtMedia(cur_channel_cxt);
	if(ret != 0)
	{
		aw_loge("fatal error! recorder[%d=%d] genl socket connect rt_media fail, portId:%d", channel, cur_channel_cxt->id, cur_channel_cxt->mSrcNLPortId);
	}

	/*if (cur_config->output_mode == OUTPUT_MODE_ENCODE_FILE_YUV  || OUTPUT_MODE_ENCODE_OUTSIDE_YUV == cur_config->output_mode)
	{
		unsigned char *vir_addr = NULL;
		int buf_size = rt_cal_input_buffer_size(cur_config->width, cur_config->height, cur_config->pixelformat, 0);

		cur_channel_cxt->enc_yuv_buf_info.buf_size = buf_size;
		vir_addr = (unsigned char *)SunxiMemPalloc(g_videoInput_cxt->memops, buf_size);
		cur_channel_cxt->enc_yuv_buf_info.phy_addr = SunxiMemGetPhysicAddressCpu(g_videoInput_cxt->memops, vir_addr);

		cur_channel_cxt->enc_yuv_buf_info.vir_addr = vir_addr;
		cur_channel_cxt->enc_yuv_buf_info.bInit_flag  = 1;
		aw_logd("vir_addr %p %p", vir_addr, cur_channel_cxt->enc_yuv_buf_info.phy_addr);
	}*/

	if (cur_channel_cxt->nVinBufnum != 0 || cur_channel_cxt->s_yuv_fd != NULL)
	{
		aw_loge("fatal error! AWChannel[%d] vinBufNum[%d], s yuv fd [%p] not clear!", channel, cur_channel_cxt->nVinBufnum,
			cur_channel_cxt->s_yuv_fd);
	}
	if (cur_config->vin_buf_num > CONFIG_YUV_BUF_NUM)
	{
		cur_channel_cxt->nVinBufnum = cur_config->vin_buf_num;
	}
	else
	{
		cur_channel_cxt->nVinBufnum = CONFIG_YUV_BUF_NUM;
	}
	cur_channel_cxt->s_yuv_fd = (yuv_fd_info *)calloc(cur_channel_cxt->nVinBufnum, sizeof(yuv_fd_info));
	if (NULL == cur_channel_cxt->s_yuv_fd)
	{
		aw_loge("fatal error! AWChannel[%d] malloc fail,[%d]!", channel, cur_channel_cxt->nVinBufnum);
	}
	for (i = 0; i < cur_channel_cxt->nVinBufnum; i++)
	{
		cur_channel_cxt->s_yuv_fd[i].yuv_fd = -1;
	}

	cur_channel_cxt->stSeiAttr.eSeiEnableSetting = AWVideoInput_SeiFollowShellSet;
	cur_channel_cxt->stSeiAttr.nSeiDataTypeFlags = RTSEIDataType_ISP | RTSEIDataType_VENC;
	cur_channel_cxt->stSeiAttr.nFrameIntervalForISPLevel1 = 5;
	cur_channel_cxt->stSeiAttr.nFrameIntervalForISPLevel2 = 20;
	cur_channel_cxt->stSeiAttr.nFrameIntervalForISPLevel3 = 200;
	cur_channel_cxt->stSeiAttr.nFrameIntervalForVIPP = 20;
	cur_channel_cxt->stSeiAttr.nFrameIntervalForVencLevel1 = 20;
	cur_channel_cxt->stSeiAttr.nFrameIntervalForVencLevel2 = 200;
	memset(&cur_channel_cxt->stRtVencSeiAttr, 0, sizeof(cur_channel_cxt->stRtVencSeiAttr));
	cur_channel_cxt->pSeiMsgQueue = aw_message_queue_create(16, "sei_detect_shell_set_msg_queue");
	cur_channel_cxt->eSeiDetectShellSetThreadState = AWRTCommonState_Idle;
	ret = pthread_create(&cur_channel_cxt->SeiDetectShellSet_thread, NULL, SeiDetectShellSetThread, (void *)cur_channel_cxt);
	if (ret != 0)
	{
		aw_loge("fatal error! pthread create fail:%d", ret);
	}
	AwRtMessage msg;
	InitAwRtMessage(&msg);
	msg.messageId = (int)AWRTCommonMstType_SetState;
	msg.para0 = AWRTCommonState_Executing;
	msg.pReply = CreateAwRtMessageReply();
	ret = aw_message_queue_postMessage(cur_channel_cxt->pSeiMsgQueue, &msg);
	if (ret != 0)
	{
		aw_loge("fatal error! AWChn[%d] post messageId[%d] fail[%d]", cur_channel_cxt->id, msg.messageId, ret);
	}
	while (1)
	{
		ret = awrt_sem_down_timedwait(&msg.pReply->ReplySem, 5000);
		if (ret != 0)
		{
			aw_loge("fatal error! AWChn[%d] cmd[%d] wait reply fail[0x%x]", cur_channel_cxt->id, msg.messageId, ret);
		}
		else
		{
			break;
		}
	}
	aw_logv("AWChn[%d] cmd[%d] receive reply ret: %d!", cur_channel_cxt->id, msg.messageId, msg.pReply->ReplyResult);
	DeleteAwRtMessageReply(msg.pReply);
	msg.pReply = NULL;
	cur_channel_cxt->state = VIDEO_INPUT_STATE_CONFIGED;
	cur_channel_cxt->config_done = 1;
	g_videoInput_cxt->valid_channel_num++;
	PTHREAD_MUTEX_UNLOCK(&cur_channel_cxt->mutex);

	return result;
}

int AWVideoInput_CallBack(int channel, Video_Input_cb cb, int bAppendSpspps)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call set callback");
		return -1;
	}

	//aw_logd("set callback: channel = %d\n",channel);

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("callback: the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	channel_cxt->callback = cb;
	channel_cxt->b_insert_sps_pps = bAppendSpspps;
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	//* todo
	return 0;
}

int AWVideoInput_SetChannelThreadExitCb(int channel, Channel_Thread_exit cb)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call set callback");
		return -1;
	}

	//aw_logd("set callback: channel = %d\n",channel);

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("callback: the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	channel_cxt->thread_exit_cb = cb;
	aw_logd("thread_exit_cb %p %p", cb, channel_cxt->thread_exit_cb);
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  set callback to AWVideoInput channel, used to notify app some events.

  It can replace AWVideoInput_CallBack() and AWVideoInput_SetChannelThreadExitCb().

  @param cb
    cb's params contain event type, so it can implement many different functions.
  @param pAppData
    app set, cb use it as param. When callback happen, app can use pAppData's content.
*/
int AWVideoInput_SetChannelCallback(int channel, AWVideoInputCallbackType cb, void* pAppData)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("fatal error! g_videoInput_cxt is null");
		return -1;
	}
	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("fatal error! the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	channel_cxt->mCallback = cb;
	channel_cxt->mpAppData = pAppData;
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  set to channel if appending spspps when send video stream.

  @return
    0:success;
    -1: fail
*/
int AWVideoInput_AppendSpspps(int channel, int bAppendSpspps)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("fatal error! g_videoInput_cxt is null");
		return -1;
	}
	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("fatal error! the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	channel_cxt->b_insert_sps_pps = bAppendSpspps;
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  @return
    result of processing message
*/
static int post_messgae_and_wait(AWChannel_cxt* channel_cxt, int cmd)
{
	int result = 0;
	AwRtMessage msg;
	InitAwRtMessage(&msg);
	msg.messageId = cmd;
	msg.pReply = CreateAwRtMessageReply();
	result = aw_message_queue_postMessage(channel_cxt->mq, &msg);
	if (result != 0)
	{
		aw_loge("fatal error! chn[%d] post messageId[%d] fail[%d]", channel_cxt->id, cmd, result);
		return result;
	}

	int ret;
	while (1)
	{
		ret = awrt_sem_down_timedwait(&msg.pReply->ReplySem, 5000);
		if (ret != 0)
		{
			aw_loge("fatal error! chn[%d] cmd[%d] wait reply fail[0x%x]", channel_cxt->id, cmd, ret);
		}
		else
		{
			break;
		}
	}
	result = msg.pReply->ReplyResult;
	aw_logv("chn[%d] cmd[%d] receive reply ret: %d!", channel_cxt->id, cmd, result);
	DeleteAwRtMessageReply(msg.pReply);
	msg.pReply = NULL;

	return result;
}

AWVideoInput_State AWVideoInput_Get_channel_state(int channel)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("start: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	AWVideoInput_State eState = channel_cxt->state;
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
	return eState;
}

int AWVideoInput_Get_csi_status(int channel)
{
	int csi_status[VIDEO_INPUT_CHANNEL_NUM];
	memset(csi_status, 0, sizeof(int) * VIDEO_INPUT_CHANNEL_NUM);

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("start: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_CSI_STATUS, csi_status,
		&channel_cxt->mutex);
	return csi_status[channel];
}

int AWVideoInput_Check_Wait_Start(int channel)
{
	int csi_status[VIDEO_INPUT_CHANNEL_NUM];
	memset(csi_status, 0, sizeof(int) * VIDEO_INPUT_CHANNEL_NUM);

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("start: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_CSI_STATUS, csi_status,
		&channel_cxt->mutex);
	if (csi_status[channel] == 0) {
		return -1;
	}

	if (channel_cxt->demo_wait_csi_ready && csi_status[channel]) {
		aw_logd("re IOCTL START");
		channel_cxt->demo_wait_csi_ready = 0;
		AWVideoInput_Start(channel, 1);
	}
	return 0;
}

/**
  start or pause AWVideoInput channel.

  @param bStart
    1: configured/pause -> executing
    0: executing -> pause

  @return
    0: success
    -1: fail
*/
int AWVideoInput_Start(int channel,int bStart)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("start: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);

	AWVideoInput_State state = channel_cxt->state;

	//aw_logd("start: channel = %d, flag = %d, state = %d\n",channel, bStart, state);

	if(bStart == 0 && state == VIDEO_INPUT_STATE_EXCUTING)
	{
		ret = ioctl(channel_cxt->dev_fd, IOCTL_PAUSE, channel);

		if(channel_cxt->bThread_create_flag == 1)
		{
			PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);
			post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_PAUSE);
			PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
		}
		else
			channel_cxt->state = VIDEO_INPUT_STATE_PAUSE;
	}
	else if(bStart == 1 && (state == VIDEO_INPUT_STATE_CONFIGED || state == VIDEO_INPUT_STATE_PAUSE))
	{
		ret = ioctl(channel_cxt->dev_fd, IOCTL_START, channel);
		if (ret) {
			aw_logw("channel %d kernel rt not ready, pause it and start later.ret:%d", channel, ret);
			channel_cxt->demo_wait_csi_ready = 1;
		}
		if (0 == ret)
		{
			if ((OUTPUT_MODE_STREAM == channel_cxt->config.output_mode)
				|| (OUTPUT_MODE_ENCODE_FILE_YUV == channel_cxt->config.output_mode)
				|| (OUTPUT_MODE_ENCODE_OUTSIDE_YUV == channel_cxt->config.output_mode))
			{
				//* get share_fd of vbv buf from kernel;
				if(channel_cxt->vbv_buffer.bInit == 0)
				{
					if(init_vbv_buffer(channel_cxt) != 0)
					{
						aw_loge("fatal error! channel[%d] init vbv_buffer failed", channel);
					}
				}
				//PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
				//* h264 and h265 encoder need get header data
				if(channel_cxt->sps_pps_data.bInit == 0
				   && (channel_cxt->config.encodeType == RT_VENC_CODEC_H264 || channel_cxt->config.encodeType == RT_VENC_CODEC_H265))
				{
					get_sps_pps_data(channel_cxt);
				}
				//PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);
			}
		}
		if(state == VIDEO_INPUT_STATE_CONFIGED
		   && channel_cxt->bThread_create_flag == 0
		   && (channel_cxt->config.output_mode == OUTPUT_MODE_STREAM))
		{
			pthread_create(&channel_cxt->thread, NULL, ChannelThread, (void*)channel_cxt);

			channel_cxt->bThread_create_flag = 1;
			/*channel_cxt->GENL_thread_exit_flag = 0;
			pthread_create(&channel_cxt->GENL_thread, NULL, GENLRecvThread, (void *)channel_cxt);
			channel_cxt->bGENL_thread_create_flag = 1;*/
			if (channel_cxt->enable_tdm_raw) {
				channel_cxt->TdmRaw_thread_exit_flag = 0;
				pthread_create(&channel_cxt->TdmRaw_thread, NULL, TdmRawThread, (void *)channel_cxt);
				channel_cxt->bTdmRaw_thread_create_flag = 1;

				struct sensor_config stConfig;
				int getRet = ioctl(channel_cxt->dev_fd, IOCTL_GET_SENSOR_INFO, &stConfig);
				if (getRet) {
					aw_logw("channel %d do IOCTL_GET_SENSOR_INFO failed", channel);
				} else {
					channel_cxt->bTdmRawProcess_thread_flag = 1;
					channel_cxt->TdmRawProcess_thread = rt_send_raw_to_app(&stConfig, channel);
				}
			}
		}

		if(channel_cxt->bThread_create_flag == 1)
		{
			PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);
			if (ret) {
				//kernel rt not ready, pause
				post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_PAUSE);
			} else {
				post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_EXCUTING);
			}

			PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
		}
		else {
			if (!ret) {
				channel_cxt->state = VIDEO_INPUT_STATE_EXCUTING;
			}
		}
	}
	else
	{
		aw_logw("channel %d start(%d): state is not right(%d)\n", channel, bStart, state);
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);
		return -1;
	}

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);

	return ret;
}

/**
  destroy AWVideoInput channel.

  configured/executing/pause -> idle.
*/
int AWVideoInput_Destroy(int channel)
{
	int result = 0;
	int ret = 0;
	int j;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("fatal error! g_videoInput_cxt is null when call destroy");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("fatal error! AWchannel[%d] overflow", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	if (VIDEO_INPUT_STATE_CONFIGED == channel_cxt->state
		|| VIDEO_INPUT_STATE_EXCUTING == channel_cxt->state
		|| VIDEO_INPUT_STATE_PAUSE == channel_cxt->state)
	{
		if (channel_cxt->SeiDetectShellSet_thread)
		{
			AwRtMessage msg;
			InitAwRtMessage(&msg);
			msg.messageId = (int)AWRTCommonMstType_Exit;
			ret = aw_message_queue_postMessage(channel_cxt->pSeiMsgQueue, &msg);
			if (ret != 0)
			{
				aw_loge("fatal error! AWChn[%d] post messageId[%d] fail[%d]", channel_cxt->id, msg.messageId, ret);
			}
			int nThdRet = 0;
			ret = pthread_join(channel_cxt->SeiDetectShellSet_thread, (void **)&nThdRet);
			aw_logd("AWChn[%d] join SeiDetectThread[%p]:%d-%d", channel_cxt->id, channel_cxt->SeiDetectShellSet_thread, ret, nThdRet);
			channel_cxt->SeiDetectShellSet_thread = NULL;
		}
		if (channel_cxt->pSeiMsgQueue)
		{
			aw_message_queue_destroy(channel_cxt->pSeiMsgQueue);
			channel_cxt->pSeiMsgQueue = NULL;
		}
		PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
		if(channel_cxt->sps_pps_data.buf) {
			free(channel_cxt->sps_pps_data.buf);
			channel_cxt->sps_pps_data.buf = NULL;
			channel_cxt->sps_pps_data.bInit = 0;
		}

		if (channel_cxt->p_wbyuv_info && channel_cxt->p_wbyuv_info->enable_wbyuv) {
			AWVideoInput_DeInitWbYuv(channel, channel_cxt->p_wbyuv_info);
			channel_cxt->p_wbyuv_info = NULL;
		}

		if(channel_cxt->bThread_create_flag == 1) {
			post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_EXIT);
			pthread_join(channel_cxt->thread, (void**)&ret);
			channel_cxt->bThread_create_flag = 0;
		}

		if (channel_cxt->bTdmRaw_thread_create_flag) {
			channel_cxt->TdmRaw_thread_exit_flag = 1;
			pthread_join(channel_cxt->TdmRaw_thread, NULL);
			channel_cxt->bTdmRaw_thread_create_flag = 0;
		}
		if (channel_cxt->bTdmRawProcess_thread_flag) {
			rt_tdm_raw_data_process_stop(channel);
			pthread_join(channel_cxt->TdmRawProcess_thread, NULL);
			channel_cxt->bTdmRawProcess_thread_flag = 0;
		}

		channel_cxt->enable_tdm_raw = 0;
		channel_cxt->start_process_tdm_buf = 0;

		if(channel_cxt->dev_fd >= 0) {
			ioctl_lock(channel_cxt->dev_fd, IOCTL_DESTROY, 0, &channel_cxt->mutex);
			close(channel_cxt->dev_fd);
			channel_cxt->dev_fd = -1;
		}

		//pthread_mutex_destroy(&channel_cxt->mutex);

		VideoInputOSD *video_osd = &channel_cxt->video_osd_info;
		for(j = 0; j < video_osd->osd_num; j++) {
			if(video_osd->item_info[j].data_buf) {
				free(video_osd->item_info[j].data_buf);
				video_osd->item_info[j].data_buf = NULL;
			}
		}

		if(channel_cxt->enc_yuv_buf_info.vir_addr) {
			SunxiMemPfree(g_videoInput_cxt->memops, channel_cxt->enc_yuv_buf_info.vir_addr);
			channel_cxt->enc_yuv_buf_info.vir_addr = NULL;
		}

		if(channel_cxt->vbv_buffer.bInit == 1) {
			destroy_vbv_buffer(&channel_cxt->vbv_buffer);
		}

		if (channel_cxt->s_yuv_fd)
		{
			for (j = 0; j < channel_cxt->nVinBufnum; j++) {
				destroy_yuv_buffer(&channel_cxt->s_yuv_fd[j]);
			}
			free(channel_cxt->s_yuv_fd);
			channel_cxt->s_yuv_fd = NULL;
		}
		channel_cxt->nVinBufnum = 0;

		if(channel_cxt->mq) {
			aw_message_queue_destroy(channel_cxt->mq);
			channel_cxt->mq = NULL;
		}

//		for(j = 0; j < SEM_WAIT_REPLY_NUM; j++)
//			sem_destroy(&channel_cxt->reply_sem[j]);

		if(channel_cxt->mSockFd >= 0) {
			close(channel_cxt->mSockFd);
			channel_cxt->mSockFd = -1;
		}

		channel_cxt->state = VIDEO_INPUT_STATE_IDLE;
		channel_cxt->config_done = 0;
		g_videoInput_cxt->valid_channel_num--;
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);
		pthread_mutex_destroy(&channel_cxt->ApiLock);
		pthread_mutex_destroy(&channel_cxt->mutex);
	}
	else
	{
		aw_loge("fatal error! AWChannel[%d] state[%d] is not valid", channel, channel_cxt->state);
	}
	return result;
}

int AWVideoInput_StartProcessTdmBuf(int channel)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("fatal error! g_videoInput_cxt is null!\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("fatal error! the channel id %d is invalid value!\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	if (0 == channel_cxt->enable_tdm_raw)
	{
		aw_logw("channel[%d] not enable tdm_raw, please check code!\n", channel);
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
		return -1;
	}

	channel_cxt->start_process_tdm_buf = 1;
	aw_logd("start process_tdm_buf\n");

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;
}

static int compare_desc(const void *a, const void *b)
{
    int int_a = *((int*)a);
    int int_b = *((int*)b);
    return int_b - int_a;
}

int AWVideoInput_DeInit(void)
{
	if(g_videoInput_cxt)
	{
		int ret = 0;
		int i = 0, j = 0;
		AWChannel_cxt* channel_cxt = NULL;
		VideoInputOSD* video_osd = NULL;
		int *valid_ch = NULL;

		if (g_videoInput_cxt->valid_channel_num)
			valid_ch = calloc(g_videoInput_cxt->valid_channel_num, sizeof(int));
		else {
			aw_logd("valid ch num is null");
			goto _exit0;
		}

		for(i = 0; i < VIDEO_INPUT_CHANNEL_NUM; i++)
		{
			channel_cxt = &g_videoInput_cxt->channel_cxt[i];
			if(channel_cxt->config_done == 1)
			{
				if (j > g_videoInput_cxt->valid_channel_num) {
					aw_loge("valid ch num is err %d, please chack.", g_videoInput_cxt->valid_channel_num);
					free(valid_ch);
					valid_ch = NULL;
					return -1;
				}
				valid_ch[j] = g_videoInput_cxt->channel_cxt[i].id;
				j++;
			}
		}
		qsort(valid_ch, g_videoInput_cxt->valid_channel_num, sizeof(int), compare_desc);

		int nValidChnNum = g_videoInput_cxt->valid_channel_num;
		for (i = 0; i < nValidChnNum; i++) {
			int ch_id = valid_ch[i];
			//channel_cxt = &g_videoInput_cxt->channel_cxt[ch_id];
			ret = AWVideoInput_Destroy(ch_id);
			if (ret != 0)
			{
				aw_loge("fatal error! why AWChannel[%d] destroy fail[%d]", ch_id, ret);
			}
		}
		free(valid_ch);
		valid_ch = NULL;
	_exit0:
		if (g_videoInput_cxt->memops)
		{
			SunxiMemClose(g_videoInput_cxt->memops);
			g_videoInput_cxt->memops = NULL;
		}
		if (g_videoInput_cxt->nDevFd >= 0)
		{
			close(g_videoInput_cxt->nDevFd);
			g_videoInput_cxt->nDevFd = -1;
		}
		free(g_videoInput_cxt);
		g_videoInput_cxt = NULL;
	}

	return 0;
}

/**
  get SetupRecorderInKernelConfig.
  user need to know this operation only check global configuration, it doesn't mean rt_media_channel is running.
  can be called before AWVideoInput_Configure(), but must after AWVideoInput_Init().

  @return
    1: setup rt_media in kernel start.
    0: not setup rt_media in kernel start.
    -1: error
*/
int AWVideoInput_GetSetupRecorderInKernelConfig()
{
	int result = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null");
		return -1;
	}

	int bSetup = 0;
	result = ioctl(g_videoInput_cxt->nDevFd, IOCTL_GET_SETUP_RECORDER_IN_KERNEL_CONFIG, &bSetup);
	if (result != 0)
	{
		aw_loge("fatal error! get setup_recorder_in_kernel_config fail:%d", result);
	}

	return bSetup;
}

/**
  get preset rt_media config. It is read from board.dts.
  can be called before AWVideoInput_Configure(), but must after AWVideoInput_Init().

  @return
    0: success
    -1: fail
*/
int AWVideoInput_GetPresetConfig(int channel, PresetRtMediaChnConfig *pPresetConfig)
{
	int result = 0;
	memset(pPresetConfig, 0, sizeof(PresetRtMediaChnConfig));

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("AWVideoInput channel[%d] overflow", channel);
		return -1;
	}

	pPresetConfig->ch_id = channel;
	result = ioctl(g_videoInput_cxt->nDevFd, IOCTL_GET_PRESET_CONFIG, pPresetConfig);
	if (result != 0)
	{
		aw_loge("fatal error! get preset config fail:%d", result);
	}
	return result;
}

int AWVideoInput_SetIFrame(int channel, int mode)
{
	//* todo
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetForceKeyFrame\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetForceKeyFrame: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	if((VIDEO_INPUT_STATE_EXCUTING == channel_cxt->state) || (VIDEO_INPUT_STATE_PAUSE == channel_cxt->state))
	{
		ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_FORCE_KEYFRAME, mode);
		if(ret != 0)
		{
			aw_loge("IOCTL_SET_FORCE_KEYFRAME failed:%s", strerror(errno));
		}
	}
	else
	{
		aw_loge("fatal error! called in wrong state[%d]", channel_cxt->state);
		ret = -1;
	}
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;
}

int AWVideoInput_SetOSD(int channel, VideoInputOSD *pOsdInfo)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call set osd\n");
		return -1;
	}

	aw_logv("set osd: channel = %d\n",channel);

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("set osd: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* cur_channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&cur_channel_cxt->mutex);

	int ret = 0;

	if(cur_channel_cxt->state == VIDEO_INPUT_STATE_EXCUTING)
		ret = ioctl(cur_channel_cxt->dev_fd, IOCTL_SET_OSD, pOsdInfo);
	else
		delay_setup_osd_info(cur_channel_cxt, pOsdInfo);

	cur_channel_cxt->config.enable_overlay = 1;
	PTHREAD_MUTEX_UNLOCK(&cur_channel_cxt->mutex);

	return ret;
}

int AWVideoInput_SetVencFreq(int channel, int nVencFreq)
{
	if (g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call set venc frequence\n");
		return -1;
	}

	aw_logv("set venc freq: channel = %d\n", channel);

	if (channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("set venc freq: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt *cur_channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(cur_channel_cxt->dev_fd, IOCTL_SET_VENC_FREQ, nVencFreq,
		&cur_channel_cxt->mutex);

	return 0;
}

//* catch jpeg from channel 0
int AWVideoInput_CatchJpegConfig(catch_jpeg_config *p_jpg_config)
{
	if(!g_videoInput_cxt)
	{
		aw_loge("error: g_videoInput_cxt is null");
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[p_jpg_config->channel_id];

	if(channel_cxt->state != VIDEO_INPUT_STATE_EXCUTING)
	{
		aw_loge("error: the state[%d] is not right", channel_cxt->state);
		return -1;
	}

	channel_cxt->jpeg_config.channel_id  = p_jpg_config->channel_id;
	channel_cxt->jpeg_config.width  = p_jpg_config->width;
	channel_cxt->jpeg_config.height = p_jpg_config->height;
	channel_cxt->jpeg_config.qp     = p_jpg_config->qp;
	channel_cxt->jpeg_config.rotate_angle     = p_jpg_config->rotate_angle;
	channel_cxt->jpeg_config.b_enable_sharp     = p_jpg_config->b_enable_sharp;
	memcpy(&channel_cxt->jpeg_config.overlay_info, &p_jpg_config->overlay_info, sizeof(VideoInputOSD));

	return 0;
}

//* catch jpeg from channel 0
int AWVideoInput_CatchJpeg(char *buf, int *bufLen, int channel_id)
{
	int ret = 0;
	int max_buf_size = *bufLen;
	catch_jpeg_buf_info buf_info;

	*bufLen = 0;
	memset(&buf_info, 0, sizeof(catch_jpeg_buf_info));


	if(!g_videoInput_cxt)
	{
		aw_loge("error: g_videoInput_cxt is null");
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel_id];

	if(channel_cxt->state != VIDEO_INPUT_STATE_EXCUTING)
	{
		aw_loge("error: the state[%d] is not right", channel_cxt->state);
		return -1;
	}

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	ret = ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_START, &channel_cxt->jpeg_config);
	if(ret != 0)
	{
		aw_loge("call IOCTL CATCH_JPEG_START error: %d",ret);
		goto catch_jpeg_exit;
	}

	//* set the max_size, return valid_size
	buf_info.buf = (unsigned char*)buf;
	buf_info.buf_size = max_buf_size;

	ret = ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_GET_DATA, &buf_info);
	if(ret != 0)
	{
		aw_loge("call IOCTL CATCH_JPEG_GET_DATA error: %d", ret);
		goto catch_jpeg_exit;
	}

	*bufLen = buf_info.buf_size;

catch_jpeg_exit:

	ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_STOP, NULL);

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;
}

int AWVideoInput_CatchJpeg_start(int channel_id)
{
	int ret = 0;

	if (!g_videoInput_cxt)
	{
		aw_loge("error: g_videoInput_cxt is null");
		return -1;
	}
	AWChannel_cxt *channel_cxt = &g_videoInput_cxt->channel_cxt[channel_id];

	if (channel_cxt->state != VIDEO_INPUT_STATE_EXCUTING)
	{
		aw_loge("error: the state[%d] is not right", channel_cxt->state);
		return -1;
	}

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	ret = ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_START, &channel_cxt->jpeg_config);
	if (ret != 0)
	{
		aw_loge("call IOCTL CATCH_JPEG_START error: %d",ret);
	}

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;

}

int AWVideoInput_CatchJpeg_Take(char *buf, int *bufLen, int channel_id)
{
	int ret = 0;
	int max_buf_size = *bufLen;
	catch_jpeg_buf_info buf_info;

	*bufLen = 0;
	memset(&buf_info, 0, sizeof(catch_jpeg_buf_info));


	if(!g_videoInput_cxt)
	{
		aw_loge("error: g_videoInput_cxt is null");
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel_id];

	if(channel_cxt->state != VIDEO_INPUT_STATE_EXCUTING)
	{
		aw_loge("error: the state[%d] is not right", channel_cxt->state);
		return -1;
	}

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	//* set the max_size, return valid_size
	buf_info.buf = (unsigned char*)buf;
	buf_info.buf_size = max_buf_size;

	ret = ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_SET_CONFIG, &channel_cxt->jpeg_config);
	if (ret != 0)
	{
		aw_loge("call IOCTL CATCH_JPEG_START error: %d",ret);
	}

	ret = ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_GET_DATA, &buf_info);
	if(ret != 0)
	{
		aw_loge("call IOCTL CATCH_JPEG_GET_DATA error: %d", ret);
		goto catch_jpeg_exit;
	}

	*bufLen = buf_info.buf_size;

catch_jpeg_exit:

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;
}

int AWVideoInput_CatchJpeg_Stop(int channel_id)
{
	if (!g_videoInput_cxt)
	{
		aw_loge("error: g_videoInput_cxt is null");
		return -1;
	}

	AWChannel_cxt *channel_cxt = &g_videoInput_cxt->channel_cxt[channel_id];
	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	ioctl(channel_cxt->dev_fd, IOCTL_CATCH_JPEG_STOP, NULL);
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  get yuv frame or lbc frame.

  If lbc frame, only pYuvFrame->virAddr[0] is valid.
*/
int AWVideoInput_GetYuvFrame(int channel, VideoYuvFrame* pYuvFrame)
{
	int i = 0;
	int j = 0;
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetYuvFrame: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	unsigned char* phy_addr = NULL;
	rt_yuv_info s_yuv_info;

	memset(&s_yuv_info, 0, sizeof(rt_yuv_info));
	ioctl_lock(channel_cxt->dev_fd, IOCTL_REQUEST_YUV_FRAME, &s_yuv_info,
		&channel_cxt->mutex);
	aw_logv("fd %d phy_addr 0x%x", s_yuv_info.fd, s_yuv_info.phy_addr);
	if (s_yuv_info.width != channel_cxt->config.width || s_yuv_info.height != channel_cxt->config.height) {
		aw_logw("user width/height(%dx%d) not equal to kernel(%dx%d), will use kernel param. please check!",
			channel_cxt->config.width, channel_cxt->config.height, s_yuv_info.width, s_yuv_info.height);
		channel_cxt->config.width = s_yuv_info.width;
		channel_cxt->config.height = s_yuv_info.height;
	}
	int align_w = rt_ALIGN_XXB(16, s_yuv_info.width);
	int align_h = rt_ALIGN_XXB(16, s_yuv_info.height);
	int y_size, c_size, yuv_size;
	unsigned char* vir_addr = NULL;
	if (channel_cxt->config.pixelformat >= RT_PIXEL_YUV422SP
		&& channel_cxt->config.pixelformat <= RT_PIXEL_VYUY422) {
		y_size = align_w * align_h;
		c_size = align_w * align_h / 2;
		yuv_size = align_w * align_h * 2;
	} else if (channel_cxt->config.pixelformat >= RT_PIXEL_YUV420SP
		&& channel_cxt->config.pixelformat <= RT_PIXEL_YVU420P) {
		y_size = align_w * align_h;
		c_size = align_w * align_h / 4;
		yuv_size = align_w * align_h * 3 / 2;
	} else {
		aw_loge("unsupport pixelformat 0x%x", channel_cxt->config.pixelformat);
		return -1;
	}

	int nYuvFdNum = channel_cxt->nVinBufnum; //CONFIG_YUV_BUF_NUM
	for (j = 0; j < nYuvFdNum; j++) {
		if (channel_cxt->s_yuv_fd[j].yuv_fd == s_yuv_info.fd && channel_cxt->s_yuv_fd[j].bset) {
			vir_addr = channel_cxt->s_yuv_fd[j].virBuf;
			break;
		}
	}
	if (j >= nYuvFdNum) {
		for (i = 0; i < nYuvFdNum; i++) {
			if (!channel_cxt->s_yuv_fd[i].bset) {
				channel_cxt->s_yuv_fd[i].bset = 1;
				channel_cxt->s_yuv_fd[i].yuv_fd = s_yuv_info.fd;
				ret = aw_ion_mmap(s_yuv_info.fd, yuv_size, &vir_addr);
				aw_logd("ret %d mmap: virBuf = %p, share_fd = %d", ret, vir_addr, s_yuv_info.fd);
				channel_cxt->s_yuv_fd[i].virBuf = vir_addr;
				channel_cxt->s_yuv_fd[i].size = yuv_size;
				break;
			}
		}
		if (i >= nYuvFdNum)
			aw_loge("fatal error! yuv fd init err., because number[%d] of cur_channel->s_yuv_fd[] is not enough!", nYuvFdNum);
	}
	if (vir_addr == NULL) {
		aw_loge("vir_addr == NULL.");
		return -1;
	}

	pYuvFrame->fd             = s_yuv_info.fd;
	pYuvFrame->widht  	  = align_w;
	pYuvFrame->height 	  = align_h;
	pYuvFrame->phyAddr[0] = s_yuv_info.phy_addr;
	pYuvFrame->phyAddr[1] = s_yuv_info.phy_addr + y_size;
	pYuvFrame->phyAddr[2] = s_yuv_info.phy_addr + y_size + c_size;
	pYuvFrame->virAddr[0] = vir_addr;
	pYuvFrame->virAddr[1] = vir_addr + y_size;
	pYuvFrame->virAddr[2] = vir_addr + y_size + c_size;
	pYuvFrame->pts        = s_yuv_info.pts;
	pYuvFrame->pixelformat = channel_cxt->config.pixelformat;
	aw_logv("pYuvFrame->phyAddr[0] %p", pYuvFrame->phyAddr[0]);

	return 0;
}

int AWVideoInput_ReleaseYuvFrame(int channel, VideoYuvFrame* pYuvFrame)
{
	int i = 0;
	int ret = 0;
	unsigned char* phy_addr = pYuvFrame->phyAddr[0];

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("ReleaseYuvFrame: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_RETURN_YUV_FRAME, &phy_addr,
		&channel_cxt->mutex);
	return 0;
}

//* for debug
int AWVideoInput_RequestEmptyYuvFrame(int channel, VideoYuvFrame* pYuvFrame)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetYuvFrame: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	unsigned char* phy_addr = NULL;
	unsigned char* vir_addr = NULL;

	if ((channel_cxt->config.output_mode == OUTPUT_MODE_ENCODE_FILE_YUV)
		|| OUTPUT_MODE_ENCODE_OUTSIDE_YUV == channel_cxt->config.output_mode)
	{
		if (!channel_cxt->enc_yuv_buf_info.vir_addr) {
			unsigned char* vir_addr = NULL;
			int buf_size = rt_cal_input_buffer_size(channel_cxt->config.width, channel_cxt->config.height,
				channel_cxt->config.pixelformat, 0);
			channel_cxt->enc_yuv_buf_info.buf_size = buf_size;
			vir_addr = SunxiMemPalloc(g_videoInput_cxt->memops, buf_size);
			channel_cxt->enc_yuv_buf_info.phy_addr = SunxiMemGetPhysicAddressCpu(g_videoInput_cxt->memops, vir_addr);
			channel_cxt->enc_yuv_buf_info.vir_addr = vir_addr;
			channel_cxt->enc_yuv_buf_info.bInit_flag  = 1;
			aw_logd("vir_addr %p %p", vir_addr, channel_cxt->enc_yuv_buf_info.phy_addr);
		}
	}

	if(channel_cxt->enc_yuv_buf_info.bInit_flag == 1)
	{
		channel_cxt->enc_yuv_buf_info.bInit_flag = 0;
		phy_addr = channel_cxt->enc_yuv_buf_info.phy_addr;
		vir_addr = channel_cxt->enc_yuv_buf_info.vir_addr;
	}
	else
	{
		pthread_mutex_lock(&channel_cxt->mutex);
		ioctl(channel_cxt->dev_fd, IOCTL_REQUEST_ENC_YUV_FRAME, &phy_addr);
		pthread_mutex_unlock(&channel_cxt->mutex);
		if(phy_addr != channel_cxt->enc_yuv_buf_info.phy_addr)
		{
			aw_logv(" reqeust enc yuv frame failed");
			return -1;
		}
		vir_addr = channel_cxt->enc_yuv_buf_info.vir_addr;
	}

	int align_w = rt_ALIGN_XXB(16, channel_cxt->config.width);
	int align_h = rt_ALIGN_XXB(16, channel_cxt->config.height);
	int y_size = align_w*align_h;
	int c_size = align_w*align_h/4;

	pYuvFrame->widht  	  = align_w;
	pYuvFrame->height 	  = align_h;
	pYuvFrame->phyAddr[0] = phy_addr;
	pYuvFrame->phyAddr[1] = phy_addr + y_size;
	pYuvFrame->phyAddr[2] = phy_addr + y_size + c_size;
	pYuvFrame->virAddr[0] = vir_addr;
	pYuvFrame->virAddr[1] = vir_addr + y_size;
	pYuvFrame->virAddr[2] = vir_addr + y_size + c_size;

	return 0;
}

//* for debug
int AWVideoInput_SubmitFilledYuvFrame(int channel, VideoYuvFrame* pYuvFrame, int yuv_size)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetYuvFrame: the channel[%d] overflow\n", channel);
		return -1;
	}

	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	int align_w = rt_ALIGN_XXB(16, channel_cxt->config.width);
	int align_h = rt_ALIGN_XXB(16, channel_cxt->config.height);
	//int yuv_size = align_w*align_h*3/2;

	if (channel_cxt->enc_yuv_buf_info.vir_addr && (pYuvFrame->virAddr[0] == channel_cxt->enc_yuv_buf_info.vir_addr))
		SunxiMemFlushCache(g_videoInput_cxt->memops, pYuvFrame->virAddr[0], yuv_size);
	else
		aw_logv("user buffer, rt_media does not need to flush this buffer cache");
	rt_yuv_info yuv_info;
	memset(&yuv_info, 0, sizeof(yuv_info));
	yuv_info.bset = -1;
	yuv_info.fd = -1;
	yuv_info.phy_addr = pYuvFrame->phyAddr[0];
	yuv_info.width = pYuvFrame->widht;
	yuv_info.height = pYuvFrame->height;
	yuv_info.pts = pYuvFrame->pts;
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SUBMIT_ENC_YUV_FRAME, &yuv_info,
		&channel_cxt->mutex);
	return 0;
}

//int AWVideoInput_GetBinImageData(int channel, char *buf, int bufLen)
//{
//	int ret = 0;
//	if(g_videoInput_cxt == NULL)
//	{
//		aw_loge("g_videoInput_cxt is null when call start\n");
//		return -1;
//	}
//
//	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
//	{
//		aw_loge("GetBinImageData: the channel[%d] overflow\n", channel);
//		return -1;
//	}
//
//	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
//	VideoGetBinImageBufInfo buf_info;
//	buf_info.buf = (unsigned char*)buf;
//	buf_info.max_size = bufLen;
//
//	if(channel_cxt->config.enable_bin_image == 0)
//	{
//		aw_loge("GetBinImageData: the functions of GetBinImageData is disable");
//		return -1;
//	}
//
//	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
//
//	ret = ioctl(channel_cxt->dev_fd, IOCTL_GET_BIN_IMAGE_DATA, &buf_info);
//
//	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
//
//	return ret;
//}
//
//int AWVideoInput_GetMvInfoData(int channel, char *buf, int bufLen)
//{
//	int ret = 0;
//	if(g_videoInput_cxt == NULL)
//	{
//		aw_loge("g_videoInput_cxt is null when call start\n");
//		return -1;
//	}
//
//	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
//	{
//		aw_loge("GetMvInfoData: the channel[%d] overflow\n", channel);
//		return -1;
//	}
//
//	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
//	VideoGetMvInfoBufInfo buf_info;
//	buf_info.buf = (unsigned char*)buf;
//	buf_info.max_size = bufLen;
//
//	if(channel_cxt->config.enable_mv_info == 0)
//	{
//		aw_loge("GetMvInfoData: the functions of GetMvInfoData is disable");
//		return -1;
//	}
//
//	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
//
//	ret = ioctl(channel_cxt->dev_fd, IOCTL_GET_MV_INFO_DATA, &buf_info);
//
//	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
//
//	return ret;
//}

/**
  This API is not implemented. please use AWVideoInput_GetIspAttrCfg().
*/
int AWVideoInput_GetLuminance(int channel)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetLuminance: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	int lv = ioctl(channel_cxt->dev_fd, IOCTL_GET_ISP_LV, NULL);

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return lv;
}

int AWVideoInput_GetHist(int channel, unsigned int *hist)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call GetHist\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetHist: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ISP_HIST, hist,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_GetExpGain(int channel, struct sensor_exp_gain *expgain)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call GetExpGain\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetExpGain: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ISP_EXP_GAIN, expgain,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_GetConfigure(int channel, VideoInputConfig *pCfg)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetLuminance: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	memcpy(pCfg, &channel_cxt->config, sizeof(VideoInputConfig));

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}


int AWVideoInput_SetIrParam(int channel, RTIrParam* pIrParam)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call start\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("IR_SetISPColor2Grey: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_IR_PARAM, pIrParam,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetHFlip(int channel, int bflip)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetHFlip\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetHFlip: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	if((VIDEO_INPUT_STATE_EXCUTING == channel_cxt->state) || (VIDEO_INPUT_STATE_PAUSE == channel_cxt->state))
	{
		ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_HORIZONTAL_FLIP, bflip);
		if(ret != 0)
			aw_loge("IOCTL_SET_HORIZONTAL_FLIP failed:%s", strerror(errno));
	}
	else
	{
		aw_loge("fatal error! called in wrong state[%d]", channel_cxt->state);
		ret = -1;
	}
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;
}

int AWVideoInput_SetSharp(int channel, int bsharp)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetHFlip\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetHFlip: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_SHARP, bsharp,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetPSkip(int channel, int enable)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_P_SKIP, enable, &channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetNullFrame(int channel, int enable)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_NULL_FRAME, enable, &channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetVFlip(int channel, int bflip)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetVFlip\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetVFlip: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	if((VIDEO_INPUT_STATE_EXCUTING == channel_cxt->state) || (VIDEO_INPUT_STATE_PAUSE == channel_cxt->state))
	{
		ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_VERTICAL_FLIP, bflip);
		if(ret != 0)
			aw_loge("IOCTL_SET_VERTICAL_FLIP failed:%s", strerror(errno));
	}
	else
	{
		aw_loge("fatal error! called in wrong state[%d]", channel_cxt->state);
		ret = -1;
	}
	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return ret;
}

int AWVideoInput_SetPowerLineFreq(int channel, RT_POWER_LINE_FREQUENCY power_line_freq)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetPowerLineFreq\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetPowerLineFreq: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_POWER_LINE_FREQ, power_line_freq,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetBrightness(int channel, int brightness_level)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetBrightness\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetBrightness: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_BRIGHTNESS, brightness_level,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetContrast(int channel, int contrast_level)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetContrast\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetContrast: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_CONTRAST, contrast_level,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetSaturation(int channel, int saturation_level)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetSaturation\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetSaturation: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_SATURATION, saturation_level,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetHue(int channel, int hue_level)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetHue\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetHue: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_HUE, hue_level,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetSharpness(int channel, int sharpness_level)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetSharpness\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetSharpness: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_SHARPNESS, sharpness_level,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_GetSensorName(int channel, char *name)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call GetSensorName\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetSensorName: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_SENSOR_NAME, name,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_GetSensorResolution(int channel, struct sensor_resolution *sensor_resolution)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call GetSensorResolution\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetSensorResolution: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_SENSOR_RESOLUTION, sensor_resolution,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetSensorExp(int channel, int exp_time)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetAeMeteringMode\n");
		return -1;
	}

	if (exp_time < 0) {
		aw_loge("Invaild exp_time!!!\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetSensorExp: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_SENSOR_EXP, exp_time,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetSensorGain(int channel, int gain)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetAeMeteringMode\n");
		return -1;
	}

	if (gain < 16) {
		aw_loge("Invaild gain, gain must >= 16!!!\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetSensorGain: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_SENSOR_GAIN, gain,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetSensorStandby(int channel, struct sensor_standby_status *stby_status)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetAeMeteringMode\n");
		return -1;
	}

	if (stby_status == NULL) {
		aw_loge("Invaild stby_status!!!\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetSensorStandby: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_SENSOR_STANDBY, stby_status,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetAeMeteringMode(int channel, RT_AE_METERING_MODE ae_metering_mode)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetAeMeteringMode\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetAeMeteringMode: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ISP_AE_METERING_MODE, ae_metering_mode,
		&channel_cxt->mutex);
	return ret;
}

/**
  @param ae_mode ref to enum exposure_mode
*/
int AWVideoInput_SetAeMode(int channel, int ae_mode)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetAeMeteringMode\n");
		return -1;
	}

	if (ae_mode < 0 || ae_mode > 1) {
		aw_loge("Invaild ae_mode, please check it\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetAeMode: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ISP_AE_MODE, ae_mode,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetIspAttrCfg(int channel, RTIspCtrlAttr *isp_ctrl_attr)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetIspAttrCfg\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetIspAttrCfg: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ISP_ATTR_CFG, isp_ctrl_attr,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_GetIspAttrCfg(int channel, RTIspCtrlAttr *isp_ctrl_attr)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetIspAttrCfg\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetIspAttrCfg: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ISP_ATTR_CFG, isp_ctrl_attr,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetIspOrl(int channel, RTIspOrl *isp_orl)
{
	int ret = 0;
	if (g_videoInput_cxt == NULL) {
		aw_loge("g_videoInput_cxt is null when call SetIspAttrCfg\n");
		return -1;
	}

	if (channel >= VIDEO_INPUT_CHANNEL_NUM) {
		aw_loge("SetIspAttrCfg: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ISP_ORL, isp_orl,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_ResetEncoderType(int channel, RT_VENC_CODEC_TYPE encoderType)
{

	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call ResetEncoderType\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("ResetEncoderType: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	if(channel_cxt->config.encodeType == encoderType)
	{
		aw_logw("the encoder type is the some, no need reset: %d, %d",
				channel_cxt->config.encodeType, encoderType);
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
		return -1;
	}

	if(channel_cxt->state != VIDEO_INPUT_STATE_PAUSE)
	{
		aw_logw("the state[%d] is not pause[%d]", channel_cxt->state, VIDEO_INPUT_STATE_PAUSE);
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
		return -1;
	}

	aw_logd("ori_type = %d, new_type = %d",
			channel_cxt->config.encodeType, encoderType);

	//post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_PAUSE);

	ret = ioctl(channel_cxt->dev_fd, IOCTL_RESET_ENCODER_TYPE, encoderType);

	if(channel_cxt->vbv_buffer.bInit == 1)
	{
		destroy_vbv_buffer(&channel_cxt->vbv_buffer);
	}

	channel_cxt->sps_pps_data.bInit = 0;

	//post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_EXCUTING);

	if(ret == 0)
		channel_cxt->config.encodeType = encoderType;
	else
		aw_loge("reset encoder type failed, ret = %d", ret);

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetKernelRtMediaPause(int channel)
{
	//* todo
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_PAUSE, NULL,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_SetKernelRtMediaStart(int channel)
{
	//* todo
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_START, NULL,
		&channel_cxt->mutex);
	return ret;
}

/**
  will call VencFlush() to clear venclib input and outbuffer.
  operations:
  1. AWVideoInput_Start(0, 0)
  2. AWVideoInput_ResetInOutBuffer(0)
  3. AWVideoInput_Start(0, 1)
*/
int AWVideoInput_ResetInOutBuffer(int channel)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_RESET_IN_OUT_BUFFER, 0,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_ResetSize(int channel, int width, int height)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call ResetSize\n");
		return -1;
	}
	int64_t time_begin = get_cur_time_us();
	aw_logv("begin time = %lld", time_begin);
	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("ResetSize: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	if(width == channel_cxt->config.width && height == channel_cxt->config.height)
	{
		aw_loge("the wdith[%d] and height[%d] are not change", width, height);
		return 0;
	}

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	if(channel_cxt->state != VIDEO_INPUT_STATE_PAUSE)
	{
		aw_logw("the state[%d] is not pause[%d]", channel_cxt->state, VIDEO_INPUT_STATE_PAUSE);
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
		return -1;
	}

	#if 0
	ret = ioctl(channel_cxt->dev_fd, IOCTL_PAUSE, channel);
	int64_t time_pause = get_cur_time_us();
	aw_logv("ioctl pause, ret = %d, time = %lld",
			ret, time_pause - time_begin);
	#endif

	if(channel_cxt->bThread_create_flag == 1)
	{
		PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

		post_messgae_and_wait(channel_cxt, VIDEO_INPUT_CMD_EXIT);
		pthread_join(channel_cxt->thread, (void**)&ret);
		channel_cxt->bThread_create_flag = 0;

		PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
	}
	#if 0
	int64_t time_thread = get_cur_time_us();
	aw_logv("exit thread, time = %lld", time_thread - time_pause);
	#endif

	ret = ioctl(channel_cxt->dev_fd, IOCTL_DESTROY, 0);

	if(channel_cxt->vbv_buffer.bInit == 1)
	{
		destroy_vbv_buffer(&channel_cxt->vbv_buffer);
	}
	channel_cxt->sps_pps_data.bInit = 0;
	if (channel_cxt->s_yuv_fd)
	{
		int nYuvFdNum = channel_cxt->nVinBufnum;
		for (int i = 0; i < nYuvFdNum; i++)
		{
			destroy_yuv_buffer(&channel_cxt->s_yuv_fd[i]);
		}
	}

	int64_t time_destroy = get_cur_time_us();
	channel_cxt->config.width = width;
	channel_cxt->config.height = height;
	channel_cxt->config.dst_width = width;
	channel_cxt->config.dst_height = height;
	channel_cxt->nMaxStreamSize = 0;
	#if 0
	aw_logv("ioctl destroy, ret = %d, time = %lld", ret, time_destroy - time_thread);
	#endif
	ret = ioctl(channel_cxt->dev_fd, IOCTL_CONFIG, &channel_cxt->config);
	int64_t time_config = get_cur_time_us();
	aw_logv("ioctl config, ret = %d, time = %lld", ret, time_config - time_destroy);
	ret = awVideoInput_GENLSocketConnectRtMedia(channel_cxt);
	if(ret != 0)
	{
		aw_loge("fatal error! recorder[%d=%d] genl socket connect rt_media fail, portId:%d", channel, channel_cxt->id, channel_cxt->mSrcNLPortId);
	}
	channel_cxt->state = VIDEO_INPUT_STATE_CONFIGED;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
	int64_t time_create_thread = get_cur_time_us();
	aw_logv("finish, diff_time = %lld, create_time = %lld, time = %lld",
			get_cur_time_us() - time_begin, time_create_thread - time_config,
			get_cur_time_us());

	return 0;
}

int AWVideoInput_GetChannelInfo(int channel, VideoChannelInfo *pChannelInfo)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetPowerLineFreq\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetChannelInfo: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	memcpy(&pChannelInfo->mConfig, &channel_cxt->config, sizeof(VideoInputConfig));
	pChannelInfo->state = channel_cxt->state;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

int AWVideoInput_SetH264VideoTiming(int channel, VencH264VideoTiming* H264VideoTiming)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_H264_VIDEO_TIMING, H264VideoTiming, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetH265VideoTiming(int channel, VencH265TimingS* H265VideoTiming)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_H265_VIDEO_TIMING, H265VideoTiming, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetFixQp(int channel, VencFixQP *fix_qp)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_FIX_QP, fix_qp, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_RegisterTdmBufDoneCallback(int channel, AWTdmBufferDoneCallback cb)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	channel_cxt->mTdmBufDoneCallback = cb;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

int AWVideoInput_ReturnTdmBuf(int channel, struct vin_isp_tdm_event_status* p_tdm_status)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	int ret = ioctl(channel_cxt->dev_fd, IOCTL_RETURN_TDM_BUF, p_tdm_status);
	if(ret != 0)
		aw_loge("failed!");

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

int AWVideoInput_GetTdmData(int channel, struct vin_isp_tdm_data* p_tdm_data)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	int ret = ioctl(channel_cxt->dev_fd, IOCTL_GET_TDM_DATA, p_tdm_data);
	if(ret != 0)
		aw_loge("failed!");

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  set qp range in encoding process. It is better to be called after AWVideoInput_Start().

  VideoInputConfig includes qp_range, and is set to venclib in AWVideoInput_Start(), which calls
  VENC_IndexParamH264Param. So this api should be called after AWVideoInput_Start(), this api will calls
  VENC_IndexParamH264QPRange.
*/
int AWVideoInput_SetQpRange(int channel, VencQPRange *qp_range)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetQpRange\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetQpRange: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	int ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_QP_RANGE, qp_range);
	if(ret != 0)
	{
		aw_loge("IOCTL SET_QP_RANGE failed, i_qp = %d ~ %d, p_qp = %d ~ %d",
				qp_range->nMinqp, qp_range->nMaxqp, qp_range->nMinPqp, qp_range->nMaxPqp);
	}
	else
		memcpy(&channel_cxt->config.qp_range, qp_range, sizeof(VencQPRange));

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

int AWVideoInput_GetQpRange(int channel, VencQPRange *qp_range)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	memcpy(qp_range, &channel_cxt->config.qp_range, sizeof(VencQPRange));

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  @param bitrate
    unit is bps, not kbps.
*/
int AWVideoInput_SetBitrate(int channel, int bitrate)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetBitrate\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetBitrate: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);


	int ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_BITRATE, bitrate);
	if(ret != 0)
		aw_loge("IOCTL SET_BITRATE failed, bitrate = %d", bitrate);
	else
		channel_cxt->config.bitrate = bitrate;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  @param nMbRcMoveStatus ref to MoveStatus
*/
int AWVideoInput_SetEnIFrmMbRcMoveStatus(int channel, int nMbRcMoveStatus)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_MB_RC_MOVE_STATUS, nMbRcMoveStatus,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetJpgQuality(int channel, int nQuality)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	int ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_JPEG_QUALITY, nQuality);

	if(ret != 0)
		aw_loge("failed, nQuality = %d", nQuality);
	else
		channel_cxt->config.jpg_quality = nQuality;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

/**
  @return
    unit: bps, not kbps
*/
int AWVideoInput_GetBitrate(int channel)
{
	int cur_bitrate = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	cur_bitrate = channel_cxt->config.bitrate;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return cur_bitrate;
}

/**
  change rt_vi_component dst output frameRate. such as 1 ~ 15 fps

  This fps is also used as venc dst framerate.
*/
int AWVideoInput_SetFps(int channel, int fps)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetBitrate\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetFps: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);


	int ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_FPS, fps);
	if(ret != 0)
		aw_loge("IOCTL SET_FPS failed, bitrate = %d", fps);
	else
		channel_cxt->config.fps = fps;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

int AWVideoInput_GetFps(int channel)
{
	int cur_fps = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	cur_fps = channel_cxt->config.fps;

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return cur_fps;
}

int AWVideoInput_SetVbrParam(int channel, VencVbrParam *pvbr_param)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetVbrParam\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetVbrParam: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	int ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_VBR_PARAM, pvbr_param);
	if(ret != 0)
		aw_loge("IOCTL SET_VBR_PARAM failed, pvbr_param = %p", pvbr_param);
	else
		memcpy(&channel_cxt->vbr_param, pvbr_param, sizeof(VencVbrParam));

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;

}

int AWVideoInput_GetVbrParam(int channel, VencVbrParam *pvbr_param)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);

	memcpy(pvbr_param, &channel_cxt->vbr_param, sizeof(VencVbrParam));

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);

	return 0;
}

int AWVideoInput_GetSumMad(int channel)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call GetSumMbInfo\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("GetSumMbInfo: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	VencMBSumInfo mMbSumInfo;

	memset(&mMbSumInfo, 0, sizeof(VencMBSumInfo));

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_SUM_MB_INFO, &mMbSumInfo, &channel_cxt->mutex);
	return mMbSumInfo.avg_mad;
}

int AWVideoInput_GetMotionSearchResult(int channel, VencMotionSearchResult* pMotionSearchResult)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ENC_MOTION_SEARCH_RESULT, pMotionSearchResult, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetSuperFrameParam(int channel, VencSuperFrameConfig* pSuperFrameConfig)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_VENC_SUPER_FRAME_PARAM, pSuperFrameConfig, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetMotionSearchParam(int channel, VencMotionSearchParam* pMotionSearchParam)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ENC_MOTION_SEARCH_PARAM, pMotionSearchParam, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_GetMotionSearchParam(int channel, VencMotionSearchParam* pMotionSearchParam)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ENC_MOTION_SEARCH_PARAM, pMotionSearchParam, &channel_cxt->mutex);
	return 0;
}


/**
  @param pRoiConfigs
      It is an array. RTVencROIConfig stRoiConfigs[MAX_ROI_AREA];
*/
int AWVideoInput_SetRoi(int channel, VencROIConfig* pRoiConfigs)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ROI, pRoiConfigs, &channel_cxt->mutex);
	return 0;
}
/*
int AWVideoInput_SetGdc(int channel, sGdcParam* pGdcConfig)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_GDC, pGdcConfig, &channel_cxt->mutex);
	return 0;
}
*/
/**
  @param rotate_angle
    value is: 0, 90, 180, 270.
*/
int AWVideoInput_SetRotate(int channel, int rotate_angle)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ROTATE, rotate_angle,
		&channel_cxt->mutex);
	return 0;
}

/**
  获取h264或h265码流的spspps信息.
  必须在AWVideoInput_Start()之后调用，内核视频编码库是在AWVideoInput_Start()内初始化，在AWVideoInput_Configure()内被创建。

  @param channel
    vipp的通道号，这里也用来代表编码通道号。
  @param pSpsPpsInfo
    caller传入，不重新分配内存，buf指针指向AWChannel_cxt->sps_pps_data->buffer

  @return
    0:success
    -1:fail
*/
int AWVideoInput_GetSpsPpsInfo(int channel, sps_pps_data_info *pSpsPpsInfo)
{
	int ret = 0;
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);

	if(channel_cxt->config.encodeType == RT_VENC_CODEC_H264 || channel_cxt->config.encodeType == RT_VENC_CODEC_H265)
	{
		if(channel_cxt->sps_pps_data.bInit == 0)
		{
			ret = get_sps_pps_data(channel_cxt);
			if(ret != 0)
			{
				aw_loge("fatal error! get spspps fail:%d", ret);
			}
		}
		if(channel_cxt->sps_pps_data.bInit)
		{
			pSpsPpsInfo->bInit = channel_cxt->sps_pps_data.bInit;
			pSpsPpsInfo->buf = channel_cxt->sps_pps_data.buf;
			pSpsPpsInfo->size = channel_cxt->sps_pps_data.size;
			ret = 0;
		}
		else
		{
			aw_loge("fatal error! spspps is got fail");
			ret = -1;
		}
	}
	else
	{
		aw_loge("fatal error! encodeType[%d] not support get spspps!", channel_cxt->config.encodeType);
		ret = -1;
	}

	PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);

	return ret;
}

int AWVideoInput_SetRecRefLbcMode(int channel, eVeLbcMode rec_lbc_mode)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_REC_REF_LBC_MODE, rec_lbc_mode, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetWeakTextTh(int channel, RTVenWeakTextTh *pWeakTextureTh)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_WEAK_TEXT_TH, pWeakTextureTh,
		&channel_cxt->mutex);
	return 0;
}

/*
int AWVideoInput_SetRegionD3DParam(int channel, RTVencRegionD3DParam *pRegionD3DParam)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_REGION_D3D_PARAM, pRegionD3DParam,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_GetRegionD3DResult(int channel, RTVencRegionD3DResult *pRegionD3DResult)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_REGION_D3D_RESULT, pRegionD3DResult,
		&channel_cxt->mutex);
	return 0;
}
*/

int AWVideoInput_SetChromaQPOffset(int channel, int nChromaQpOffset)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_CHROMA_QP_OFFSET, nChromaQpOffset,
		&channel_cxt->mutex);
	return 0;
}

/**
  set decoding flag to vencLib. It is recommended to call it before AWVideoInput_Start(), after AWVideoInput_Configure().

  When vencLib knows decoder is running, it will do not start to encode when in blanking interval. To avoid v853 ve
  online encoding bug.

  @param channel
    venc channel in AWVideoInput.
  @param bEncAndDecCase
    1: decoder is exist.
    0: no decoder.

  @return
    0: success
   -1: fail
*/
int AWVideoInput_SetEncAndDecCase(int channel, int bEncAndDecCase)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ENC_AND_DEC_CASE, bEncAndDecCase,
		&channel_cxt->mutex);
	return 0;
}


int AWVideoInput_SetH264ConstraintFlag(int channel, VencH264ConstraintFlag *pConstraintFlag)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_H264_CONSTRAINT_FLAG, pConstraintFlag, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetVe2IspD2DLimit(int channel, VencVe2IspD2DLimit *pD2DLimit)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_VE2ISP_D2D_LIMIT, pD2DLimit, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_EnableSmallSearchRange(int channel, int enable)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_EN_SMALL_SEARCH_RANGE, enable,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetForceConfWin(int channel, VencForceConfWin *pConfWin)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_FORCE_CONF_WIN, pConfWin, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetRotVe2Isp(int channel, VencRotVe2Isp *pRotVe2Isp)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ROT_VE2ISP, pRotVe2Isp, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetInsertData(int channel, VencInsertData *pInsertData)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_INSERT_DATA, pInsertData, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_GetInsertDataBufStatus(int channel, VENC_BUF_STATUS *pStatus)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_INSERT_DATA_BUF_STATUS, pStatus, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetChmoraGray(int channel, int enable_gray)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_GRAY, enable_gray,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_Set2dNR(int channel, s2DfilterParam *p_2dnr_param)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_2DNR, p_2dnr_param, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_Set3dNR(int channel, int b_en)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_3DNR, b_en,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetWbYuv(int channel, WbYuvFuncInfo *pWbYuvFuncInfo, sWbYuvParam *pWbYuvParam, int dst_w, int dst_h)
{
    //center point alignment
    pWbYuvParam->sWbYuvcrop.nTop = (rt_ALIGN_XXB(16, dst_h)/2 - pWbYuvParam->sWbYuvcrop.nHeight/2);
    pWbYuvParam->sWbYuvcrop.nLeft = (rt_ALIGN_XXB(16, dst_w)/2 - pWbYuvParam->sWbYuvcrop.nWidth/2);

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}
	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];
	channel_cxt->p_wbyuv_info = pWbYuvFuncInfo;

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_WB_YUV, pWbYuvParam, &channel_cxt->mutex);
    unsigned int ThumbScale = 0;

    if(pWbYuvParam->scalerRatio == VENC_ISP_SCALER_0)
        ThumbScale = 0;
    else if(pWbYuvParam->scalerRatio == VENC_ISP_SCALER_HALF)
        ThumbScale = 1;
    else if(pWbYuvParam->scalerRatio == VENC_ISP_SCALER_QUARTER)
        ThumbScale = 2;
    else if(pWbYuvParam->scalerRatio == VENC_ISP_SCALER_EIGHTH)
        ThumbScale = 3;

    unsigned int nAlignW = rt_ALIGN_XXB(16, dst_w) >> ThumbScale;
    unsigned int nAlignH = rt_ALIGN_XXB(16, dst_h) >> ThumbScale;

    if(pWbYuvParam->bEnableCrop)
    {
        nAlignW = rt_ALIGN_XXB(16, pWbYuvParam->sWbYuvcrop.nWidth);
        nAlignH = rt_ALIGN_XXB(16, pWbYuvParam->sWbYuvcrop.nHeight);
    }

    pWbYuvFuncInfo->yuvSize  = nAlignW*nAlignH*3/2;
    aw_logd("%d %d %d", nAlignW, nAlignH, pWbYuvFuncInfo->yuvSize);
    pWbYuvFuncInfo->yuvBuf = calloc(1, pWbYuvFuncInfo->yuvSize);
    if(pWbYuvFuncInfo->yuvBuf == NULL)
    {
        aw_loge("malloc failed, size = %d", pWbYuvFuncInfo->yuvSize);
        return -1;
    }
    if(pWbYuvFuncInfo->wbyuv_file)
    {
        return 0;
    }
    char wb_yuv_name[128];
    sprintf(wb_yuv_name, "/mnt/extsd/v821/wb_%dx%d.yuv",nAlignW, nAlignH);
    pWbYuvFuncInfo->wbyuv_file = fopen(wb_yuv_name, "wb");
    if(pWbYuvFuncInfo->wbyuv_file == NULL)
    {
        aw_logw("open file failed : %s", wb_yuv_name);
    }

	return 0;
}

int AWVideoInput_SaveWbYuv(int channel, WbYuvFuncInfo *pWbYuvFuncInfo)
{
    int ret = 0;
    RTVencThumbInfo mThumbInfo;
    memset(&mThumbInfo, 0, sizeof(RTVencThumbInfo));

    mThumbInfo.pThumbBuf    = pWbYuvFuncInfo->yuvBuf;
    mThumbInfo.nThumbSize   = pWbYuvFuncInfo->yuvSize;
    mThumbInfo.bWriteToFile = 0;

    aw_logd("yuvBuf = %p, yuvSize = %d, file = %p",
        pWbYuvFuncInfo->yuvBuf, pWbYuvFuncInfo->yuvSize, pWbYuvFuncInfo->wbyuv_file);

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&channel_cxt->mutex);
	ret = ioctl(channel_cxt->dev_fd, IOCTL_GET_WB_YUV, &mThumbInfo);
	pthread_mutex_unlock(&channel_cxt->mutex);

	if (ret == 0) {
		if(pWbYuvFuncInfo->wbyuv_file)
			fwrite(pWbYuvFuncInfo->yuvBuf, pWbYuvFuncInfo->yuvSize, 1, pWbYuvFuncInfo->wbyuv_file);
		else
			aw_logd("wbyuv_file[%p] is null", pWbYuvFuncInfo->wbyuv_file);
	} else {
		aw_logw("wb yuv maybe not ready.");
	}

	return ret;
}

int AWVideoInput_DeInitWbYuv(int channel, WbYuvFuncInfo *pWbYuvFuncInfo)
{
    sWbYuvParam mWbYuvParam;
    memset(&mWbYuvParam, 0, sizeof(sWbYuvParam));
    mWbYuvParam.bEnableWbYuv = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_WB_YUV, &mWbYuvParam, &channel_cxt->mutex);
    if(pWbYuvFuncInfo->wbyuv_file)
        fclose(pWbYuvFuncInfo->wbyuv_file);

    if(pWbYuvFuncInfo->yuvBuf)
    {
        free(pWbYuvFuncInfo->yuvBuf);
    }
	free(pWbYuvFuncInfo);
    return 0;
}

int AWVideoInput_SetPIntraRefresh(int channel, VencCyclicIntraRefresh* pIntraRefresh)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_CYCLIC_INTRA_REFRESH, pIntraRefresh, &channel_cxt->mutex);
	if (pIntraRefresh->bEnable) {
		int en_pIntraRefresh = pIntraRefresh->bEnable;
		ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_P_FRAME_INTRA, en_pIntraRefresh, &channel_cxt->mutex);
	}

	return 0;
}

/**
  call rtmedia to drop <n> frames actively in rt_venc_comp.

  when rt_venc receives this command, it will plus dropNum, then drop frames not to encode.
*/
int AWVideoInput_DropFrame(int channel, int nDropNum)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("fatal error! g_videoInput_cxt is null");
		return -1;
	}
	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("fatal error! the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_DROP_FRAME, nDropNum,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetCameraMoveStatus(int channel, eCameraStatus camera_move_status)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_CAMERA_MOVE_STATUS, camera_move_status, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetCrop(int channel, VencCropCfg *crop_info)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_CROP, crop_info, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetRegionLink(int channel, sRegionLinkParam *p_region_link)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_REGION_DETECT_LINK, p_region_link, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_GetRegionLink(int channel, sRegionLinkParam *p_region_link)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_REGION_DETECT_LINK, p_region_link, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetVencTargetBitsClipParam(int channel, VencTargetBitsClipParam *target_bits_clop_param)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_VENC_TARTGET_BITS_CLIP_PARAM, target_bits_clop_param, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetMbMapParam(int channel, RTVencMbMapParam *mb_map_param)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_MB_MAP_PARAM, mb_map_param, &channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetIspFaceAeCfg(int channel, AWVideoInput_FaceAeInfo FaceAeInfo, AWVideoInput_VideoSrcRes Res)
{
	int ret = 0, real_vaild_cnt, i;
	RTIspCtrlAttr isp_ctrl_attr;
	AWVideoInput_VideoPoint PtRightBottom[FASTBOOT_AE_FACE_MAX_NUM];

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetIspAttrCfg\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetIspAttrCfg: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	if (FaceAeInfo.enable == 1) {
		if (FaceAeInfo.vaild_face_num < 0) {
			aw_loge("face_num = %d is < 0, please check it!\n", FaceAeInfo.vaild_face_num);
			return -1;
		} else if (FaceAeInfo.vaild_face_num > FASTBOOT_AE_FACE_MAX_NUM) {
			aw_logw("vaild_face_num:%d > FASTBOOT_AE_FACE_MAX_NUM:%d, it will only use %d face_roi!",
			FaceAeInfo.vaild_face_num, FASTBOOT_AE_FACE_MAX_NUM, FASTBOOT_AE_FACE_MAX_NUM);
			FaceAeInfo.vaild_face_num = FASTBOOT_AE_FACE_MAX_NUM;
		}

		/* reset face_ae_cfg_load for detect */
		memset(&isp_ctrl_attr, 0, sizeof(RTIspCtrlAttr));
		/* parser face_roi */
		for (i = 0, real_vaild_cnt = 0; i < FaceAeInfo.vaild_face_num; i++) {
			/* calc PtRightBottom */
			PtRightBottom[i].x = FaceAeInfo.face_roi_rgn[i].nLeft + FaceAeInfo.face_roi_rgn[i].nWidth;
			PtRightBottom[i].y = FaceAeInfo.face_roi_rgn[i].nTop + FaceAeInfo.face_roi_rgn[i].nHeight;
			/* check area */
			if ((FaceAeInfo.face_roi_rgn[i].nLeft > Res.src_width) || (FaceAeInfo.face_roi_rgn[i].nTop > Res.src_height) ||
				(PtRightBottom[i].x > Res.src_width) || (PtRightBottom[i].y > Res.src_height) ||
				(FaceAeInfo.face_roi_rgn[i].nLeft == PtRightBottom[i].x && FaceAeInfo.face_roi_rgn[i].nTop == PtRightBottom[i].y)) {
				aw_loge("face_ae_cfg_load.face_ae_coor[%d]: (%d, %d) (%d, %d), it is invalid coordinate from src:%d*%d, will lost it\n",
					i, FaceAeInfo.face_roi_rgn[i].nLeft, FaceAeInfo.face_roi_rgn[i].nTop,
					PtRightBottom[i].x, PtRightBottom[i].y, Res.src_width, Res.src_height);
				/* reset this face_ae_coor */
				memset(&isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[i], 0, sizeof(struct isp_h3a_coor_win));
			} else {
				/* calc vaild face_roi */
				isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].x1 = (int)(FaceAeInfo.face_roi_rgn[i].nLeft * 2000 / Res.src_width  - 1000 );
				isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].y1 = (int)(FaceAeInfo.face_roi_rgn[i].nTop * 2000 / Res.src_height - 1000 );
				isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].x2 = (int)(PtRightBottom[i].x * 2000 / Res.src_width	- 1000 );
				isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].y2 = (int)(PtRightBottom[i].y * 2000 / Res.src_height - 1000 );
//#define PRINT_INFO
#ifdef PRINT_INFO
				aw_logd("face_ae_cfg_load.face_ae_coor[%d]: (%d, %d) & (%d, %d) -> (%d, %d) (%d, %d)\n", i,
				FaceAeInfo.face_roi_rgn[i].nLeft, FaceAeInfo.face_roi_rgn[i].nTop,
				PtRightBottom[i].x, PtRightBottom[i].y,
				isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].x1, isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].y1,
				isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].x2, isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_coor[real_vaild_cnt].y2);
#endif
				real_vaild_cnt++;
		    }
		}

		if (real_vaild_cnt > FASTBOOT_AE_FACE_MAX_NUM || real_vaild_cnt < 0) {
		    aw_loge("real_vaild_num = %d, it will not do faceAE, please check face_roi!\n", real_vaild_cnt);
		    return -1;
		} else if (real_vaild_cnt == 0) {
		    aw_logd("real_vaild_num = %d, it will recover AE\n", real_vaild_cnt);
		}

		isp_ctrl_attr.isp_attr_cfg.ae_face_info.vaild_face_cnt = real_vaild_cnt;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_tolerance = FaceAeInfo.face_ae_tolerance;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_speed = FaceAeInfo.face_ae_speed;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_target = FaceAeInfo.face_ae_target;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_delay_cnt = FaceAeInfo.face_ae_delay_cnt;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_up_percent = FaceAeInfo.face_up_percent;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_down_percent = FaceAeInfo.face_down_percent;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_block_num_thrd = FaceAeInfo.ae_face_block_num_thrd;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_block_weight = FaceAeInfo.ae_face_block_weight;
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_over_face_max_exp_control = FaceAeInfo.ae_over_face_max_exp_control;
		if (real_vaild_cnt != 0) {
			memcpy(&isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_win_weight, &FaceAeInfo.ae_face_win_weight,
				FASTBOOT_AE_FACE_WIN_WEIGHT_LENGTH * sizeof(unsigned short));
			memcpy(&isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_pos_weight, &FaceAeInfo.ae_face_pos_weight,
				FASTBOOT_AE_FACE_POS_WEIGHT_LENGTH * sizeof(int));
		}
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.enable = true;
	} else {
		aw_logd("It will disable faceAE!\n");
		isp_ctrl_attr.isp_attr_cfg.ae_face_info.enable = false;
	}

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_ISP_ATTR_CFG, &isp_ctrl_attr,
		&channel_cxt->mutex);
	return ret;
}

int AWVideoInput_GetIspFaceAeCfg(int channel, AWVideoInput_FaceAeInfo *FaceAeInfo)
{
	int ret = 0;
	RTIspCtrlAttr isp_ctrl_attr;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null when call SetIspAttrCfg\n");
		return -1;
	}

	if (!FaceAeInfo) {
		aw_loge("FaceAeInfo is NULL!\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("SetIspAttrCfg: the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	memset(&isp_ctrl_attr, 0, sizeof(RTIspCtrlAttr));
	isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_AE_FACE_CFG;
	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ISP_ATTR_CFG, &isp_ctrl_attr, &channel_cxt->mutex);
	FaceAeInfo->enable = isp_ctrl_attr.isp_attr_cfg.ae_face_info.enable;
	FaceAeInfo->vaild_face_num = isp_ctrl_attr.isp_attr_cfg.ae_face_info.vaild_face_cnt;
	FaceAeInfo->face_ae_tolerance = isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_tolerance;
	FaceAeInfo->face_ae_speed = isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_speed;
	FaceAeInfo->face_ae_target = isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_target;
	FaceAeInfo->face_ae_delay_cnt = isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_ae_delay_cnt;
	FaceAeInfo->face_up_percent = isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_up_percent;
	FaceAeInfo->face_down_percent = isp_ctrl_attr.isp_attr_cfg.ae_face_info.face_down_percent;
	FaceAeInfo->ae_face_block_num_thrd = isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_block_num_thrd;
	FaceAeInfo->ae_face_block_weight = isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_block_weight;
	FaceAeInfo->ae_over_face_max_exp_control = isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_over_face_max_exp_control;
	memcpy(&FaceAeInfo->ae_face_win_weight, &isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_win_weight, FASTBOOT_AE_FACE_WIN_WEIGHT_LENGTH * sizeof(unsigned short));
	memcpy(&FaceAeInfo->ae_face_pos_weight, &isp_ctrl_attr.isp_attr_cfg.ae_face_info.ae_face_pos_weight, FASTBOOT_AE_FACE_POS_WEIGHT_LENGTH * sizeof(int));

	return ret;
}

int AWVideoInput_GetISPReg(int channel, VIN_ISP_REG_GET_CFG *cfg_ptr)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_GET_ISP_REG, cfg_ptr,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetTdmDropFrame(int channel, unsigned int drop_num)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_TDM_DROP_FRAME, &drop_num,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetInputBitWidthStart(int channel, enum set_bit_width bit_width)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_INPUT_BIT_WIDTH_START, &bit_width,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetInputBitWidthStop(int channel, enum set_bit_width bit_width)
{
	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

	ioctl_lock(channel_cxt->dev_fd, IOCTL_SET_INPUT_BIT_WIDTH_STOP, &bit_width,
		&channel_cxt->mutex);
	return 0;
}

int AWVideoInput_SetVbrOptParam(int channel, VencVbrOptParam *pVbrOptParam)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);

	ret = ioctl(cur_channel->dev_fd, IOCTL_SET_VBR_OPT_PARAM, pVbrOptParam);
	if(ret != 0)
		aw_loge("IOCTL SET_VBR_OPT_PARAM failed");
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

int AWVideoInput_GetVbrOptParam(int channel, VencVbrOptParam *pVbrOptParam)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);

	ret = ioctl(cur_channel->dev_fd, IOCTL_GET_VBR_OPT_PARAM, pVbrOptParam);
	if(ret != 0)
		aw_loge("IOCTL GET_VBR_OPT_PARAM failed");
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

/**
  set sei params to AWVideoInput.

  must be called after AWVideoInput_Configure() (state >=VIDEO_INPUT_STATE_CONFIGED)

  when use FollowShellSet, user can echo rtmediaChn to file "/tmp/sei_rtmedia_chn", then AWVideoInput parse it to get
  rtmediaChn which want to enable sei. E.g., echo "0 2 5" > /tmp/sei_rtmedia_chn, then rtmediaChn0, rtmediaChn2,
  rtmediaChn5 will enable sei.
*/
int AWVideoInput_VENC_ConfigSEI(int channel, AWVideoInput_SeiAttr *pAttr)
{
	int result = 0;
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	if ((cur_channel->stSeiAttr.eSeiEnableSetting != AWVideoInput_SeiFollowShellSet)
		&& (pAttr->eSeiEnableSetting != AWVideoInput_SeiFollowShellSet))
	{
		pthread_mutex_lock(&cur_channel->mutex);
		config_RT_VENC_SEI_ATTR_By_AWVideoInput_SeiAttr(&cur_channel->stRtVencSeiAttr, pAttr, false);
		aw_logd("AWChn[%d] set seiAttr enable:%d", cur_channel->id, cur_channel->stRtVencSeiAttr.bEnable);
		ret = ioctl(cur_channel->dev_fd, IOCTL_SET_VENC_SEI_ATTR, &cur_channel->stRtVencSeiAttr);
		if(ret != 0)
		{
			aw_loge("fatal error! AWChn[%d] IOCTL SET_VENC_SEI_ATTR failed", cur_channel->id);
		}
		memcpy(&cur_channel->stSeiAttr, pAttr, sizeof(AWVideoInput_SeiAttr));
		pthread_mutex_unlock(&cur_channel->mutex);
	}
	else
	{
		if (AWVideoInput_SeiFollowShellSet == pAttr->eSeiEnableSetting) // disable/enable/followShellSet -> followShellSet
		{
			memcpy(&cur_channel->stSeiAttr, pAttr, sizeof(AWVideoInput_SeiAttr));
			//sei detect thread idle->executing.
			if (AWRTCommonState_Idle == cur_channel->eSeiDetectShellSetThreadState)
			{
				AwRtMessage msg;
				InitAwRtMessage(&msg);
				msg.messageId = (int)AWRTCommonMstType_SetState;
				msg.para0 = AWRTCommonState_Executing;
				msg.pReply = CreateAwRtMessageReply();
				ret = aw_message_queue_postMessage(cur_channel->pSeiMsgQueue, &msg);
				if (ret != 0)
				{
					aw_loge("fatal error! AWChn[%d] post messageId[%d] fail[%d]", cur_channel->id, msg.messageId, ret);
				}
				while (1)
				{
					ret = awrt_sem_down_timedwait(&msg.pReply->ReplySem, 5000);
					if (ret != 0)
					{
						aw_loge("fatal error! AWChn[%d] cmd[%d] wait reply fail[0x%x]", cur_channel->id, msg.messageId, ret);
					}
					else
					{
						break;
					}
				}
				aw_logv("AWChn[%d] cmd[%d] receive reply ret: %d!", cur_channel->id, msg.messageId, msg.pReply->ReplyResult);
				DeleteAwRtMessageReply(msg.pReply);
				msg.pReply = NULL;
			}
			else if (AWRTCommonState_Executing == cur_channel->eSeiDetectShellSetThreadState)
			{
				aw_logd("AWChn[%d] SeiDetectThread already in state executing", cur_channel->id);
			}
			else
			{
				aw_loge("fatal error! AWChn[%d] SeiDetectThread state[%d] wrong", cur_channel->id,
					cur_channel->eSeiDetectShellSetThreadState);
			}
		}
		else //followShellSet -> disable/enable
		{
			//sei detect thread executing->idle
			if (cur_channel->eSeiDetectShellSetThreadState != AWRTCommonState_Executing)
			{
				aw_loge("fatal error! AWChn[%d] SeiDetectThread state[%d] wrong", cur_channel->id,
					cur_channel->eSeiDetectShellSetThreadState);
			}
			AwRtMessage msg;
			InitAwRtMessage(&msg);
			msg.messageId = (int)AWRTCommonMstType_SetState;
			msg.para0 = AWRTCommonState_Idle;
			msg.pReply = CreateAwRtMessageReply();
			ret = aw_message_queue_postMessage(cur_channel->pSeiMsgQueue, &msg);
			if (ret != 0)
			{
				aw_loge("fatal error! AWChn[%d] post messageId[%d] fail[%d]", cur_channel->id, msg.messageId, ret);
			}
			while (1)
			{
				ret = awrt_sem_down_timedwait(&msg.pReply->ReplySem, 5000);
				if (ret != 0)
				{
					aw_loge("fatal error! AWChn[%d] cmd[%d] wait reply fail[0x%x]", cur_channel->id, msg.messageId, ret);
				}
				else
				{
					break;
				}
			}
			aw_logv("AWChn[%d] cmd[%d] receive reply ret: %d!", cur_channel->id, msg.messageId, msg.pReply->ReplyResult);
			DeleteAwRtMessageReply(msg.pReply);
			msg.pReply = NULL;

			// disable/enable sei
			pthread_mutex_lock(&cur_channel->mutex);
			config_RT_VENC_SEI_ATTR_By_AWVideoInput_SeiAttr(&cur_channel->stRtVencSeiAttr, pAttr, false);
			aw_logd("AWChn[%d] set seiAttr enable:%d", cur_channel->id, cur_channel->stRtVencSeiAttr.bEnable);
			ret = ioctl(cur_channel->dev_fd, IOCTL_SET_VENC_SEI_ATTR, &cur_channel->stRtVencSeiAttr);
			if(ret != 0)
			{
				aw_loge("fatal error! AWChn[%d] IOCTL SET_VENC_SEI_ATTR failed", cur_channel->id);
			}
			memcpy(&cur_channel->stSeiAttr, pAttr, sizeof(AWVideoInput_SeiAttr));
			pthread_mutex_unlock(&cur_channel->mutex);
		}
	}
	return result;
}

/**
  User initiative get stream instead of get stream by callback.
  Only be used when output mode is OUTPUT_MODE_ENCODE_FILE_YUV or OUTPUT_MODE_ENCODE_OUTSIDE_YUV.
  must be called after AWVideoInput_Start().

  @return
    0: success
    others: fail
**/
int AWVideoInput_GetStreamData(int channel, AWVideoInput_StreamInfo *pStreamInfo)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL || !pStreamInfo)
	{
		aw_loge("g_videoInput_cxt or pStreamInfo[%p] is null", pStreamInfo);
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt *cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);
	if (cur_channel->config.output_mode != OUTPUT_MODE_ENCODE_FILE_YUV
		&& cur_channel->config.output_mode != OUTPUT_MODE_ENCODE_OUTSIDE_YUV)
	{
		pthread_mutex_unlock(&cur_channel->mutex);
		aw_logw("channel[%d] wrong output mode 0x%x", channel, cur_channel->config.output_mode);
		return -1;
	}
	STREAM_DATA_INFO stStreamData;
	ret = ioctl(cur_channel->dev_fd, IOCTL_GET_STREAM_DATA, &stStreamData);
	if(0 == ret)
	{
		if (0 == cur_channel->vbv_buffer.bInit)
		{
			aw_loge("fatal error! channel[%d] vbv_buffer not init", channel);
		}
		unsigned char *vbv_start_buf = cur_channel->vbv_buffer.virBuf;
		memset(pStreamInfo, 0, sizeof(AWVideoInput_StreamInfo));
		pStreamInfo->pts = stStreamData.pts;
		if(stStreamData.size0 > 0)
		{
			pStreamInfo->data0 = vbv_start_buf + stStreamData.offset0;
			pStreamInfo->size0 = stStreamData.size0;
		}
		else
		{
			aw_loge("fatal error! channel[%d] why size0 is 0?", channel);
		}
		if(stStreamData.size1 > 0)
		{
			pStreamInfo->data1 = vbv_start_buf + stStreamData.offset1;
			pStreamInfo->size1 = stStreamData.size1;
		}
		if(stStreamData.size2 > 0)
		{
			pStreamInfo->data2 = vbv_start_buf + stStreamData.offset2;
			pStreamInfo->size2 = stStreamData.size2;
		}
		if(stStreamData.keyframe_flag == 1
			&& (cur_channel->config.encodeType == RT_VENC_CODEC_H264 || cur_channel->config.encodeType == RT_VENC_CODEC_H265)
			&& cur_channel->sps_pps_data.bInit == 1
			&& cur_channel->b_insert_sps_pps)
		{
			pStreamInfo->sps_pps_buf = cur_channel->sps_pps_data.buf;
			pStreamInfo->sps_pps_size = cur_channel->sps_pps_data.size;
			pStreamInfo->b_insert_sps_pps = 1;
		}
		pStreamInfo->keyframe_flag = stStreamData.keyframe_flag;
		pStreamInfo->id = stStreamData.id;
		pStreamInfo->nDataNum = stStreamData.nDataNum;
		memcpy(pStreamInfo->stPackInfo, stStreamData.stPackInfo, sizeof(pStreamInfo->stPackInfo));

		pStreamInfo->channel_id = cur_channel->id;
	}
	else
	{
		aw_loge("channel[%d] IOCTL GET_STREAM_DATA failed", channel);
	}
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

/**
  User initiative release got stream.
  Only be used when output mode is OUTPUT_MODE_ENCODE_FILE_YUV or OUTPUT_MODE_ENCODE_OUTSIDE_YUV.

  @return
    0: success
    others: fail
**/
int AWVideoInput_ReturnStreamData(int channel, AWVideoInput_StreamInfo *pStreamInfo)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL || !pStreamInfo)
	{
		aw_loge("g_videoInput_cxt or pStreamInfo[%p] is null", pStreamInfo);
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);
	if (cur_channel->config.output_mode != OUTPUT_MODE_ENCODE_FILE_YUV
		&& cur_channel->config.output_mode != OUTPUT_MODE_ENCODE_OUTSIDE_YUV)
	{
		pthread_mutex_unlock(&cur_channel->mutex);
		aw_logw("channel[%d] wrong output mode 0x%x", channel, cur_channel->config.output_mode);
		return -1;
	}
	STREAM_DATA_INFO stStreamData;
	memset(&stStreamData, 0, sizeof(stStreamData));
	stStreamData.id = pStreamInfo->id;
	ret = ioctl(cur_channel->dev_fd, IOCTL_RETURN_STREAM_DATA, &stStreamData);
	if(ret != 0)
	{
		aw_loge("channel[%d] IOCTL RETURN_STREAM_DATA failed", channel);
	}
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

/**
  Get encode vbv buffer info.
  Only be used when output mode is OUTPUT_MODE_ENCODE_FILE_YUV or OUTPUT_MODE_ENCODE_OUTSIDE_YUV.

  @param vbv_info
    KERNEL_VBV_BUFFER_INFO include vencode vbv buffer share_fd and size.

  @return
    0: success
    others: fail
**/
int AWVideoInput_GetVbvBufferInfo(int channel, KERNEL_VBV_BUFFER_INFO *vbv_info)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);
	if (cur_channel->config.output_mode != OUTPUT_MODE_ENCODE_FILE_YUV
        && cur_channel->config.output_mode != OUTPUT_MODE_ENCODE_OUTSIDE_YUV) {
		pthread_mutex_unlock(&cur_channel->mutex);
		aw_logw("wrong output mode 0x%x", cur_channel->config.output_mode);
		return -1;
	}
	ret = ioctl(cur_channel->dev_fd, IOCTL_GET_VBV_BUFFER_INFO, vbv_info);
	if(ret != 0)
	{
		aw_loge("IOCTL RETURN_STREAM_DATA failed");
	}
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

/**
  set camera low power mode, must be camera driver support.

  @param cfg
    camera lowpw cnfiguration.

  @return
    0: success
    others: fail
**/
int AWVideoInput_SetCameraLowPowerMode(int channel, struct sensor_lowpw_cfg *cfg)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);
	ret = ioctl(cur_channel->dev_fd, IOCTL_SET_CAMERA_LOW_POWER_MODE, cfg);
	if(ret != 0)
	{
		aw_loge("IOCTL IOCTL_SET_CAMERA_LOW_POWER_EN failed");
	}
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

int AWVideoInput_SetSharpParam(int channel, sEncppSharpParam *sharp_param)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);
	ret = ioctl(cur_channel->dev_fd, IOCTL_SET_VENC_SHARP_PARAM, sharp_param);
	if(ret != 0)
	{
		aw_loge("IOCTL IOCTL_SET_VENC_SHARP_PARAM failed");
	}
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

int AWVideoInput_GetSharpParam(int channel, sEncppSharpParam *sharp_param)
{
	int ret = 0;

	if(g_videoInput_cxt == NULL)
	{
		aw_loge("g_videoInput_cxt is null\n");
		return -1;
	}

	if(channel >= VIDEO_INPUT_CHANNEL_NUM)
	{
		aw_loge("the channel[%d] overflow\n", channel);
		return -1;
	}
	AWChannel_cxt* cur_channel = &g_videoInput_cxt->channel_cxt[channel];

	pthread_mutex_lock(&cur_channel->mutex);
	ret = ioctl(cur_channel->dev_fd, IOCTL_GET_ISP_SHARP_PARAM, sharp_param);
	if(ret != 0)
	{
		aw_loge("IOCTL IOCTL_GET_ISP_SHARP_PARAM failed");
	}
	pthread_mutex_unlock(&cur_channel->mutex);

	return ret;
}

/**
  (operate venc) increase rt_venc comp receive frame number. rt_venc comp will receive <num> frames to encode.
  It works with channel_cxt->config.limit_venc_recv_frame.

  @param num
    increase encoding frame number.
  @return:
    0: success
    -1: fail
*/
int AWVideoInput_IncreaseEncodingFrames(int channel, int num)
{
    int result = 0;
    int ret;
    if(g_videoInput_cxt == NULL)
    {
        aw_loge("fatal error! g_videoInput_cxt is NULL when called");
        return -1;
    }
    if(channel >= VIDEO_INPUT_CHANNEL_NUM)
    {
        aw_loge("fatal error! channel[%d] overflow", channel);
        return -1;
    }
    AWChannel_cxt* channel_cxt = &g_videoInput_cxt->channel_cxt[channel];

    PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
    if ((VIDEO_INPUT_STATE_CONFIGED == channel_cxt->state) ||  (VIDEO_INPUT_STATE_EXCUTING == channel_cxt->state)
        || (VIDEO_INPUT_STATE_PAUSE == channel_cxt->state))
    {
        if (channel_cxt->config.limit_venc_recv_frame)
        {
            ret = ioctl(channel_cxt->dev_fd, IOCTL_VENC_INCREASE_RECV_FRAME, num);
            if(ret != 0)
            {
                aw_loge("fatal error! AWChn[%d] increase venc recv frame fail:%d", channel, ret);
                result = -1;
            }
        }
        else
        {
            aw_loge("fatal error! AWChn[%d] not limit venc recv frame!", channel);
            result = -1;
        }
    }
    else
    {
        aw_loge("fatal error! AWChn[%d] called in wrong state[%d]", channel, channel_cxt->state);
        result = -1;
    }
    PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);

    return result;
}

void* ChannelThread(void* param)
{
	AWChannel_cxt* channel_cxt = (AWChannel_cxt*)param;
	STREAM_DATA_INFO stream_data;
	int csi_status[VIDEO_INPUT_CHANNEL_NUM];
	int ret = 0;
	int try_get_vbv_buf_cnt = 0;
	AwRtMessage msg;
	int bget_stream_data_succ = 0;
	int err_cnt = 0;
	int64_t err_start_time = 0;
	int64_t wait_start_time = 0;
	int haved_exit = 0;
	fd_set socketFds;
	FD_ZERO(&socketFds);
	FD_SET(channel_cxt->mSockFd, &socketFds);

	InitAwRtMessage(&msg);
	memset(csi_status, 0, sizeof(int) * VIDEO_INPUT_CHANNEL_NUM);

	char strThreadName[32];
	sprintf(strThreadName, "AWVideoInput%d", channel_cxt->id);
	prctl(PR_SET_NAME, strThreadName);

	while(1)
	{
		if(aw_message_queue_tryGetMessage(channel_cxt->mq, &msg, 0) == 0)
		{
			if(msg.messageId == VIDEO_INPUT_CMD_PAUSE)
				channel_cxt->state = VIDEO_INPUT_STATE_PAUSE;
			else if(msg.messageId == VIDEO_INPUT_CMD_EXCUTING) {
				channel_cxt->state = VIDEO_INPUT_STATE_EXCUTING;
			}
			else if(msg.messageId == VIDEO_INPUT_CMD_EXIT)
				channel_cxt->state = VIDEO_INPUT_STATE_IDLE;

			if (msg.pReply)
			{
				msg.pReply->ReplyResult = 0;
				awrt_sem_up(&msg.pReply->ReplySem);
			}
			if (msg.pData)
			{
				free(msg.pData);
				msg.pData = NULL;
			}
		}
		//try to receive event from kernel rt_media.
		if(((channel_cxt->state == VIDEO_INPUT_STATE_PAUSE) || (channel_cxt->state == VIDEO_INPUT_STATE_EXCUTING))
			&& (channel_cxt->mSockFd >= 0))
		{
			while (1)
			{
				fd_set tmpRdFds = socketFds;
				struct timeval timeout = {0, 0};
				int nReadyCnt = select(channel_cxt->mSockFd+1, &tmpRdFds, NULL, NULL, &timeout);
				if(nReadyCnt > 0)
				{
					if(FD_ISSET(channel_cxt->mSockFd, &tmpRdFds))
					{
						RTCbEvent stEvent;
						ret = awVideoInput_ReceiveGENLRTCbEvent(channel_cxt, &stEvent);
						if(0 == ret)
						{
							switch(stEvent.eEventType)
							{
								case RTCB_EVENT_VENC_DROP_FRAME:
								{
									if(channel_cxt->mCallback)
									{
										channel_cxt->mCallback(channel_cxt->mpAppData, channel_cxt->id, AWVideoInput_Event_DropFrame, stEvent.nData1, 0,
											NULL);
									}
									break;
								}
								default:
								{
									aw_loge("fatal error! chn[%d] receive unknown event type:%d", channel_cxt->id, stEvent.eEventType);
									break;
								}
							}
						}
					}
				}
				else if(nReadyCnt < 0)
				{
					aw_loge("fatal error! chn[%d] select fail[%d]", channel_cxt->id, nReadyCnt);
					break;
				}
				else
					break;
			}
		}

		if(channel_cxt->state == VIDEO_INPUT_STATE_IDLE)
		{
			aw_logd("the state is idle, exit the thread\n");
			break;
		}
		else if(channel_cxt->state == VIDEO_INPUT_STATE_PAUSE)
		{
			if (channel_cxt->demo_wait_csi_ready) {
				pthread_mutex_lock(&channel_cxt->mutex);
				if (ioctl(channel_cxt->dev_fd, IOCTL_GET_CSI_STATUS, csi_status) != 0)
				{
					aw_loge("fatal error! ioctl get csi status failed!");
				}
				pthread_mutex_unlock(&channel_cxt->mutex);
				if (csi_status[channel_cxt->id]) {
					channel_cxt->demo_wait_csi_ready = 0;
					pthread_mutex_lock(&channel_cxt->mutex);
					if (ioctl(channel_cxt->dev_fd, IOCTL_START, channel_cxt->id) != 0)
					{
						aw_loge("fatal error! ioctl start failed!");
					}
					pthread_mutex_unlock(&channel_cxt->mutex);
					//* get share_fd of vbv buf from kernel;
					if(channel_cxt->vbv_buffer.bInit == 0)
					{
						if(init_vbv_buffer(channel_cxt) != 0)
						{
							aw_loge("fatal error! channel[%d] init vbv_buffer failed", channel_cxt->id);
						}
					}
					PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
					//* h264 and h265 encoder need get header data
					if(channel_cxt->sps_pps_data.bInit == 0
					   && (channel_cxt->config.encodeType == RT_VENC_CODEC_H264 || channel_cxt->config.encodeType == RT_VENC_CODEC_H265))
					{
						get_sps_pps_data(channel_cxt);
					}
					PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);
					channel_cxt->state = VIDEO_INPUT_STATE_EXCUTING;
					aw_logw("rt_media_chn[%d] wait kernel rt ready, start success", channel_cxt->id);
				} else if (channel_cxt->thread_exit_cb) {
					if (!wait_start_time)
						wait_start_time = get_cur_time_us();

					if (get_cur_time_us() - wait_start_time > WAIT_CSI_TIMEOUT_TIME && !haved_exit) {
						aw_loge("channel %d wait csi more than 5 seconds, will exit!", channel_cxt->id);
						channel_cxt->thread_exit_cb(channel_cxt->id);
						haved_exit = 1;
					}
				}
			}
			aw_message_queue_waitMessage(channel_cxt->mq, 200);
			continue;
		}
		else if(channel_cxt->state == VIDEO_INPUT_STATE_EXCUTING)
		{
			//* get share_fd of vbv buf from kernel;
			if(channel_cxt->vbv_buffer.bInit == 0)
			{
				/*if(init_vbv_buffer(channel_cxt) != 0)
				{
					aw_logv("init_vbv_buffer failed\n");
					usleep(10*1000);
					try_get_vbv_buf_cnt++;
					if (try_get_vbv_buf_cnt % 50 == 0)
						aw_logd("init_vbv_buffer failed, cnt = %d\n", try_get_vbv_buf_cnt);
					continue;
				}
				else
				{
					aw_logd("try_get_vbv_buf_cnt = %d ", try_get_vbv_buf_cnt );
					try_get_vbv_buf_cnt = 0;
				}*/
				aw_loge("fatal error! channel[%d] vbv buffer not init!", channel_cxt->id);
			}
			/*PTHREAD_MUTEX_LOCK(&channel_cxt->ApiLock);
			//* h264 and h265 encoder need get header data
			if(channel_cxt->sps_pps_data.bInit == 0
			   && (channel_cxt->config.encodeType == 0 || channel_cxt->config.encodeType == 2))
			{
				get_sps_pps_data(channel_cxt);
			}
			PTHREAD_MUTEX_UNLOCK(&channel_cxt->ApiLock);*/

			PTHREAD_MUTEX_LOCK(&channel_cxt->mutex);
			if(channel_cxt->video_osd_need_process_flag == 1)
			{
				aw_logv("*** setup the osd ***");
				ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_OSD, &channel_cxt->video_osd_info);
				channel_cxt->video_osd_need_process_flag = 0;

			}
			PTHREAD_MUTEX_UNLOCK(&channel_cxt->mutex);
			memset(&stream_data, 0, sizeof(STREAM_DATA_INFO));
#if 1
			ret = ioctl(channel_cxt->dev_fd, IOCTL_GET_STREAM_DATA, &stream_data);
			if(ret != 0)
			{
				err_cnt++;
				if (bget_stream_data_succ || err_cnt == 1)
					err_start_time = get_cur_time_us();

				bget_stream_data_succ = 0;
				if (get_cur_time_us() - err_start_time > WAIT_CSI_TIMEOUT_TIME) {
					aw_loge("channel %d get stream data more than 5 seconds, will exit!", channel_cxt->id);
					if (channel_cxt->thread_exit_cb) {
						aw_logd("%d thread_exit_cb %p", channel_cxt->id, channel_cxt->thread_exit_cb);
#ifndef NOT_EXIT_WHEN_TIMEOUT
						channel_cxt->thread_exit_cb(channel_cxt->id);
#else
						debug_dump_allinfo();
#endif
					}
#ifndef NOT_EXIT_WHEN_TIMEOUT
					channel_cxt->state = VIDEO_INPUT_STATE_PAUSE;
#endif
				}
				aw_message_queue_waitMessage(channel_cxt->mq, 200);
				continue;
			}
			isp_ini_tuning_run(channel_cxt);

		#if RT_MEDIA_SUPPORT_VENC_PARAM_DEBUG
			check_ve_param_file(VE_PARAM_DYNAMIC, &channel_cxt->config, channel_cxt->id);
		#endif
			bget_stream_data_succ = 1;
			if (channel_cxt->p_wbyuv_info) {
				if (channel_cxt->p_wbyuv_info->enable_wbyuv && channel_cxt->p_wbyuv_info->get_num > 0) {
					if (AWVideoInput_SaveWbYuv(channel_cxt->id, channel_cxt->p_wbyuv_info) == 0)
						channel_cxt->p_wbyuv_info->get_num--;
				}
			}

			if(channel_cxt->id == 0)
				aw_logv("stream info: size0 = %d, offset = %d", stream_data.size0, stream_data.offset0);
#if 0
			aw_logd("stream data: %x, %x, %x, %x, %x, %x, %x, %x\n",
			stream_data.buf[0], stream_data.buf[1],
			stream_data.buf[2], stream_data.buf[3],
			stream_data.buf[4], stream_data.buf[5],
			stream_data.buf[6], stream_data.buf[7]);
#endif

#if 1
			//stream_data.tv.tv_sec  = stream_data.pts/1000000;
			//stream_data.tv.tv_usec = stream_data.pts%1000000;
			if(channel_cxt->id == 0)
			{
				uint64_t cur_time =  get_cur_time_us();
				aw_logv("id = %d, pts = %llu us; pre_diff = %llu ms, cur_time = %llu us, diff = %llu ms\n", channel_cxt->id,
					stream_data.pts, (stream_data.pts - channel_cxt->pre_pts)/1000, cur_time, (cur_time - stream_data.pts)/1000);
			}
			channel_cxt->pre_pts = stream_data.pts;
			callback_stream_data(channel_cxt, &stream_data);
			ret = ioctl(channel_cxt->dev_fd, IOCTL_RETURN_STREAM_DATA, &stream_data);
#endif
#endif
		}

	}
	aw_logd("exit the thread, channel = %d\n", channel_cxt->id);

	return 0;
}

/*void *GENLRecvThread(void * param)
{
	AWChannel_cxt* channel_cxt = (AWChannel_cxt*)param;
	fd_set socketFds;
	FD_ZERO(&socketFds);
	FD_SET(channel_cxt->mSockFd, &socketFds);
	char thread_name[32] = {0};
	uint64_t cur_time_us = 0, time_us = 0;
	int GENL_msg_cnt = 0;

	sprintf(thread_name, "AWVideoGENL%d", channel_cxt->id);
	prctl(PR_SET_NAME, (unsigned long)thread_name, 0, 0, 0);

	if (channel_cxt->mSockFd < 0)
	{
		aw_loge("GENL socket invalid!");
		return (void *)NULL;
	}

	while (1)
	{
		if (channel_cxt->GENL_thread_exit_flag)
			break;

		if (time_us == 0)
			time_us = get_cur_time_us();
		cur_time_us = get_cur_time_us();
		if (((cur_time_us - time_us) >= GENL_MSG_CHECK_MAX_INTERVAL_US))
		{
			if (GENL_msg_cnt >= GENL_MSG_CHECK_MAX_CNT)
				aw_loge("Be careful! channel %d get GENL msg %d times at %llu us!",
					channel_cxt->id, GENL_MSG_CHECK_MAX_CNT, (cur_time_us - time_us));
			time_us = 0;
			GENL_msg_cnt = 0;
		}

		fd_set tmpRdFds = socketFds;
		struct timeval timeout =
			{GENL_MSG_GET_WAIT_MAX_TIME_MS / 1000, (GENL_MSG_GET_WAIT_MAX_TIME_MS % 1000) * 1000};
		int nReadyCnt = select(channel_cxt->mSockFd+1, &tmpRdFds, NULL, NULL, &timeout);
		if(nReadyCnt > 0)
		{
			if(FD_ISSET(channel_cxt->mSockFd, &tmpRdFds))
			{
				RTCbEvent stEvent;
				int ret = awVideoInput_ReceiveGENLRTCbEvent(channel_cxt, &stEvent);
				if(0 == ret)
				{
					GENL_msg_cnt++;
					switch(stEvent.eEventType)
					{
						case RTCB_EVENT_VENC_DROP_FRAME:
						{
							if(channel_cxt->mCallback)
							{
								channel_cxt->mCallback(channel_cxt->mpAppData,
									channel_cxt->id, AWVideoInput_Event_DropFrame,
									stEvent.nData1, 0, NULL);
							}
							break;
						}
						default:
						{
							aw_loge("fatal error! chn[%d] receive unknown event type:%d",
								channel_cxt->id, stEvent.eEventType);
							break;
						}
					}
				}
			}
		}
		else if(nReadyCnt < 0)
		{
			aw_loge("fatal error! chn[%d] select fail[%d]", channel_cxt->id, nReadyCnt);
		}
	}
	aw_logv("channel %d GENL recv thread exit!", channel_cxt->id);
	return (void *)NULL;
}*/

void *TdmRawThread(void * param)
{
	AWChannel_cxt* channel_cxt = (AWChannel_cxt*)param;
	char thread_name[32] = {0};
	int ret = 0;

	sprintf(thread_name, "TdmRaw%d", channel_cxt->id);
	prctl(PR_SET_NAME, (unsigned long)thread_name, 0, 0, 0);

	aw_logd("channel %d TdmRaw Thread enter\n", channel_cxt->id);

	while (1)
	{
		if (channel_cxt->TdmRaw_thread_exit_flag)
			break;

		if (channel_cxt->enable_tdm_raw)
		{
			struct vin_isp_tdm_event_status tdm_status;
			memset(&tdm_status, 0, sizeof(struct vin_isp_tdm_event_status));
			tdm_status.dev_id =  channel_cxt->id;
			ret = ioctl(channel_cxt->dev_fd, IOCTL_GET_TDM_BUF, &tdm_status);
			if(ret == 0)
			{
				if (tdm_status.iommu_buf)
				{
					aw_logv("ch%d dev_id[%d] buf[%d] %p size:%d, fill_len:%d, head_len:%d, cb:%p", channel_cxt->id, tdm_status.dev_id,
						tdm_status.buf_id, tdm_status.iommu_buf, tdm_status.buf_size, tdm_status.fill_len, tdm_status.head_len,
						channel_cxt->mTdmBufDoneCallback);

					if (channel_cxt->mTdmBufDoneCallback)
					{
						channel_cxt->mTdmBufDoneCallback(&tdm_status);
					}
					else
					{
						ret = ioctl(channel_cxt->dev_fd, IOCTL_RETURN_TDM_BUF, &tdm_status);
						if(ret != 0)
							aw_loge("ch%d ioctl IOCTL RETURN_TDM_BUF failed! ret=%d", channel_cxt->id, ret);
					}
				}
			}
			else
				aw_loge("ch%d ioctl IOCTL GET_TDM_BUF failed! ret=%d", channel_cxt->id, ret);
		}

		usleep(10*1000);
	}
	aw_logd("channel %d TdmRaw thread exit!", channel_cxt->id);
	return (void *)NULL;
}

/**
  check if sei rtmedia chn is in file SEI_RTMEDIA_CHN_FILE.

  @return
    true: nRtMediaChn is in "/tmp/sei_rtmedia_chn"
    false: nRtMediaChn is not in "/tmp/sei_rtmedia_chn"
*/
static bool checkSeiRtMediaChn(int nRtMediaChn)
{
	bool bSeiEnable = false;
	FILE *pFile;
	int nFileSize;
	const int strMaxLen = 128;
	char strSeiVencChn[strMaxLen];

	const char *strFilePath = SEI_RTMEDIA_CHN_FILE;
	if (access(strFilePath, F_OK) != 0)
	{
		return false;
	}
	//read file content to strBuffer.
	pFile = fopen(strFilePath, "rb");
	if (NULL == pFile)
	{
		aw_loge("fatal error! open file[%s] fail!", strFilePath);
		return false;
	}
	fseek(pFile, 0L, SEEK_END);
	nFileSize = ftell(pFile);
	rewind(pFile);
	if (nFileSize > strMaxLen - 1)
	{
		aw_loge("fatal error! file[%s] size[%d] is too large!", strFilePath, nFileSize);
		nFileSize = strMaxLen - 1;
	}
	int nRdBytes = fread(strSeiVencChn, 1, nFileSize, pFile);
	if (nRdBytes != nFileSize)
	{
		aw_loge("fatal error! read file less size:%d<%d", nRdBytes, nFileSize);
	}
	strSeiVencChn[nFileSize] = '\0';
	fclose(pFile);

	//parse strSeiVencChn to get rtmediaChns, then find rtmediaChn in these rtmediaChns.
	const char delims[] = " \t\n";
	char *saveptr = NULL;
	int rtmediaChns[16];
	int count = 0;
	char *token = strtok_r(strSeiVencChn, delims, &saveptr);
	while (token != NULL && count < 16)
	{
		rtmediaChns[count++] = atoi(token);
		token = strtok_r(NULL, delims, &saveptr);
	}
	for (int i = 0; i < count; i++)
	{
		if (nRtMediaChn == rtmediaChns[i])
		{
			bSeiEnable = true;
			break;
		}
	}
	return bSeiEnable;
}

static void *SeiDetectShellSetThread(void *param)
{
	AWChannel_cxt* channel_cxt = (AWChannel_cxt*)param;
	int ret = 0;
	AwRtMessage msg;

	InitAwRtMessage(&msg);

	char strThreadName[32];
	sprintf(strThreadName, "SeiDetectThd%d", channel_cxt->id);
	prctl(PR_SET_NAME, strThreadName);

	while(1)
	{
	PROCESS_MESSAGE:
		if(aw_message_queue_tryGetMessage(channel_cxt->pSeiMsgQueue, &msg, 0) == 0)
		{
			if(AWRTCommonMstType_SetState == msg.messageId)
			{
				int SetStateRet = 0;
				AWRTCommonState eDstState = (AWRTCommonState)msg.para0;
				if (eDstState == channel_cxt->eSeiDetectShellSetThreadState)
				{
					aw_logw("AWChn[%d] SeiDetectThread state[%d] same!", channel_cxt->id, eDstState);
				}
				else
				{
					switch (eDstState)
					{
					case AWRTCommonState_Idle:
					{
						if (AWRTCommonState_Executing == channel_cxt->eSeiDetectShellSetThreadState)
						{
							channel_cxt->eSeiDetectShellSetThreadState = AWRTCommonState_Idle;
							aw_logd("AWChn[%d] SeiDetectThread turn state executing->idle", channel_cxt->id);
						}
						else
						{
							aw_loge("fatal error! AWChn[%d] SeiDetectThread wrong state:%d", channel_cxt->id,
								channel_cxt->eSeiDetectShellSetThreadState);
							channel_cxt->eSeiDetectShellSetThreadState = AWRTCommonState_Idle;
							SetStateRet = -1;
						}
						break;
					}
					case AWRTCommonState_Executing:
					{
						if (AWRTCommonState_Idle == channel_cxt->eSeiDetectShellSetThreadState)
						{
							channel_cxt->eSeiDetectShellSetThreadState = AWRTCommonState_Executing;
							aw_logd("AWChn[%d] SeiDetectThread turn state idle->executing", channel_cxt->id);
						}
						else
						{
							aw_loge("fatal error! AWChn[%d] SeiDetectThread wrong state:%d", channel_cxt->id,
								channel_cxt->eSeiDetectShellSetThreadState);
							channel_cxt->eSeiDetectShellSetThreadState = AWRTCommonState_Executing;
							SetStateRet = -1;
						}
						break;
					}
					default:
					{
						aw_loge("fatal error! AWChn[%d] SeiDetectThread wrong dst state:%d", channel_cxt->id, eDstState);
						SetStateRet = -1;
						break;
					}
					}
				}
				if (msg.pReply)
				{
					msg.pReply->ReplyResult = SetStateRet;
					awrt_sem_up(&msg.pReply->ReplySem);
				}
			}
			else if (AWRTCommonMstType_Exit == msg.messageId)
			{
				aw_logd("AWChn[%d] SeiDetectThread exit, will turn state[%d]->invalid", channel_cxt->id,
					channel_cxt->eSeiDetectShellSetThreadState);
				channel_cxt->eSeiDetectShellSetThreadState = AWRTCommonState_Invalid;
				goto _exit0;
			}
			else
			{
				aw_loge("fatal error! AWChn[%d] SeiDetectThread unknown msg:%d", channel_cxt->id, msg.messageId);
			}
			goto PROCESS_MESSAGE;
		}

		if (AWRTCommonState_Executing == channel_cxt->eSeiDetectShellSetThreadState)
		{
			if (OUTPUT_MODE_STREAM == channel_cxt->config.output_mode)
			{
				bool bNeedSetSeiFlag = false;
				bool bSeiEnable = checkSeiRtMediaChn(channel_cxt->id);
				pthread_mutex_lock(&channel_cxt->mutex);
				if (bSeiEnable != channel_cxt->stRtVencSeiAttr.bEnable)
				{
					aw_logd("AWChn[%d] seiEnable:%d->%d", channel_cxt->id, channel_cxt->stRtVencSeiAttr.bEnable, bSeiEnable);
					bNeedSetSeiFlag = true;
				}
				else
				{
					if (compareSeiAttr(&channel_cxt->stRtVencSeiAttr, &channel_cxt->stSeiAttr) != 0)
					{
						aw_logd("AWChn[%d] seiAttr change", channel_cxt->id);
						bNeedSetSeiFlag = true;
					}
				}
				if (bNeedSetSeiFlag)
				{
					config_RT_VENC_SEI_ATTR_By_AWVideoInput_SeiAttr(&channel_cxt->stRtVencSeiAttr, &channel_cxt->stSeiAttr, bSeiEnable);
					aw_logd("AWChn[%d] set seiAttr enable:%d", channel_cxt->id, channel_cxt->stRtVencSeiAttr.bEnable);
					ret = ioctl(channel_cxt->dev_fd, IOCTL_SET_VENC_SEI_ATTR, &channel_cxt->stRtVencSeiAttr);
					if(ret != 0)
					{
						aw_loge("fatal error! AWChn[%d] IOCTL SET_VENC_SEI_ATTR failed", channel_cxt->id);
					}
				}
				pthread_mutex_unlock(&channel_cxt->mutex);
			}
			else
			{
				aw_logv("AWChn[%d] out_mode[%d] is not stream, can't support sei.", channel_cxt->id, channel_cxt->config.output_mode);
			}
			aw_message_queue_waitMessage(channel_cxt->pSeiMsgQueue, 1000);
		}
		else
		{
			aw_message_queue_waitMessage(channel_cxt->pSeiMsgQueue, -1);
		}
	}
_exit0:
	aw_logd("AWChn[%d] exit SeiDetectThread", channel_cxt->id);

	return 0;
}

LIGHT_SENSOR_ATTR_S linear_lightadc[] = {
	{275,  249, 21600, 256},
	{475,  249, 17984, 304},
	//{675,  230, 12000, 272},
	{1374, 211, 6000,  320},
	{1600, 197, 5248,  256},
	{1615, 187, 3968,  256},
	{1631, 175, 2848,  256},
	{1638, 164, 2096,  256},
	{1644, 156, 1680,  256},
	{1648, 150, 1424,  256},
	{1651, 144, 1200,  256},
	{1655, 140, 1072,  256},
	{1659, 132, 864,   256},
	{1663, 126, 720,   256},
	{1668, 118, 576,   256},
};

int isp_read_from_nor(int sensor_id, off_t offset, uint8_t *buf, uint32_t len)
{
	struct isp_param_read_info param;
	int fd = open("/dev/isp_param", O_RDONLY);

	if (fd < 0) {
		perror("Failed to open device");
		return -1;
	}

	param.sensor_id = sensor_id;
	param.offset = offset;
	param.len = len;
	param.isp_config = buf;

	if (ioctl(fd, SENSOR_INFO_PARAM_READ, &param) == -1) {
		perror("IOCTL read failed");
		close(fd);
		return -1;
	}

	close(fd);
	return 0;
}

int isp_config_from_flash(SENSOR_ISP_CONFIG_S *sensor_isp_cfg0, SENSOR_ISP_CONFIG_S *sensor_isp_cfg1)
{
	uint8_t *read_buffer0, *read_buffer1;

	if (sensor_isp_cfg0 == NULL || sensor_isp_cfg1 == NULL) {
		aw_loge("sensor_isp_cfg0 or sensor_isp_cfg1 is NULL, please check!!!");
		return EXIT_FAILURE;
	}

	read_buffer0 = malloc(sizeof(SENSOR_ISP_CONFIG_S));
	read_buffer1 = malloc(sizeof(SENSOR_ISP_CONFIG_S));

	if (isp_read_from_nor(0, ISP0_PARAM_OFFSET * 512, read_buffer0, sizeof(SENSOR_ISP_CONFIG_S)) != 0) {
		fprintf(stderr, "Failed to read sensor 0 config\n");
		goto exit;
	}
	memcpy(sensor_isp_cfg0, read_buffer0, sizeof(SENSOR_ISP_CONFIG_S));
	if (sensor_isp_cfg0->sign != SENSOR_0_SIGN) {
		aw_logw("sensor_isp_cfg0->sign: 0x%x != 0x%x", sensor_isp_cfg0->sign, SENSOR_0_SIGN);
	}

	if (isp_read_from_nor(1, ISP1_PARAM_OFFSET * 512, read_buffer1, sizeof(SENSOR_ISP_CONFIG_S)) != 0) {
		fprintf(stderr, "Failed to read sensor 1 config\n");
		goto exit;
	}
	memcpy(sensor_isp_cfg1, read_buffer1, sizeof(SENSOR_ISP_CONFIG_S));
	if (sensor_isp_cfg0->sign != SENSOR_0_SIGN) {
		aw_logw("sensor_isp_cfg0->sign: 0x%x != 0x%x", sensor_isp_cfg1->sign, SENSOR_1_SIGN);
	}

	free(read_buffer0);
	free(read_buffer1);

	return 0;
exit:
	free(read_buffer0);
	free(read_buffer1);
	return EXIT_FAILURE;
}

int isp_write_to_nor(int sensor_id, off_t offset, uint8_t *buf, uint32_t len) {
	struct isp_param_write_info param;
	int fd;

	param.sensor_id = sensor_id;
	param.offset = offset;
	param.len = len;
	param.isp_config = buf;

	fd = open("/dev/isp_param", O_RDWR);
	if (ioctl(fd, SENSOR_INFO_PARAM_WRITE, &param) == -1) {
		perror("Failed to perform ioctl SENSOR_INFO_PARAM_WRITE");
		close(fd);
		return errno;
	}

	close(fd);
	return 0;
}

int isp_config_to_flash(void)
{
	SENSOR_ISP_CONFIG_S *sensor_isp_cfg0, *sensor_isp_cfg1;

	sensor_isp_cfg0 = malloc(sizeof(SENSOR_ISP_CONFIG_S));
	memset(sensor_isp_cfg0, 0, sizeof(SENSOR_ISP_CONFIG_S));
	sensor_isp_cfg0->sign = SENSOR_0_SIGN;
	sensor_isp_cfg0->crc = 0;
	sensor_isp_cfg0->ver = 0;
	sensor_isp_cfg0->light_enable = 0;
	sensor_isp_cfg0->adc_mode = 0;
	sensor_isp_cfg0->light_def = 900;
	sensor_isp_cfg0->ircut_state = 0;
	sensor_isp_cfg0->ir_mode = 0;
	sensor_isp_cfg0->lv_liner_def = 200;
	sensor_isp_cfg0->lv_hdr_def = 0;
	sensor_isp_cfg0->width = 0;
	sensor_isp_cfg0->height = 0;
	sensor_isp_cfg0->mirror = 0;
	sensor_isp_cfg0->filp = 0;
	sensor_isp_cfg0->fps = 15;
	sensor_isp_cfg0->wdr_mode = 0;
	sensor_isp_cfg0->flicker_mode = 0;
	sensor_isp_cfg0->venc_format = 0;
	sensor_isp_cfg0->sensor_deinit = 0;
	sensor_isp_cfg0->get_yuv_en = 0;
	sensor_isp_cfg0->lightadc_debug_en = 0;
	sensor_isp_cfg0->light_sensor_en = 1;
	memcpy(sensor_isp_cfg0->linear, linear_lightadc, sizeof(linear_lightadc));
	isp_write_to_nor(0, ISP0_PARAM_OFFSET * 512, (uint8_t *)sensor_isp_cfg0, sizeof(SENSOR_ISP_CONFIG_S));
	free(sensor_isp_cfg0);

	sensor_isp_cfg1 = malloc(sizeof(SENSOR_ISP_CONFIG_S));
	memset(sensor_isp_cfg1, 0, sizeof(SENSOR_ISP_CONFIG_S));
	sensor_isp_cfg1->sign = SENSOR_1_SIGN;
	sensor_isp_cfg1->crc = 0;
	sensor_isp_cfg1->ver = 0;
	sensor_isp_cfg1->light_enable = 0;
	sensor_isp_cfg1->adc_mode = 0;
	sensor_isp_cfg1->light_def = 0;
	sensor_isp_cfg1->ircut_state = 0;
	sensor_isp_cfg1->ir_mode = 0;
	sensor_isp_cfg1->lv_liner_def = 200;
	sensor_isp_cfg1->lv_hdr_def = 0;
	sensor_isp_cfg1->width = 0;
	sensor_isp_cfg1->height = 0;
	sensor_isp_cfg1->mirror = 0;
	sensor_isp_cfg1->filp = 1;
	sensor_isp_cfg1->fps = 20;
	sensor_isp_cfg1->wdr_mode = 0;
	sensor_isp_cfg1->flicker_mode = 0;
	sensor_isp_cfg1->venc_format = 0;
	sensor_isp_cfg1->sensor_deinit = 0;
	isp_write_to_nor(1, ISP1_PARAM_OFFSET * 512, (uint8_t *)sensor_isp_cfg1, sizeof(SENSOR_ISP_CONFIG_S));
	free(sensor_isp_cfg1);

	return 0;
}
