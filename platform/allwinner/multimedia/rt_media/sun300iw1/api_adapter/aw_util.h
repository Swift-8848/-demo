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


#ifndef _AW_UTIL_H_
#define _AW_UTIL_H_

#ifndef LOG_TAG
#define LOG_TAG "aw_util"
#endif

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <time.h>
#include <sys/types.h>
#include <sys/time.h>

#include "AW_VideoInput_API.h"

#ifdef __cplusplus
extern "C" {
#endif

//#define LOG_LEVEL_DEBUG   "debug"
//#define LOG_LEVEL_INFO    "info"
//#define LOG_LEVEL_WARNING "warn"
//#define LOG_LEVEL_ERROR   "error"

#define MIN3(a, b, c) ((a) < (b) ? ((a) < (c) ? (a) : (c)) : ((b) < (c) ? (b) : (c)))
#define MAX3(a, b, c) ((a) > (b) ? ((a) > (c) ? (a) : (c)) : ((b) > (c) ? (b) : (c)))
#define MEDIAN3(a, b, c) \
    (((a) >= (b) && (a) <= (c)) || ((a) <= (b) && (a) >= (c))) ? (a) : \
    (((b) >= (a) && (b) <= (c)) || ((b) <= (a) && (b) >= (c))) ? (b) : (c)

#define AWMAX(a, b) ((a) > (b) ? (a) : (b))
#define AWMIN(a, b) ((a) < (b) ? (a) : (b))

//#define ENABLE_PRINTF_LOG 0

//#define aw_logv(fmt, arg...)

//#if ENABLE_PRINTF_LOG
//#define aw_loge(fmt, arg...) printf("%s:%s <%s:%d> "fmt"\n", LOG_LEVEL_ERROR, LOG_TAG, __FUNCTION__, __LINE__, ##arg)
//#define aw_logw(fmt, arg...) printf("%s:%s <%s:%d> "fmt"\n", LOG_LEVEL_WARNING, LOG_TAG, __FUNCTION__, __LINE__, ##arg)
//#define aw_logd(fmt, arg...) printf("%s:%s <%s:%d> "fmt"\n", LOG_LEVEL_DEBUG, LOG_TAG, __FUNCTION__, __LINE__, ##arg)
//#else
//#define aw_loge(fmt, arg...) printf("%s:%s <%s:%d> "fmt"\n", LOG_LEVEL_ERROR, LOG_TAG, __FUNCTION__, __LINE__, ##arg)
//#define aw_logw(fmt, arg...) printf("%s:%s <%s:%d> "fmt"\n", LOG_LEVEL_WARNING, LOG_TAG, __FUNCTION__, __LINE__, ##arg)
//#define aw_logd(fmt, arg...)
//#endif

#define MAIN_CHANNEL_CHANNEL_ID 	    CSI_SENSOR_0_VIPP_0
#define MAIN_CHANNEL_ENCODE_TYPE 	    0//0:H264; 1:JPG; 2:H265
#define MAIN_CHANNEL_WIDTH 			    0//if read from flash, size will be insteaded; 0 means according sensor to set default size
#define MAIN_CHANNEL_HEIGHT 		    0//same as width
#define MAIN_CHANNEL_FPS 			    15
#define MAIN_CHANNEL_BIT_RATE 		    1536//kb
#define MAIN_CHANNEL_GOP  			    40
#define MAIN_CHANNEL_PRODUCT_MODE	    0/* 0:static ipc, 1:moving ipc, 2: doorbell, 3:cdr, 4:sdv, 5:projection, 6:UAV(Unmanned Aerial Vehicle) */
#define MAIN_CHANNEL_RC_MODE 			AW_VBR//CBR = 0, VBR = 1, QPMAP = 3, FIXQP = 4
#define MAIN_CHANNEL_INIT_QP            35
#define MAIN_CHANNEL_I_MIN_QP 		    25
#define MAIN_CHANNEL_I_MAX_QP 		    45
#define MAIN_CHANNEL_P_MIN_QP 		    25
#define MAIN_CHANNEL_P_MAX_QP 		    45
#define MAIN_CHANNEL_OUT_MODE 		    OUTPUT_MODE_STREAM
#define MAIN_CHANNEL_PXL_FMT 		    RT_PIXEL_LBC_25X
#define MAIN_CHANNEL_REDUCE_REFREC_MEM  1//Can save memory space
#define MAIN_CHANNEL_TDM_RAW_ENABLE     0
#define MAIN_CHANNEL_TDM_RXBUF_CNT      0

#define SAVE_BITSTREAM_COUNT (100)

#define AW_UTIL_FILE_PATH_MAX_LEN (100)

//#define RUN_THIS_LINE aw_logw("run this line!")

#define MOTION_SEARCH_HOR_NUM     16
#define MOTION_SEARCH_VER_NUM     9
#define MOTION_SEARCH_TOTAL_NUM   (MOTION_SEARCH_HOR_NUM * MOTION_SEARCH_VER_NUM)

typedef enum {
	HELP,
	ENCODE_FRAME_NUM,
	ENCODE_FORMAT_0,
	ENCODE_FORMAT_1,
	SRC_SIZE_0,
	DST_SIZE_0,
	SRC_SIZE_1,
	BIT_RATE_0,
	BIT_RATE_1,
	INPUT_FILE_NAME,
	OUTPUT_FILE_NAME,
	SUPPORT_SECOND_CHANNEL,
	SUPPORT_THIRD_CHANNEL,
	SUPPORT_FOUR_CHANNEL,
    ENCODE_LOCAL_YUV,
    PIXEL_FORMAT,
    PIXEL_FORMAT_1,
    PIXEL_FORMAT_2,
    USE_VIPP_NUM,
    USE_VIPP_NUM_1,
    USE_VIPP_NUM_2,
	ENABLE_SHARP,
	JPG_SIZE,
	ONLINE_MODE,
	SHARE_BUF_NUM,
    ENABLE_ROI,
    ENABLE_FORCE_I_FRAME,
    ENABLE_MOTION_SEARCH,
    ENABLE_MOTION_SEARCH_USE_DEFAULT_CFG,
    ENABLE_OSD,
    ENABLE_ORL,
    ENABLE_RESET_SIZE,
    //ENABLE_GDC,
    COLOR_SPACE,
    ROTATE_ANGEL,
	VIN_BUF_NUM,
	ENABLE_CROP,
	ENABLE_GRAY,
	ENABLE_WB_YUV_TEST,
	P_INTRA_REFRESH,
	EN_2D_NR_TEST,
	EN_3D_NR_TEST,
	SRC_FPS,
	DST_FPS,
	ENABLE_TDM_RAW,
	TDM_RXBUF_CNT,
	ARGB_TYPE,
	ONLINE_MODE_1,
	SHARE_BUF_NUM_1,
	ST_SHOW_TIME,
	PRODUCT_MODE,
	MAP_TEST,
	RC_MODE,
	DMA_MERGE_MODE,
	DMA_OVERLAY_ENABLE,
	DMA_OVERLAY_WIDTH,
	DMA_OVERLAY_HEIGHT,
	DMA_MERGE_SCALER_EN,
	SCALER_SENSOR_A_WIDTH,
	SCALER_SENSOR_A_HEIGHT,
	SCALER_SENSOR_B_WIDTH,
	SCALER_SENSOR_B_HEIGHT,
	DMA_MERGE_MODE_1,
	DMA_OVERLAY_ENABLE_1,
	DMA_OVERLAY_WIDTH_1,
	DMA_OVERLAY_HEIGHT_1,
	DMA_MERGE_SCALER_EN_1,
	SCALER_SENSOR_A_WIDTH_1,
	SCALER_SENSOR_A_HEIGHT_1,
	SCALER_SENSOR_B_WIDTH_1,
	SCALER_SENSOR_B_HEIGHT_1,
	LOOP_CNT,
	LOOP_INTERVAL,
	ENABLE_PDET,
	ENABLE_TDM_SPDN,
	TDM_SPDN_VAILD_NUM,
	TDM_SPDN_INVAILD_NUM,
	INVALID
}ARGUMENT_T;

typedef struct {
	char Short[32];
	char Name[64];
	ARGUMENT_T argument;
	char Description[128];
}argument_t;

extern argument_t ArgumentMapping[];

//for demo use to parse input argument.
typedef struct demo_video_param{

	int encoder_num;
	char InputFileName[128];
    char OutputFilePath[128]; //can be whole file path, can be part of it, decided by demo. e.g.:/mnt/extsd/test.mp4, /mnt/extsd/prefix
	int c0_src_size;
	int c0_dst_size;
	int c0_src_w;
	int c0_src_h;
	int c0_dst_w;
	int c0_dst_h;
	int c0_bitrate; //bps
	int c0_encoder_format; //0:h264 1:mjpeg 2:h265

	int c1_src_size;
	int c1_src_w;
	int c1_src_h;
	int c1_bitrate;
	int c1_encoder_format;

	int encode_local_yuv;
	int en_second_channel;
	int en_third_channel;
	int en_four_channel;
	RT_PIXELFORMAT_TYPE pixelformat;
	RT_PIXELFORMAT_TYPE pixelformat_1;
	RT_PIXELFORMAT_TYPE pixelformat_2;
	int use_vipp_num;
	int use_vipp_num_1;
	int use_vipp_num_2;
	int enable_sharp;
	int jpg_width;
	int jpg_heigh;
	int bonline_channel;
	int share_buf_num;
	int jpg_mode;   //1:mjpeg, 0:jpeg
	int enable_roi;
	int enable_motion_search;
	int enable_motion_search_use_default_cfg;
	int enable_force_key_frame;
	int enable_osd;
	int enable_orl;
	int enable_reset_size; ///< test venc reset size
	VencMotionSearchParam motion_search_param;
	//int enable_gdc;
    /**
        color space value:
        7, V4L2_COLORSPACE_JPEG;
        3, V4L2_COLORSPACE_REC709;
        31,V4L2_COLORSPACE_REC709_PART_RANGE;
    */
    int color_space;
	int rotate_angle;
	int vin_buf_num;
	int enable_crop;
	int enable_gray;
	int enable_wbyuv;
	int enable_p_intra_refresh;
	int src_fps;
	int dst_fps;
	int enable_tdm_raw;
	int tdm_rxbuf_cnt;
	int argb_type;
	int bonline_channel_1;
	int share_buf_num_1;
	int stream_show_time;
	int product_mode;
	int en_2d_nr;
	int en_3d_nr;
	int map_test;
	int rc_mode;
	int dma_merge_mode;
	int dma_overlay_enable;
	int dma_overlay_width;
	int dma_overlay_height;
	unsigned char scaler_en;
	int dma_merge_scaler_sensorA_width;
	int dma_merge_scaler_sensorA_height;
	int dma_merge_scaler_sensorB_width;
	int dma_merge_scaler_sensorB_height;
	int dma_merge_mode_1;
	int dma_overlay_enable_1;
	int dma_overlay_width_1;
	int dma_overlay_height_1;
	unsigned char scaler_en_1;
	int dma_merge_scaler_sensorA_width_1;
	int dma_merge_scaler_sensorA_height_1;
	int dma_merge_scaler_sensorB_width_1;
	int dma_merge_scaler_sensorB_height_1;
	int loop_cnt;
	int loop_interval;
	int enable_pdet;
	unsigned int tdm_spdn_en;
	unsigned int tdm_spdn_vaild_num;
	unsigned int tdm_spdn_invaild_num;
}demo_video_param;

#pragma pack(push, 1)
struct BMPHeader {
    char signature[2];
    unsigned int fileSize;
    short reserved1;
    short reserved2;
    unsigned int dataOffset;
};
struct DIBHeader {
    unsigned int dibSize;
    int width;
    int height;
    short planes;
    short bitsPerPixel;
    unsigned int compression;
    unsigned int imageSize;
    int xPixelsPerMeter;
    int yPixelsPerMeter;
    unsigned int colorsInColorTable;
    unsigned int importantColorCount;
};
#pragma pack(pop)

void ParseArgument(demo_video_param *param, char *argument, char *value);
int check_param(demo_video_param *pparam);
void PrintDemoUsage(void);
int rt_is_format422(rt_pixelformat_type  pixelformat);
int rt_cal_input_buffer_size(int w, int h, rt_pixelformat_type  pixelformat, int read_file);
int bmp_32_to_argb8888(unsigned char* imageData, uint32_t* argbData, struct DIBHeader *dibHeader);
int bmp_24_to_argb8888(unsigned char* imageData, uint32_t* argbData, struct DIBHeader *dibHeader);
int bmp_32_to_argb1555(unsigned char* imageData, uint16_t* argbData, struct DIBHeader *dibHeader);
int bmp_24_to_argb1555(unsigned char* imageData, uint16_t* argbData, struct DIBHeader *dibHeader, int alpha);
unsigned char *deal_bmp_data(FILE* fd, VideoInputOSD *pOverlayInfo, int index);
void init_motion_search_param(VencMotionSearchParam *motion_search_param, int use_default_cfg_en);
int kernel_fwrite(const char *fmt, ...);

//#define RT_PRINTF_LINE aw_logd("func = %s, line = %d", __FUNCTION__, __LINE__)

typedef u_int64_t uint64_t;

int rt_ALIGN_XXB(int align, int src_value);
uint64_t get_cur_time_us();
int64_t get_timeofday(void);

#ifdef __cplusplus
}
#endif

#endif

