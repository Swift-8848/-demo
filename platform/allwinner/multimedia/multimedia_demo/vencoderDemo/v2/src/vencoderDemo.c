/*
 * Copyright (c) 2008-2016 Allwinner Technology Co. Ltd.
 * All rights reserved.
 *
 * File : EncoderTest.c
 * Description : EncoderTest
 * History :
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <linux/dma-buf.h>

#include "cdc_log.h"
#include "vencoder.h"
#include "EncAdapter.h"
#include "memoryAdapter.h"
#include "avtimer.h"

#define ENCODER_MAX_NUM (256)
#define DEMO_FILE_NAME_LEN 256
#define USE_H265_ENC
#define ROI_NUM 4
#define NO_READ_WRITE 0
#define SAVE_AWSP     0
//#define YU12_NV12
//#define USE_AFBC_INPUT
//#define YU12_NV21
//#define VBR

//#define USE_SVC
#define USE_VIDEO_SIGNAL
//#define USE_ASPECT_RATIO
//#define USE_SUPER_FRAME

//#define GET_MB_INFO
//#define SET_MB_INFO
//#define SET_SMART
//#define DETECT_MOTION


//* test the function of overlay/lbc/afbc by  "./demoVencoder -overlay/-afbc/-lbc"
#if 0
#define TEST_OVERLAY_FUNC (0)
#define USE_AFBC_INPUT
#define USE_LBC_INPUT
#define USE_LBC_LOSSY_COM_EN_2x (0)
#define USE_LBC_LOSSY_COM_EN_2_5x (0)
#endif

#define ENABLE_GET_BIN_IMAGE_DATA (0)
#define ENABLE_GET_MV_INFO_DATA   (0)
#define TEST_FORCE_KEY_FRAME 0

#define OUT_PUT_FILE_BIN_IMAGE "/mnt/test_v459/bin_image.data"
#define OUT_PUT_FILE_MV_INFO   "/mnt/test_v459/mv_info.data"

#define ALIGN_XXB(y, x) (((x) + ((y)-1)) & ~((y)-1))
#define ALIGN_16B(x) (((x) + (15)) & ~(15))
#ifndef MAX
#define MAX(a,b) (((a) > (b)) ? (a) : (b))
#endif
#define my_printf() logd("func:%s, line:%d\n", __func__, __LINE__)

//extern int gettimeofday(struct timeval *tv, struct timezone *tz);
static long long GetNowUs()
{
    long long curr;
    struct timespec t;
    t.tv_sec = t.tv_nsec = 0;
    clock_gettime(CLOCK_MONOTONIC, &t);
    curr = ((long long)(t.tv_sec)*1000000000LL + t.tv_nsec)/1000LL;
    return curr;
}

typedef struct {
    int     argc;
    char**  argv;
    int nChannel;
    int nEncoderChannalNum;
    VideoEncoder* pVideoEnc;
    VencBaseConfig baseConfig;
}encoder_Context;

typedef struct {
    EXIFInfo                exifinfo;
    int                     quality;
    int                     jpeg_mode;
    VencJpegVideoSignal     vs;
    int                     jpeg_biteRate;
    int                     jpeg_frameRate;
    VencBitRateRange        bitRateRange;
    VencOverlayInfoS        sOverlayInfo;
    VencCopyROIConfig       pRoiConfig;
}jpeg_func_t;

typedef struct {
    VencHeaderData          sps_pps_data;
    VencH264Param           h264Param;
    VencMBModeCtrl          h264MBMode;
    VencMBInfo              MBInfo;
    VencFixQP           fixQP;
    VencSuperFrameConfig    sSuperFrameCfg;
    VencH264SVCSkip         SVCSkip; // set SVC and skip_frame
    VencH264AspectRatio     sAspectRatio;
    VencH264VideoSignal     sVideoSignal;
    VencCyclicIntraRefresh  sIntraRefresh;
    VencROIConfig           sRoiConfig[ROI_NUM];
    VeProcSet               sVeProcInfo;
    VencOverlayInfoS        sOverlayInfo;
    VencSmartFun            sH264Smart;
    VencH264VideoTiming     mTiming;
}h264_func_t;

typedef struct {
    VencH265Param               h265Param;
    VencH265GopStruct           h265Gop;
    VencHVS                     h265Hvs;
    VencH265TendRatioCoef       h265Trc;
    VencSmartFun                h265Smart;
    VencMBModeCtrl              h265MBMode;
    VencMBInfo                  MBInfo;
    VencFixQP               fixQP;
    VencSuperFrameConfig        sSuperFrameCfg;
    VencH264SVCSkip             SVCSkip; // set SVC and skip_frame
    VencH264AspectRatio         sAspectRatio;
    VencH264VideoSignal         sVideoSignal;
    VencCyclicIntraRefresh      sIntraRefresh;
    VencROIConfig               sRoiConfig[ROI_NUM];
    VencAlterFrameRateInfo sAlterFrameRateInfo;
    int                         h265_rc_frame_total;
    VeProcSet               sVeProcInfo;
    VencOverlayInfoS        sOverlayInfo;
}h265_func_t;


typedef struct {
    char             intput_file[256];
    char             output_file[256];
    char             reference_file[256];
    char             overlay_file[256];
    char             log_file[256];
    int              compare_flag;
    int              log_flag;
    int              compare_result;

    unsigned int  encode_frame_num;
    unsigned int  encode_format;

    unsigned int src_size;
    unsigned int dst_size;

    unsigned int src_width;
    unsigned int src_height;
    unsigned int dst_width;
    unsigned int dst_height;

    unsigned int vbv_size;

    unsigned int is_ipc;
    unsigned int is_night;
    unsigned int sensor_type;

    int frequency;
    int bit_rate;
    int frame_rate;
    int maxKeyFrame;
    unsigned int test_cycle;
    unsigned int test_overlay_flag;
    unsigned int test_lbc;
    unsigned int test_afbc;
    unsigned int limit_encode_speed; //* limit encoder speed by framerate
    unsigned int i_qp_min;
    unsigned int i_qp_max;
    unsigned int p_qp_min;
    unsigned int p_qp_max;
    unsigned int qp_init;
	unsigned int pixel_format;
	unsigned int vcu_auto_mode;

    jpeg_func_t jpeg_func;
    h264_func_t h264_func;
    h265_func_t h265_func;
    unsigned int nChannel;
    VencCopyROIConfig pRoiConfig;
    int nProfile;
    int nLevel;
    int encoder_num;
    unsigned int extend_flag;
    unsigned int roi_wb;
    int rotate_value;
    unsigned int hflip;
    ThumbWbYuvInfo wbyuv_info;
    unsigned int gdc_en;
    eWarpType gdc_mode;
    VencHwCrop mHwCrop;
    unsigned int en_vcu;
    FILE *wb_file;
}encode_param_t;

typedef enum {
    INPUT,
    HELP,
    ENCODE_FRAME_NUM,
    ENCODE_FORMAT,
    OUTPUT,
    SRC_SIZE,
    DST_SIZE,
    COMPARE_FILE,
    LOG_FILE,
    FREQUENCY,
    BIT_RATE,
    FRM_RATE,
    VBV_SIZE,
    GOP_SIZE,
    KEY_FRM_PERIOD,
    GOP_MODE,
    RC_MODE,
    IS_IPC,
    IS_NIGHT,
    SENSOR_TYPE,
    MOVING_TH,
    QUALITY,
    TEST_CYCLE,
    TEST_OVERLAY,
    TEST_OVERLAY_IN,
    TEST_LBC,
    TEST_AFBC,
    LIMIT_SPEED,
    I_QP_MIN,
    I_QP_MAX,
    P_QP_MIN,
    P_QP_MAX,
    QP_INIT,
    ENCODER_NUM,
    PIXEL_FORAMT,
    VCU_AUTO_MODE,
    PROFILE,
    LEVEL,
    EXTEND_FLAG,
    TEST_ROI_WB,
    ROTATE,
    HFLIP,
    WB_YUV,
    WB_YUV_RATIO,
    GDC,
    GDC_MODE,
    TEST_HW_CROP,
    TEST_VIRTUAL_ZOOM,
    ENABLE_VCU,
    INVALID
}ARGUMENT_T;

typedef struct {
    char Short[16];
    char Name[128];
    ARGUMENT_T argument;
    char Description[512];
}argument_t;

static const argument_t ArgumentMapping[] =
{
    { "-h",  "--help",    HELP,
        "Print this help" },
    { "-i",  "--input",   INPUT,
        "Input file path" },
    { "-n",  "--encode_frame_num",   ENCODE_FRAME_NUM,
        "After encoder n frames, encoder stop" },
    { "-f",  "--encode_format",  ENCODE_FORMAT,
        "0:h264 encoder, 1:jpeg_encoder, 3:h265 encoder" },
    { "-o",  "--output",  OUTPUT,
        "output file path" },
    { "-s",  "--srcsize",  SRC_SIZE,
        "src_size,can be 1920x1080 or 2160,1080,720,480,288" },
    { "-d",  "--dstsize",  DST_SIZE,
        "dst_size,can be 1920x1080 or 2160,1080,720,480,288" },
    { "-c",  "--compare",  COMPARE_FILE,
        "compare file:reference file path" },
    { "-q",  "--frequency", FREQUENCY,
        "frequency: the frequency of video engine"},
    { "-b",  "--bitrate",  BIT_RATE,
        "bitRate:kbps" },
    { "-r",  "--framerate",  FRM_RATE,
        "framerate:fps" },
    { "-v",  "--vbv_size",  VBV_SIZE,
        "vbv_size:byte" },
    { "-gs",  "--gop_size",  GOP_SIZE,
        "Gop Size:" },
    { "-kp",  "--key_frm_period",  KEY_FRM_PERIOD,
        "Key Frame Period" },
    { "-gm",  "--gop_mode",  GOP_MODE,
        "Gop Mode" },
    { "-rm",  "--rc_mode",  RC_MODE,
        "RC Mode" },
    { "-ii",  "--is_ipc",  IS_IPC,
        "Is Ipc" },
    { "-in",  "--is_night",  IS_NIGHT,
        "Is Night" },
    { "-st",  "--sensor_type",  SENSOR_TYPE,
        "Sensor Type" },
    { "-mt",  "--moving_th",  MOVING_TH,
        "Moving Th" },
    { "-qua",  "--quality",  QUALITY,
        "Quality" },
    { "-t",  "--test_cycle",   TEST_CYCLE,
        "Cycle num of testing" },
    { "-l",  "--logfile",  LOG_FILE,
        "Log file path" },
    { "-overlay",  "--overlay",  TEST_OVERLAY,
        "add the overlay function" },
    { "-overlay_in",  "--overlay_int",  TEST_OVERLAY_IN,
        "overlay intput data file" },
    { "-lbc",  "--lbc ",  TEST_LBC,
        "1: no lossy lbc, 2: lossy_2x, 3: lossy_2.5x" },
    { "-afbc",  "--afbc",  TEST_AFBC,
        "1: test afbc input data format" },
    { "-limit_sp",  "--limit speed",  LIMIT_SPEED,
        "1: limit encoder speed by framerate" },
    { "-i_qp_min",  "--i qp min",  I_QP_MIN,
        "set the i_qp_min value" },
    { "-i_qp_max",  "--i qp max",  I_QP_MAX,
        "set the i_qp_max value" },
    { "-p_qp_min",  "--i qp min",  P_QP_MIN,
        "set the p_qp_min value" },
    { "-p_qp_max",  "--i qp max",  P_QP_MAX,
        "set the p_qp_max value" },
    { "-qp_init",  "--qp init",  QP_INIT,
        "set the qp_init value" },
    { "-enc_num",  "--encoder num",  ENCODER_NUM,
        "create multi encoder" },
    { "-pformat",  "--pixel formatt",  PIXEL_FORAMT,
        "set pixel format" },
    { "-vcu_auto",  "--vcu auto mode",  VCU_AUTO_MODE,
        "vcu: 1-auto mode, 0-triger mode" },
    { "-profile",  "--profile",  PROFILE,
        "set profile" },
    { "-level",  "--level",  LEVEL,
        "set level" },
    { "-ext_flag",  "--ext_flag",  EXTEND_FLAG,
        "--ext_flag" },
    { "-roi_wb",  "--roi_wb",  TEST_ROI_WB,
        "test roi wbyuv." },
    { "-rotate",  "--rotate",  ROTATE,
        "test rotate, 0 for 0',1 for 90',2 for 180',3 for 270'" },
    { "-hflip",  "--hflip",  HFLIP,
        "test hflip" },
    { "-wb",  "--wb",  WB_YUV,
        "test YUV WB" },
    { "-wb_ratio",  "--wb_ratio",  WB_YUV_RATIO,
        "test YUV WB scaler ratio 1: 1/8; 2: 1/2; 3: 1/4" },
    { "-gdc",  "--gdc",  GDC,
        "test gdc function"},
    { "-gdc_mode",  "--gdc_mode",  GDC_MODE,
        "set gdc mode. 8: Warp_User"},
    { "-crop",  "--hw_crop",  TEST_HW_CROP,
        "test hw crop"},
    { "-virz",  "--vir_zoom",  TEST_VIRTUAL_ZOOM,
        "test virtual zoom"},
    { "-en_vcu",  "--en_vcu",  ENABLE_VCU,
        "enable vcu" },
};

typedef struct {
    unsigned int width;
    unsigned int height;
    unsigned int width_aligh16;
    unsigned int height_aligh16;
    unsigned char* argb_addr;
    unsigned int size;
}BitMapInfoS;
BitMapInfoS bit_map_info[13];//= {{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0},{0}};

static int get_bin_image_data(encoder_Context* pEncContext)
{
    int ret = 0;
    FILE* file = fopen(OUT_PUT_FILE_BIN_IMAGE, "wb");
    if(file == NULL)
    {
        printf("fopen failed: %s\n", OUT_PUT_FILE_BIN_IMAGE);
        return -1;
    }

    int ctu_size = 32;
    int log2_ctu_size_sqrt = 5;
    //int w_in_4ctu_align = 0;
    int w_in_ctu = 0;
    int h_in_ctu = 0;
    int width = pEncContext->baseConfig.nDstWidth;
    int height = pEncContext->baseConfig.nDstHeight;

    //w_in_4ctu_align = (ALIGN_XXB(ctu_size*4, config->width)) >> log2_ctu_size_sqrt;
    h_in_ctu = (ALIGN_XXB(ctu_size, height)) >> log2_ctu_size_sqrt;
    w_in_ctu = (ALIGN_XXB(ctu_size, width)) >> log2_ctu_size_sqrt;

    unsigned int buf_size = ALIGN_XXB(2, w_in_ctu * h_in_ctu) * 2;

    unsigned char* tmp_buf = malloc(buf_size);
    if(tmp_buf == NULL)
    {
        printf("malloc failed\n");
        abort();
    }
    memset(tmp_buf, 0, buf_size);

    VencGetBinImageBufInfo bin_buf_info;
    bin_buf_info.buf = tmp_buf;
    bin_buf_info.max_size = buf_size;

    ret = VideoEncGetParameter(pEncContext->pVideoEnc, VENC_IndexParamGetBinImageData, &bin_buf_info);
    if(ret <= 0)
    {
        printf("get bin image data failed: %d \n",ret);
    }
    printf("get_bin_image_data: buf_size = %d, ret = %d\n", buf_size, ret);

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
    printf("get_bin_image_data: analyze count = %d\n", count);

    fwrite(tmp_buf, 1, buf_size, file);
    fclose(file);
    free(tmp_buf);

    return 0;
}

static int get_mv_info_data_h264(encoder_Context* pEncContext)
{
    int ret = 0;
    FILE* file = fopen(OUT_PUT_FILE_MV_INFO, "wb");
    if(file == NULL)
    {
        printf("fopen failed: %s\n", OUT_PUT_FILE_MV_INFO);
        return -1;
    }

    unsigned char* tmp_buf = NULL;
    unsigned int mv_info_len = 0;
    int width = pEncContext->baseConfig.nDstWidth;
    int height = pEncContext->baseConfig.nDstHeight;

    int widthMb = (ALIGN_XXB(16, width)) >> 4;
    int heightMb = (ALIGN_XXB(16, height)) >> 4;
    int widthMb_align4 = ALIGN_XXB(4, widthMb); //((widthMb + 3) & (~3));
    mv_info_len = widthMb_align4 * heightMb * 8;

    tmp_buf = malloc(mv_info_len);
    if(tmp_buf == NULL)
    {
        printf("malloc failed\n");
        abort();
    }
    memset(tmp_buf, 0, mv_info_len);

    VencGetMvInfoBufInfo mv_buf_info;
    mv_buf_info.buf = tmp_buf;
    mv_buf_info.max_size = mv_info_len;

    ret = VideoEncGetParameter(pEncContext->pVideoEnc, VENC_IndexParamGetMvInfoData, &mv_buf_info);
    if(ret <= 0)
    {
        printf("get bin image data failed: %d \n",ret);
    }

    printf("get_mv_info_data_h264: mv_info_len = %d, ret = %d\n", mv_info_len, ret);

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
                mb_type = (((*mv_info_parcel) >> 55) & 0x1); // intra: 1;    inter: 0
                mvx = ((*mv_info_parcel) >> 47) & (0x00ff);
                mvy = ((*mv_info_parcel) >> 40) & (0x007f);
                mvx = (mvx & 0x80) ? (mvx | (~0xff)) : mvx;
                mvy = (mvy & 0x40) ? (mvy | (~0x7f)) : mvy;
            }
        }
    }

    printf("get_mv_info_data_h264: analyze mv info, k = %d\n", k);

    fwrite(tmp_buf, 1, mv_info_len, file);
    fclose(file);
    free(tmp_buf);

    return 0;
}


static int get_mv_info_data_h265(encoder_Context* pEncContext)
{
    int ret = 0;
    FILE* file = fopen(OUT_PUT_FILE_MV_INFO, "wb");
    if(file == NULL)
    {
        printf("fopen failed");
        return -1;
    }

    unsigned char* tmp_buf = NULL;
    unsigned int mv_info_len = 0;

    int ctu_size = 32;
    int log2_ctu_size_sqrt = 5;
    int w_in_4ctu_align = 0;
    int h_in_ctu = 0;
    int width = pEncContext->baseConfig.nDstWidth;
    int height = pEncContext->baseConfig.nDstHeight;
    w_in_4ctu_align = (ALIGN_XXB(ctu_size*4, width)) >> log2_ctu_size_sqrt;
    h_in_ctu = (ALIGN_XXB(ctu_size, height)) >> log2_ctu_size_sqrt;

    unsigned int width_in_ctu_16align = ALIGN_XXB(16, w_in_4ctu_align);
    mv_info_len = width_in_ctu_16align * h_in_ctu * 16;

    tmp_buf = malloc(mv_info_len);
    if(tmp_buf == NULL)
    {
        printf("malloc failed\n");
        abort();
    }
    memset(tmp_buf, 0, mv_info_len);

    VencGetMvInfoBufInfo mv_buf_info;
    mv_buf_info.buf = tmp_buf;
    mv_buf_info.max_size = mv_info_len;

    ret = VideoEncGetParameter(pEncContext->pVideoEnc, VENC_IndexParamGetMvInfoData, &mv_buf_info);
    if(ret <= 0)
    {
        printf("get bin image data failed: %d \n",ret);
    }

    printf("get_mv_info_data_h265: mv_info_len = %d, ret = %d\n", mv_info_len, ret);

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
                if(curx < width && cury < height) // inside the picture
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

    printf("get_mv_info_data_h265: analyze mv info, k = %d\n", k);

    fwrite(tmp_buf, 1, mv_info_len, file);
    fclose(file);
    free(tmp_buf);

    return 0;
}

int yu12_nv12(unsigned int width, unsigned int height, unsigned char *addr_uv,
          unsigned char *addr_tmp_uv, unsigned int fmt)
{
    unsigned int i, chroma_bytes;
    unsigned char *u_addr = NULL;
    unsigned char *v_addr = NULL;
    unsigned char *tmp_addr = NULL;

    if(fmt == VENC_CODEC_H264)
    {
        chroma_bytes = width * ALIGN_XXB(16, height) / 4;
    }
    else
    {
        chroma_bytes = width * height / 4;
    }

    u_addr = addr_uv;
    v_addr = addr_uv + chroma_bytes;
    tmp_addr = addr_tmp_uv;

    for(i=0; i<chroma_bytes; i++)
    {
        *(tmp_addr++) = *(u_addr++);
        *(tmp_addr++) = *(v_addr++);
    }

    memcpy(addr_uv, addr_tmp_uv, chroma_bytes*2);

    return 0;
}

int yu12_nv21(unsigned int width, unsigned int height, unsigned char *addr_uv,
          unsigned char *addr_tmp_uv, unsigned int fmt)
{
    unsigned int i, chroma_bytes;
    unsigned char *u_addr = NULL;
    unsigned char *v_addr = NULL;
    unsigned char *tmp_addr = NULL;

    if(fmt == VENC_CODEC_H264)
    {
        chroma_bytes = width * ALIGN_XXB(16, height) / 4;
    }
    else
    {
        chroma_bytes = width * height / 4;
    }


    u_addr = addr_uv;
    v_addr = addr_uv + chroma_bytes;
    tmp_addr = addr_tmp_uv;

    for(i=0; i<chroma_bytes; i++)
    {
        *(tmp_addr++) = *(v_addr++);
        *(tmp_addr++) = *(u_addr++);
    }

    memcpy(addr_uv, addr_tmp_uv, chroma_bytes*2);

    return 0;
}


ARGUMENT_T GetArgument(char *name)
{
    int i = 0;
    int num = sizeof(ArgumentMapping) / sizeof(argument_t);
    while(i < num)
    {
        logv("input_name:%s, i:%d, name:%s, short:%s, argument:%d, num:%d\n",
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

static void PrintDemoUsage(void)
{
    int i = 0;
    int num = sizeof(ArgumentMapping) / sizeof(argument_t);
    printf("Usage:");
    while(i < num)
    {
        printf("%-12s %-32s %s", ArgumentMapping[i].Short, ArgumentMapping[i].Name,
                ArgumentMapping[i].Description);
        printf("\n");
        i++;
    }
}

void ParseArgument(encode_param_t *encode_param, char *argument, char *value)
{
    ARGUMENT_T arg;
    unsigned int ui_val = 0;

    arg = GetArgument(argument);

    switch(arg)
    {
        case HELP:
            PrintDemoUsage();
            exit(-1);
        case INPUT:
            memset(encode_param->intput_file, 0, sizeof(encode_param->intput_file));
            sscanf(value, "%255s", encode_param->intput_file);
            printf("get input file: %s\n", encode_param->intput_file);
            break;
        case ENCODE_FRAME_NUM:
            sscanf(value, "%32u", &encode_param->encode_frame_num);
            printf("encode:%u frames\n", encode_param->encode_frame_num);
            break;
        case ENCODE_FORMAT:
            sscanf(value, "%32u", &encode_param->encode_format);
            printf("encode_format:%u 0:h264,1:jpeg,3:h265\n", encode_param->encode_format);
            break;
        case OUTPUT:
            memset(encode_param->output_file, 0, sizeof(encode_param->output_file));
            if (encode_param->encoder_num == 1) {
                sprintf(encode_param->output_file, "%s", value);
            } else {
                char outFile[64] = {0};
                sscanf(value, "%63s",outFile);
                char *tmp = strchr(value, '.');
                outFile[tmp - value] = '\0';
                sprintf(encode_param->output_file, "%s_%d", outFile, encode_param->nChannel);
                strcat(encode_param->output_file, tmp);
            }
            printf("get output file: %s\n", encode_param->output_file);
            break;
        case SRC_SIZE:
            if(strlen(value) >= 5)
            {
                sscanf(value, "%32ux%32u", &encode_param->src_width,&encode_param->src_height);
            }
            else
            {
                sscanf(value, "%32u", &encode_param->src_size);
                if(encode_param->src_size == 1080)
                {
                    encode_param->src_width = 1920;
                    encode_param->src_height = 1080;
                }
                else if(encode_param->src_size == 1088)
                {
                    encode_param->src_width = 1920;
                    encode_param->src_height = 1088;
                }
                else if(encode_param->src_size == 720)
                {
                    encode_param->src_width = 1280;
                    encode_param->src_height = 720;
                }
                else if(encode_param->src_size == 480)
                {
                    encode_param->src_width = 640;
                    encode_param->src_height = 480;
                }
                else if(encode_param->src_size == 240)
                {
                    encode_param->src_width = 368;
                    encode_param->src_height = 240;
                }
                else if(encode_param->src_size == 2160)
                {
                    encode_param->src_width = 3840;
                    encode_param->src_height = 2160;
                }
                else if(encode_param->src_size == 3456)
                {
                    encode_param->src_width = 3840;
                    encode_param->src_height = 2160;
                }
                else if(encode_param->src_size == 288)
                {
                    encode_param->src_width = 352;
                    encode_param->src_height = 288;
                }
                else if(encode_param->src_size == 1344)
                {
                    encode_param->src_width = 1344;
                    encode_param->src_height = 768;
                }
                else if(encode_param->src_size == 1536)
                {
                    encode_param->src_width = 1536;
                    encode_param->src_height = 864;
                }
                else
                {
                    encode_param->src_width = 1280;
                    encode_param->src_height = 720;
                    logw("encoder demo only support the size 1080p,720p,480p, \
                     now use the default size 720p\n");
                }
            }
            printf("get src_size: %ux%u\n", encode_param->src_width,encode_param->src_height);
            break;
        case DST_SIZE:
            if(strlen(value) >= 5)
            {
                sscanf(value, "%32ux%32u", &encode_param->dst_width,&encode_param->dst_height);
            }
            else
            {
                sscanf(value, "%32u", &encode_param->dst_size);
                if(encode_param->dst_size == 1080)
                {
                    encode_param->dst_width = 1920;
                    encode_param->dst_height = 1080;
                }
                else if(encode_param->dst_size == 1088)
                {
                    encode_param->dst_width = 1920;
                    encode_param->dst_height = 1088;
                }
                else if(encode_param->dst_size == 1344)
                {
                    encode_param->dst_width = 1344;
                    encode_param->dst_height = 756;
                }
                else if(encode_param->dst_size == 1536)
                {
                    encode_param->dst_width = 1536;
                    encode_param->dst_height = 864;
                }
                else if(encode_param->dst_size == 720)
                {
                    encode_param->dst_width = 1280;
                    encode_param->dst_height = 720;
                }
                else if(encode_param->dst_size == 480)
                {
                    encode_param->dst_width = 640;
                    encode_param->dst_height = 480;
                }
                else if(encode_param->dst_size == 240)
                {
                    encode_param->dst_width = 368;
                    encode_param->dst_height = 240;
                }
                else if(encode_param->dst_size == 2160)
                {
                    encode_param->dst_width = 3840;
                    encode_param->dst_height = 2160;
                }
                else if(encode_param->dst_size == 288)
                {
                    encode_param->dst_width = 352;
                    encode_param->dst_height = 288;
                }
                else
                {
                    encode_param->dst_width = 1280;
                    encode_param->dst_height = 720;
                    logw("encoder demo only support the size 1080p,720p,480p,\
                     now use the default size 720p\n");
                }
            }
            printf("get dst_size: %ux%u\n", encode_param->dst_width,encode_param->dst_height);
            break;
        case COMPARE_FILE:
            memset(encode_param->reference_file, 0, sizeof(encode_param->reference_file));
            sscanf(value, "%255s", encode_param->reference_file);
            encode_param->compare_flag = 1;
            printf("get reference file: %s\n", encode_param->reference_file);
            break;
        case FREQUENCY:
            sscanf(value, "%32d", &encode_param->frequency);
            printf("frequency: %d\n", encode_param->frequency);
            break;
        case BIT_RATE:
            sscanf(value, "%32d", &encode_param->bit_rate);
            printf("bit rate: %d\n", encode_param->bit_rate);
            break;
        case FRM_RATE:
            sscanf(value, "%32d", &encode_param->frame_rate);
            printf("frm rate: %d\n", encode_param->frame_rate);
            break;
        case VBV_SIZE:
            sscanf(value, "%32d", &encode_param->vbv_size);
            printf("vbv size: %dbyte\n", encode_param->vbv_size);
            break;
        case GOP_SIZE:
            sscanf(value, "%32d", &ui_val);
            encode_param->h265_func.h265Param.nGopSize = ui_val;
            printf("gop size: %d\n", ui_val);
            break;
        case KEY_FRM_PERIOD:
            sscanf(value, "%32d", &ui_val);
            encode_param->h264_func.h264Param.nMaxKeyInterval = ui_val;
            encode_param->h265_func.h265Param.idr_period = ui_val;
            printf("intra period: %dbyte\n", ui_val);
            break;
        case GOP_MODE:
            sscanf(value, "%32d", &ui_val);
            if(ui_val != 1 && ui_val != 2)
            {
                ui_val = 1;
            }
            encode_param->h264_func.h264Param.sGopParam.eGopMode = ui_val;
            encode_param->h265_func.h265Param.sGopParam.eGopMode = ui_val;
            printf("gop mode: %d 1:NormalP 2:DoubleP\n", ui_val);
            break;
        case RC_MODE:
            sscanf(value, "%32d", &ui_val);
            if(ui_val != 0 && ui_val != 1)
            {
                ui_val = 0;
            }
            encode_param->h264_func.h264Param.sRcParam.eRcMode = ui_val;
            encode_param->h265_func.h265Param.sRcParam.eRcMode = ui_val;
            printf("rc mode: %d 0:CBR 1:VBR\n", ui_val);
            break;
        case MOVING_TH:
            sscanf(value, "%32d", &ui_val);
            if(ui_val < 1 || 31 < ui_val)
            {
                ui_val = 20;
            }
            encode_param->h264_func.h264Param.sRcParam.sVbrParam.nMovingTh = ui_val;
            encode_param->h265_func.h265Param.sRcParam.sVbrParam.nMovingTh = ui_val;
            printf("moving th: %d\n", ui_val);
            break;
        case QUALITY:
            sscanf(value, "%32d", &ui_val);
            if(ui_val < 1 || 20 < ui_val)
            {
                ui_val = 10;
            }
            encode_param->h264_func.h264Param.sRcParam.sVbrParam.nQuality = ui_val;
            encode_param->h265_func.h265Param.sRcParam.sVbrParam.nQuality = ui_val;
            printf("quality: %d\n", ui_val);
            break;
        case IS_IPC:
            sscanf(value, "%32d", &encode_param->is_ipc);
            if(encode_param->is_ipc != 0 && encode_param->is_ipc != 1)
            {
                encode_param->is_ipc = 0;
            }
            printf("product case: %d 0:Normal 1:IPC\n", encode_param->is_ipc);
            break;
        case IS_NIGHT:
            sscanf(value, "%32d", &encode_param->is_night);
            if(encode_param->is_night != 0 && encode_param->is_night != 1)
            {
                encode_param->is_night = 0;
            }
            printf("is night case: %d\n", encode_param->is_night);
            break;
        case SENSOR_TYPE:
            sscanf(value, "%32d", &encode_param->sensor_type);
            if(encode_param->sensor_type != 0 && encode_param->sensor_type != 1)
            {
                encode_param->sensor_type = 1;
            }
            printf("sensor type: %d 0:DIS_WDR 1:EN_WDR\n", encode_param->sensor_type);
            break;
        case LOG_FILE:
            memset(encode_param->log_file, 0, sizeof(encode_param->log_file));
            sscanf(value, "%255s", encode_param->log_file);
            encode_param->log_flag = 1;
            printf("get log file: %s\n", encode_param->log_file);
            break;
        case TEST_CYCLE:
            sscanf(value, "%32u", &encode_param->test_cycle);
            printf("test cycle: %u\n", encode_param->test_cycle);
            break;
        case TEST_OVERLAY:
            sscanf(value, "%32u", &encode_param->test_overlay_flag);
            printf("test overlay flag: %u\n", encode_param->test_overlay_flag);
            break;
        case TEST_OVERLAY_IN:
            memset(encode_param->overlay_file, 0, sizeof(encode_param->overlay_file));
            sscanf(value, "%255s", encode_param->overlay_file);
            printf("get overlay file: %s\n", encode_param->overlay_file);
            break;
        case TEST_LBC:
            sscanf(value, "%32u", &encode_param->test_lbc);
            printf("test lbc: %u\n", encode_param->test_lbc);
            break;
        case TEST_AFBC:
            sscanf(value, "%32u", &encode_param->test_afbc);
            printf("test afbc: %u\n", encode_param->test_afbc);
            break;
        case LIMIT_SPEED:
            sscanf(value, "%32u", &encode_param->limit_encode_speed);
            printf("limit speed: %u\n", encode_param->limit_encode_speed);
            break;
        case I_QP_MIN:
            sscanf(value, "%32u", &encode_param->i_qp_min);
            printf("i_qp_min: %u\n", encode_param->i_qp_min);
            break;
        case I_QP_MAX:
            sscanf(value, "%32u", &encode_param->i_qp_max);
            printf("i_qp_max: %u\n", encode_param->i_qp_max);
            break;
        case P_QP_MIN:
            sscanf(value, "%32u", &encode_param->p_qp_min);
            printf("p_qp_min: %u\n", encode_param->p_qp_min);
            break;
        case P_QP_MAX:
            sscanf(value, "%32u", &encode_param->p_qp_max);
            printf("p_qp_max: %u\n", encode_param->p_qp_max);
            break;
        case QP_INIT:
            sscanf(value, "%32u", &encode_param->qp_init);
            printf("qp_init: %u\n", encode_param->qp_init);
            break;
        case PIXEL_FORAMT:
            sscanf(value, "%32u", &encode_param->pixel_format);
            printf("pixel_format: %u\n", encode_param->pixel_format);
            break;
        case VCU_AUTO_MODE:
            sscanf(value, "%32u", &encode_param->vcu_auto_mode);
            printf("vcu_auto_mode: %u\n", encode_param->vcu_auto_mode);
            break;
        case PROFILE:
            sscanf(value, "%32u", &encode_param->nProfile);
            printf("nProfile: %d\n", encode_param->nProfile);
            break;
        case LEVEL:
            sscanf(value, "%32u", &encode_param->nLevel);
            printf("nLevel: %d\n", encode_param->nLevel);
            break;
        case EXTEND_FLAG:
            sscanf(value, "%32u", &encode_param->extend_flag);
            printf("extend_flag: %u\n", encode_param->extend_flag);
            break;
        case TEST_ROI_WB:
            sscanf(value, "%32u", &encode_param->roi_wb);
            printf("roi_wb: %u\n", encode_param->roi_wb);
            break;
        case ROTATE:
            sscanf(value, "%32u", &encode_param->rotate_value);
            printf("rotate_value: %d\n", encode_param->rotate_value);
            break;
        case HFLIP:
            sscanf(value, "%32u", &encode_param->hflip);
            printf("hflip: %u\n", encode_param->hflip);
            break;
        case WB_YUV:
            sscanf(value, "%32u", &encode_param->wbyuv_info.b_wb_yuv);
            printf("wb_yuv: %u\n", encode_param->wbyuv_info.b_wb_yuv);
            break;
        case WB_YUV_RATIO:
            sscanf(value, "%32u", &encode_param->wbyuv_info.eIspScalerRatio);
            printf("eIspScalerRatio: %u\n", encode_param->wbyuv_info.eIspScalerRatio);
            break;
        case GDC:
            sscanf(value, "%32u", &encode_param->gdc_en);
            printf("gdc_en: %u\n", encode_param->gdc_en);
            break;
        case GDC_MODE:
            sscanf(value, "%32u", &encode_param->gdc_mode);
            printf("gdc_mode: %u\n", encode_param->gdc_mode);
            break;
        case TEST_HW_CROP:
            sscanf(value, "%32u", &encode_param->mHwCrop.bEnCrop);
            printf("bEnCrop: %u\n", encode_param->mHwCrop.bEnCrop);
            break;
        case TEST_VIRTUAL_ZOOM:
            sscanf(value, "%32u", &encode_param->mHwCrop.bVirZoom);
            printf("bVir_zoom: %u\n", encode_param->mHwCrop.bVirZoom);
            break;
        case ENABLE_VCU:
            sscanf(value, "%32u", &encode_param->en_vcu);
            printf("en_vcu: %u\n", encode_param->en_vcu);
            break;
        case INVALID:
        default:
            logd("unknowed argument :  %s\n", argument);
            break;
    }
}

int SeekPrefixNAL(char* begin)
{
    unsigned int i;
    char* pchar = begin;
    char isPrefixNAL = 1;
    char NAL[4] = {0x00, 0x00, 0x00, 0x01};

    if(!pchar)
    {
        return -1;
    }

    for(i=0; i<4; i++)
    {
        if(pchar[i] != NAL[i])
        {
            isPrefixNAL = 0;
            break;
        }
    }
    if(isPrefixNAL == 1)
    {
        isPrefixNAL = 0;
        char PrefixNAL[3] = {0x6e, 0x4e, 0x0e};
        for(i=0; i<3; i++)
        {
            if(pchar[4] == PrefixNAL[i])
            {
                isPrefixNAL = 1;
                break;
            }
        }
    }
    // read temporal_id
    if(isPrefixNAL == 1)
    {
        char TemporalID = pchar[7];
        TemporalID >>= 5;
        return TemporalID;
    }

    return -1;
}

void init_jpeg_exif(EXIFInfo *exifinfo)
{
    exifinfo->ThumbWidth = 640;
    exifinfo->ThumbHeight = 480;

    strcpy((char*)exifinfo->CameraMake,        "allwinner make test");
    strcpy((char*)exifinfo->CameraModel,        "allwinner model test");
    strcpy((char*)exifinfo->DateTime,         "2014:02:21 10:54:05");
    strcpy((char*)exifinfo->gpsProcessingMethod,  "allwinner gps");

    exifinfo->Orientation = 0;

    exifinfo->ExposureTime.num = 2;
    exifinfo->ExposureTime.den = 1000;

    exifinfo->FNumber.num = 20;
    exifinfo->FNumber.den = 10;
    exifinfo->ISOSpeed = 50;

    exifinfo->ExposureBiasValue.num= -4;
    exifinfo->ExposureBiasValue.den= 1;

    exifinfo->MeteringMode = 1;
    exifinfo->FlashUsed = 0;

    exifinfo->FocalLength.num = 1400;
    exifinfo->FocalLength.den = 100;

    exifinfo->DigitalZoomRatio.num = 4;
    exifinfo->DigitalZoomRatio.den = 1;

    exifinfo->WhiteBalance = 1;
    exifinfo->ExposureMode = 1;

    exifinfo->enableGpsInfo = 1;

    exifinfo->gps_latitude = 23.2368;
    exifinfo->gps_longitude = 24.3244;
    exifinfo->gps_altitude = 1234.5;

    exifinfo->gps_timestamp = (long)time(NULL);

    strcpy((char*)exifinfo->CameraSerialNum,  "123456789");
    strcpy((char*)exifinfo->ImageName,  "exif-name-test");
    strcpy((char*)exifinfo->ImageDescription,  "exif-descriptor-test");
}

void init_h265_gop(VencH265GopStruct *h265Gop)
{
    h265Gop->gop_size = 8;
    h265Gop->intra_period = 16;

    //h265Gop->use_lt_ref_flag = 1;
    if(h265Gop->use_lt_ref_flag)
    {
        h265Gop->max_num_ref_pics = 2;
        h265Gop->num_ref_idx_l0_default_active = 2;
        h265Gop->num_ref_idx_l1_default_active = 2;
        h265Gop->use_sps_rps_flag = 0;
    }
    else
    {
        h265Gop->max_num_ref_pics = 1;
        h265Gop->num_ref_idx_l0_default_active = 1;
        h265Gop->num_ref_idx_l1_default_active = 1;
        h265Gop->use_sps_rps_flag = 1;
    }
    //1:user config the reference info; 0:encoder config the reference info
    h265Gop->custom_rps_flag = 0;
}

void init_mb_mode(VencMBModeCtrl *pMBMode, encode_param_t *encode_param)
{
    unsigned int mb_num;
    //unsigned int j;

    mb_num = (ALIGN_XXB(16, encode_param->dst_width) >> 4)
                * (ALIGN_XXB(16, encode_param->dst_height) >> 4);
    pMBMode->p_info = malloc(sizeof(VencMBModeCtrlInfo) * mb_num);
    pMBMode->mode_ctrl_en = 1;

    #if 0
    for (j = 0; j < mb_num / 2; j++)
    {
        pMBMode->p_info[j].mb_en = 1;
        pMBMode->p_info[j].mb_skip_flag = 0;
        pMBMode->p_info[j].mb_qp = 22;
    }
    for (; j < mb_num; j++)
    {
        pMBMode->p_info[j].mb_en = 1;
        pMBMode->p_info[j].mb_skip_flag = 0;
        pMBMode->p_info[j].mb_qp = 32;
    }
    #endif
}

void init_mb_info(VencMBInfo *MBInfo, encode_param_t *encode_param)
{
    if(encode_param->encode_format == VENC_CODEC_H265)
    {
        MBInfo->num_mb = (ALIGN_XXB(32, encode_param->dst_width) *
                            ALIGN_XXB(32, encode_param->dst_height)) >> 10;
    }
    else
    {
        MBInfo->num_mb = (ALIGN_XXB(16, encode_param->dst_width) *
                            ALIGN_XXB(16, encode_param->dst_height)) >> 8;
    }
    MBInfo->p_para = (VencMBInfoPara *)malloc(sizeof(VencMBInfoPara) * MBInfo->num_mb);
    if(MBInfo->p_para == NULL)
    {
        loge("malloc MBInfo->p_para error\n");
        return;
    }
    logv("mb_num:%d, mb_info_queue_addr:%p\n", MBInfo->num_mb, MBInfo->p_para);
}


void init_fix_qp(VencFixQP *fixQP)
{
    fixQP->bEnable = 1;
    fixQP->nIQp = 35;
    fixQP->nPQp = 35;
}

void init_super_frame_cfg(VencSuperFrameConfig *sSuperFrameCfg)
{
    sSuperFrameCfg->eSuperFrameMode = VENC_SUPERFRAME_NONE;
    sSuperFrameCfg->nMaxIFrameBits = 30000*8;
    sSuperFrameCfg->nMaxPFrameBits = 15000*8;
}

void init_svc_skip(VencH264SVCSkip *SVCSkip)
{
    SVCSkip->nTemporalSVC = T_LAYER_4;
    switch(SVCSkip->nTemporalSVC)
    {
        case T_LAYER_4:
            SVCSkip->nSkipFrame = SKIP_8;
            break;
        case T_LAYER_3:
            SVCSkip->nSkipFrame = SKIP_4;
            break;
        case T_LAYER_2:
            SVCSkip->nSkipFrame = SKIP_2;
            break;
        default:
            SVCSkip->nSkipFrame = NO_SKIP;
            break;
    }
}

void init_aspect_ratio(VencH264AspectRatio *sAspectRatio)
{
    sAspectRatio->aspect_ratio_idc = 255;
    sAspectRatio->sar_width = 4;
    sAspectRatio->sar_height = 3;
}

void init_video_signal(VencH264VideoSignal *sVideoSignal)
{
    sVideoSignal->video_format = 5;
    sVideoSignal->src_colour_primaries = 0;
    sVideoSignal->dst_colour_primaries = 1;
}

void init_intra_refresh(VencCyclicIntraRefresh *sIntraRefresh)
{
    sIntraRefresh->bEnable = 1;
    sIntraRefresh->nBlockNumber = 10;
}

void init_roi(VencROIConfig *sRoiConfig)
{
    sRoiConfig[0].bEnable = 1;
    sRoiConfig[0].index = 0;
    sRoiConfig[0].nQPoffset = 10;
    sRoiConfig[0].sRect.nLeft = 0;
    sRoiConfig[0].sRect.nTop = 0;
    sRoiConfig[0].sRect.nWidth = 1280;
    sRoiConfig[0].sRect.nHeight = 320;

    sRoiConfig[1].bEnable = 1;
    sRoiConfig[1].index = 1;
    sRoiConfig[1].nQPoffset = 10;
    sRoiConfig[1].sRect.nLeft = 320;
    sRoiConfig[1].sRect.nTop = 180;
    sRoiConfig[1].sRect.nWidth = 320;
    sRoiConfig[1].sRect.nHeight = 180;

    sRoiConfig[2].bEnable = 1;
    sRoiConfig[2].index = 2;
    sRoiConfig[2].nQPoffset = 10;
    sRoiConfig[2].sRect.nLeft = 320;
    sRoiConfig[2].sRect.nTop = 180;
    sRoiConfig[2].sRect.nWidth = 320;
    sRoiConfig[2].sRect.nHeight = 180;

    sRoiConfig[3].bEnable = 1;
    sRoiConfig[3].index = 3;
    sRoiConfig[3].nQPoffset = 10;
    sRoiConfig[3].sRect.nLeft = 320;
    sRoiConfig[3].sRect.nTop = 180;
    sRoiConfig[3].sRect.nWidth = 320;
    sRoiConfig[3].sRect.nHeight = 180;
}

void init_alter_frame_rate_info(VencAlterFrameRateInfo *pAlterFrameRateInfo)
{
    memset(pAlterFrameRateInfo, 0 , sizeof(VencAlterFrameRateInfo));
    pAlterFrameRateInfo->bEnable = 1;
    pAlterFrameRateInfo->bUseUserSetRoiInfo = 1;
    pAlterFrameRateInfo->sRoiBgFrameRate.nSrcFrameRate = 25;
    pAlterFrameRateInfo->sRoiBgFrameRate.nDstFrameRate = 5;

    pAlterFrameRateInfo->roi_param[0].bEnable = 1;
    pAlterFrameRateInfo->roi_param[0].index = 0;
    pAlterFrameRateInfo->roi_param[0].nQPoffset = 10;
    pAlterFrameRateInfo->roi_param[0].roi_abs_flag = 1;
    pAlterFrameRateInfo->roi_param[0].sRect.nLeft = 0;
    pAlterFrameRateInfo->roi_param[0].sRect.nTop = 0;
    pAlterFrameRateInfo->roi_param[0].sRect.nWidth = 320;
    pAlterFrameRateInfo->roi_param[0].sRect.nHeight = 320;

    pAlterFrameRateInfo->roi_param[1].bEnable = 1;
    pAlterFrameRateInfo->roi_param[1].index = 0;
    pAlterFrameRateInfo->roi_param[1].nQPoffset = 10;
    pAlterFrameRateInfo->roi_param[1].roi_abs_flag = 1;
    pAlterFrameRateInfo->roi_param[1].sRect.nLeft = 320;
    pAlterFrameRateInfo->roi_param[1].sRect.nTop = 320;
    pAlterFrameRateInfo->roi_param[1].sRect.nWidth = 320;
    pAlterFrameRateInfo->roi_param[1].sRect.nHeight = 320;
}

void init_enc_proc_info(VeProcSet *ve_proc_set)
{
    ve_proc_set->bProcEnable = 1;
    ve_proc_set->nProcFreq = 3;
}

void init_overlay_info(VencOverlayInfoS *pOverlayInfo, encode_param_t *encode_param)
{
    int i;
    unsigned char num_bitMap = 4;
    BitMapInfoS* pBitMapInfo;
    unsigned int time_id_list[19];
    unsigned int start_mb_x;
    unsigned int start_mb_y;

    memset(pOverlayInfo, 0, sizeof(VencOverlayInfoS));

#if 0
    char filename[64];
    int ret;
    for(i = 0; i < num_bitMap; i++)
    {
        FILE* icon_hdle = NULL;
        int width  = 0;
        int height = 0;

        sprintf(filename, "%s%d.bmp", "/mnt/libcedarc/bitmap/icon_720p_",i);

        icon_hdle   = fopen(filename, "r");
        if (icon_hdle == NULL) {
            printf("get wartermark %s error\n", filename);
            return;
        }

        //get watermark picture size
        fseek(icon_hdle, 18, SEEK_SET);
        fread(&width, 1, 4, icon_hdle);
        fread(&height, 1, 4, icon_hdle);

        fseek(icon_hdle, 54, SEEK_SET);

        bit_map_info[i].argb_addr = NULL;
        bit_map_info[i].width = 0;
        bit_map_info[i].height = 0;

        bit_map_info[i].width = width;
        bit_map_info[i].height = height*(-1);

        bit_map_info[i].width_aligh16 = ALIGN_XXB(16, bit_map_info[i].width);
        bit_map_info[i].height_aligh16 = ALIGN_XXB(16, bit_map_info[i].height);
        if(bit_map_info[i].argb_addr == NULL) {
            bit_map_info[i].argb_addr =
            (unsigned char*)malloc(bit_map_info[i].width_aligh16*bit_map_info[i].height_aligh16*4);

            if(bit_map_info[i].argb_addr == NULL)
            {
                loge("malloc bit_map_info[%d].argb_addr fail\n", i);
                return;
            }
        }
        logd("bitMap[%d] size[%d,%d], size_align16[%d, %d], argb_addr:%p\n", i,
                                    bit_map_info[i].width,
                                    bit_map_info[i].height,
                                    bit_map_info[i].width_aligh16,
                                    bit_map_info[i].height_aligh16,
                                    bit_map_info[i].argb_addr);

        ret = fread(bit_map_info[i].argb_addr, 1,
            bit_map_info[i].width*bit_map_info[i].height*4, icon_hdle);
        if(ret != bit_map_info[i].width*bit_map_info[i].height*4)
            loge("read bitMap[%d] error, ret value:%d\n", i, ret);

        bit_map_info[i].size = bit_map_info[i].width_aligh16 * bit_map_info[i].height_aligh16 * 4;

        if (icon_hdle) {
            fclose(icon_hdle);
            icon_hdle = NULL;
        }
    }

    //time 2017-04-27 18:28:26
    time_id_list[0] = 2;
    time_id_list[1] = 0;
    time_id_list[2] = 1;
    time_id_list[3] = 7;
    time_id_list[4] = 11;
    time_id_list[5] = 0;
    time_id_list[6] = 4;
    time_id_list[7] = 11;
    time_id_list[8] = 2;
    time_id_list[9] = 7;
    time_id_list[10] = 10;
    time_id_list[11] = 1;
    time_id_list[12] = 8;
    time_id_list[13] = 12;
    time_id_list[14] = 2;
    time_id_list[15] = 8;
    time_id_list[16] = 12;
    time_id_list[17] = 2;
    time_id_list[18] = 6;

    logd("pOverlayInfo:%p\n", pOverlayInfo);
    pOverlayInfo->blk_num = 19;
#else
        FILE* icon_hdle = NULL;
        int width  = 464;
        int height = 32;
        int pix_size = 4;
        memset(time_id_list, 0 ,sizeof(time_id_list));

        icon_hdle = fopen(encode_param->overlay_file, "r");
        logd("icon_hdle = %p",icon_hdle);
        if (icon_hdle == NULL) {
            return;
        }

        pOverlayInfo->argb_type = VENC_OVERLAY_ARGB8888;
        pix_size = pOverlayInfo->argb_type == VENC_OVERLAY_ARGB8888 ? 4 : 2;

        for(i = 0; i < num_bitMap; i++)
        {
            bit_map_info[i].argb_addr = NULL;
            bit_map_info[i].width = width;
            bit_map_info[i].height = height;

            bit_map_info[i].width_aligh16 = ALIGN_XXB(16, bit_map_info[i].width);
            bit_map_info[i].height_aligh16 = ALIGN_XXB(16, bit_map_info[i].height);
            if(bit_map_info[i].argb_addr == NULL) {
                bit_map_info[i].argb_addr =
            (unsigned char*)malloc(bit_map_info[i].width_aligh16 * bit_map_info[i].height_aligh16 * pix_size);

                if(bit_map_info[i].argb_addr == NULL)
                {
                    loge("malloc bit_map_info[%d].argb_addr fail\n", i);
                    if (icon_hdle) {
                        fclose(icon_hdle);
                        icon_hdle = NULL;
                    }

                    return;
                }
            }
            logd("bitMap[%d] size[%d,%d], size_align16[%d, %d], argb_addr:%p\n", i,
                                                        bit_map_info[i].width,
                                                        bit_map_info[i].height,
                                                        bit_map_info[i].width_aligh16,
                                                        bit_map_info[i].height_aligh16,
                                                        bit_map_info[i].argb_addr);

            int ret;
            int rd_len = bit_map_info[i].width * bit_map_info[i].height * pix_size;
             ret = fread(bit_map_info[i].argb_addr, 1, rd_len, icon_hdle);
            if(ret != rd_len)
            loge("read bitMap[%d] error, ret value:%d\n", i, ret);

            bit_map_info[i].size = rd_len;
            fseek(icon_hdle, 0, SEEK_SET);
        }
        if (icon_hdle) {
            fclose(icon_hdle);
            icon_hdle = NULL;
        }
#endif

        pOverlayInfo->blk_num = num_bitMap;
        logd("blk_num:%d, argb_type:%d\n", pOverlayInfo->blk_num, pOverlayInfo->argb_type);
        pOverlayInfo->invert_threshold = 200;
        pOverlayInfo->invert_mode = 3;

        start_mb_x = 0;
        start_mb_y = 0;
        for(i=0; i<pOverlayInfo->blk_num; i++)
        {
            //id = time_id_list[i];
            //pBitMapInfo = &bit_map_info[id];
            pBitMapInfo = &bit_map_info[i];

            pOverlayInfo->overlayHeaderList[i].start_mb_x = start_mb_x;
            pOverlayInfo->overlayHeaderList[i].start_mb_y = start_mb_y;
            pOverlayInfo->overlayHeaderList[i].end_mb_x = start_mb_x
                                        + (pBitMapInfo->width_aligh16 / 16 - 1);
            pOverlayInfo->overlayHeaderList[i].end_mb_y = start_mb_y
                                        + (pBitMapInfo->height_aligh16 / 16 -1);

            pOverlayInfo->overlayHeaderList[i].extra_alpha_flag = 0;
            pOverlayInfo->overlayHeaderList[i].extra_alpha = 8;
            if(i%3 == 0)
                pOverlayInfo->overlayHeaderList[i].overlay_type = LUMA_REVERSE_OVERLAY;
            else if(i%2 == 0 && i!=0)
                pOverlayInfo->overlayHeaderList[i].overlay_type = COVER_OVERLAY;
            else
                pOverlayInfo->overlayHeaderList[i].overlay_type = NORMAL_OVERLAY;

            // pOverlayInfo->overlayHeaderList[i].overlay_type = NORMAL_OVERLAY;
            // pOverlayInfo->overlayHeaderList[i].reverse_unit_mb_w_minus1 = 0;
            // pOverlayInfo->overlayHeaderList[i].reverse_unit_mb_h_minus1 = 0;
            //pOverlayInfo->overlayHeaderList[i].bforce_reverse_flag = 1;

            if(pOverlayInfo->overlayHeaderList[i].overlay_type == COVER_OVERLAY)
            {
                pOverlayInfo->overlayHeaderList[i].cover_yuv.cover_y = 0xff;
                pOverlayInfo->overlayHeaderList[i].cover_yuv.cover_u = 0xff;
                pOverlayInfo->overlayHeaderList[i].cover_yuv.cover_v = 0xff;
            }

            //pOverlayInfo->overlayHeaderList[i].bforce_reverse_flag = 1;

            pOverlayInfo->overlayHeaderList[i].overlay_blk_addr = pBitMapInfo->argb_addr;
            pOverlayInfo->overlayHeaderList[i].bitmap_size = pBitMapInfo->size;

            logv("blk_%d[%d], start_mb[%d,%d], end_mb[%d,%d],extra_alpha_flag:%d, extra_alpha:%d\n",
                                i,
                                time_id_list[i],
                                pOverlayInfo->overlayHeaderList[i].start_mb_x,
                                pOverlayInfo->overlayHeaderList[i].start_mb_y,
                                pOverlayInfo->overlayHeaderList[i].end_mb_x,
                                pOverlayInfo->overlayHeaderList[i].end_mb_y,
                                pOverlayInfo->overlayHeaderList[i].extra_alpha_flag,
                                pOverlayInfo->overlayHeaderList[i].extra_alpha);
            logv("overlay_type:%d, cover_yuv[%d,%d,%d], overlay_blk_addr:%p, bitmap_size:%d\n",
                                pOverlayInfo->overlayHeaderList[i].overlay_type,
                                pOverlayInfo->overlayHeaderList[i].cover_yuv.cover_y,
                                pOverlayInfo->overlayHeaderList[i].cover_yuv.cover_u,
                                pOverlayInfo->overlayHeaderList[i].cover_yuv.cover_v,
                                pOverlayInfo->overlayHeaderList[i].overlay_blk_addr,
                                pOverlayInfo->overlayHeaderList[i].bitmap_size);
            //if(i != 5)
            {
                start_mb_x += pBitMapInfo->width_aligh16 / 16;
                start_mb_y += pBitMapInfo->height_aligh16 / 16;
            }
        }

    return;
}

int init_Roi_config(VencBaseConfig *baseConfig, VencCopyROIConfig*pRoiConfig)
{
    unsigned int i, j, idx, num, nyLen;
    struct ScMemOpsS *_memops = baseConfig->memops;
    void *veOps = (void *)baseConfig->veOpsS;
    void *pVeopsSelf = baseConfig->pVeOpsSelf;
    CEDARC_UNUSE(_memops);
    CEDARC_UNUSE(veOps);
    CEDARC_UNUSE(pVeopsSelf);

    nyLen = 0;
    num = 16;
    pRoiConfig->bEnable = 1;
    pRoiConfig->num = num;

    for(i=0; i<4; i++)
    {
        for(j=0; j<4; j++)
        {
            idx = i*4 + j;
            pRoiConfig->sRect[idx].nTop = 270*i;
            pRoiConfig->sRect[idx].nLeft = 430*j;
            pRoiConfig->sRect[idx].nWidth= 320;
            pRoiConfig->sRect[idx].nHeight = 240;
            nyLen += ALIGN_16B(pRoiConfig->sRect[idx].nWidth) * ALIGN_16B(pRoiConfig->sRect[idx].nHeight);
        }
    }

     pRoiConfig->pRoiYAddrVir = (unsigned char*)EncAdapterMemPalloc(nyLen);
     if(pRoiConfig->pRoiYAddrVir == NULL)
     {
          loge("error:palloc roi Y buffer error,return -1");
          return -1;
     }
     memset(pRoiConfig->pRoiYAddrVir, 0x80, nyLen);
     EncAdapterMemFlushCache(pRoiConfig->pRoiYAddrVir, nyLen);
     pRoiConfig->pRoiYAddrPhy =
            (unsigned long)EncAdapterMemGetPhysicAddress(pRoiConfig->pRoiYAddrVir);

      pRoiConfig->pRoiCAddrVir = (unsigned char*)EncAdapterMemPalloc(nyLen/2);
      if(pRoiConfig->pRoiCAddrVir == NULL)
      {
           loge("error:palloc roi C buffer error,return -1");
           EncAdapterMemPfree(pRoiConfig->pRoiYAddrVir);
           pRoiConfig->pRoiYAddrVir= NULL;
           return -1;
      }
      memset(pRoiConfig->pRoiCAddrVir, 0x80, nyLen/2);
      EncAdapterMemFlushCache(pRoiConfig->pRoiCAddrVir, nyLen/2);
      pRoiConfig->pRoiCAddrPhy =
            (unsigned long)EncAdapterMemGetPhysicAddress(pRoiConfig->pRoiCAddrVir);

      logd("nRoiYLen=%d", nyLen);
      logd("pRoiYAddrVir=%p, pRoiCAddrVir=%p", pRoiConfig->pRoiYAddrVir, pRoiConfig->pRoiCAddrVir);
      logd("pRoiYAddrPhy=%lx, pRoiCAddrPhy=%lx", pRoiConfig->pRoiYAddrPhy, pRoiConfig->pRoiCAddrPhy);
      return 0;
}

#define GDC_LUTX_PATH "/mnt/gdc_test/test_x.txt"
#define GDC_LUTY_PATH "/mnt/gdc_test/test_y.txt"

static void setting_gdc_user_mode(sInputPara *pGdcParam, encode_param_t *encode_param)
{
    int width = 0, height = 0, lut_w = 0, lut_h = 0, lut_size = 0;
    FILE *fp = NULL;

    if (encode_param->mHwCrop.bEnCrop) {
        width = encode_param->mHwCrop.CropRect.nWidth;
        height = encode_param->mHwCrop.CropRect.nHeight;
    } else {
        width = encode_param->dst_width;
        height = encode_param->dst_height;
    }
    lut_w = (int)floor((width  + 15) / 16) + 1;
    lut_h = (int)floor((height + 15) / 16) + 1;
    lut_size = lut_w * lut_h * sizeof(short);
    //lut_size = 29302;
    logw("lut_w %d lut_h %d lut_size %d", lut_w, lut_h, lut_size);

    pGdcParam->lut_x = (short*)calloc(1, lut_size);
    pGdcParam->lut_y = (short*)calloc(1, lut_size);
#if 0
//user custom.
    memcpy(pGdcParam->lut_x, user_define_buffer_x, size);
    memcpy(pGdcParam->lut_x, user_define_buffer_y, size);
#else
    fp = fopen(GDC_LUTX_PATH, "rb");
    if (fp != NULL) {
        fread(pGdcParam->lut_x, sizeof(short), lut_size, fp);
        fclose(fp);
        fp = NULL;
    } else {
        logw("read file %s error!", GDC_LUTX_PATH);
    }

    fp = fopen(GDC_LUTY_PATH, "rb");
    if (fp != NULL) {
        fread(pGdcParam->lut_y, sizeof(short), lut_size, fp);
        fclose(fp);
        fp = NULL;
    } else {
        logw("read file %s error!", GDC_LUTY_PATH);
    }
#endif
}

static void initGdcFunc(sInputPara *pGdcParam, encode_param_t *encode_param)
{
    pGdcParam->bGDC_en = 1;
    pGdcParam->warpMode = encode_param->gdc_mode;
    if (pGdcParam->warpMode == Warp_User) {
        setting_gdc_user_mode(pGdcParam, encode_param);
        return ;
    }
    if (pGdcParam->warpMode == Warp_LDC_Pro) {
        char str[64] = "/mnt/gdc_test/ldcpro_2d_str100.bin";
        logd("sizeof(str) %d", sizeof(str));
        memcpy(pGdcParam->path_lut_ldc_pro, str, sizeof(str));
    }
    pGdcParam->mountMode = Mount_Wall;
    pGdcParam->calib_pic_w  = 2560;
    pGdcParam->calib_pic_h = 1440;

    pGdcParam->fx = 2055.88;
    pGdcParam->fy = 2042.50;
    pGdcParam->cx = 1279.50;
    pGdcParam->cy = 719.50;
    pGdcParam->fx_scale = 1994.32;
    pGdcParam->fy_scale = 1981.34;
    pGdcParam->cx_scale = 1279.50;
    pGdcParam->cy_scale = 719.50;

    pGdcParam->eLensDistModel = DistModel_WideAngle;

    pGdcParam->distCoef_wide_ra[0] = -0.3849;
    pGdcParam->distCoef_wide_ra[1] = 0.1567;
    pGdcParam->distCoef_wide_ra[2] = -0.0030;
    pGdcParam->distCoef_wide_ta[0] = -0.00005;
    pGdcParam->distCoef_wide_ta[1] = 0.0016;

    pGdcParam->distCoef_fish_k[0]  = -0.0246;
    pGdcParam->distCoef_fish_k[1]  = -0.0164;
    pGdcParam->distCoef_fish_k[2]  = 0.0207;
    pGdcParam->distCoef_fish_k[3]  = -0.0074;

    pGdcParam->centerOffsetX         =      0;
    pGdcParam->centerOffsetY         =      0;
    pGdcParam->rotateAngle           =      0;     //[0,360]
    pGdcParam->radialDistortCoef     =      0;     //[-255,255]
    pGdcParam->trapezoidDistortCoef  =      0;     //[-255,255]
    pGdcParam->fanDistortCoef        =      0;     //[-255,255]
    pGdcParam->pan                   =      0;     //pano360:[0,360]; others:[-90,90]
    pGdcParam->tilt                  =      0;     //[-90,90]
    pGdcParam->zoomH                 =      100;   //[0,100]
    pGdcParam->zoomV                 =      100;   //[0,100]
    pGdcParam->scale                 =      100;   //[0,100]
    pGdcParam->innerRadius           =      0;     //[0,width/2]
    pGdcParam->roll                  =      0;     //[-90,90]
    pGdcParam->pitch                 =      0;     //[-90,90]
    pGdcParam->yaw                   =      0;     //[-90,90]

    pGdcParam->perspFunc             =    Persp_Only;
    pGdcParam->perspectiveProjMat[0] =    1.0;
    pGdcParam->perspectiveProjMat[1] =    0.0;
    pGdcParam->perspectiveProjMat[2] =    0.0;
    pGdcParam->perspectiveProjMat[3] =    0.0;
    pGdcParam->perspectiveProjMat[4] =    1.0;
    pGdcParam->perspectiveProjMat[5] =    0.0;
    pGdcParam->perspectiveProjMat[6] =    0.0;
    pGdcParam->perspectiveProjMat[7] =    0.0;
    pGdcParam->perspectiveProjMat[8] =    1.0;

    if(pGdcParam->warpMode == Warp_LDC)
    {
        pGdcParam->birdsImg_width    = 768;
        pGdcParam->birdsImg_height   = 1080;
    }
    pGdcParam->mountHeight           =      0.85; //meters
    pGdcParam->roiDist_ahead         =      4.5;  //meters
    pGdcParam->roiDist_left          =     -1.5;  //meters
    pGdcParam->roiDist_right         =      1.5;  //meters
    pGdcParam->roiDist_bottom        =      0.65; //meters

    pGdcParam->peaking_en            =      1;    //0/1
    pGdcParam->peaking_clamp         =      1;    //0/1
    pGdcParam->peak_m                =     16;    //[0,63]
    pGdcParam->th_strong_edge        =      6;    //[0,15]
    pGdcParam->peak_weights_strength =      2;    //[0,15]
    return ;
}

void init_jpeg_rate_ctrl(jpeg_func_t *jpeg_func)
{
    jpeg_func->jpeg_biteRate = 12*1024*1024;
    jpeg_func->jpeg_frameRate = 30;
    jpeg_func->bitRateRange.bitRateMax = 14*1024*1024;
    jpeg_func->bitRateRange.bitRateMin = 10*1024*1024;
}

int initH264Func(encode_param_t *encode_param)
{
    h264_func_t *h264_func = &encode_param->h264_func;

    //init h264Param
    h264_func->h264Param.bEntropyCodingCABAC = 1;
    h264_func->h264Param.nBitrate = encode_param->bit_rate;
    h264_func->h264Param.nFramerate = encode_param->frame_rate;
    h264_func->h264Param.nCodingMode = VENC_FRAME_CODING;
    if (encode_param->nProfile != 0)
        h264_func->h264Param.sProfileLevel.nProfile = encode_param->nProfile;
    else
        h264_func->h264Param.sProfileLevel.nProfile = VENC_H264ProfileHigh;

    if (encode_param->nLevel != 0)
        h264_func->h264Param.sProfileLevel.nLevel = encode_param->nLevel;
    else
        h264_func->h264Param.sProfileLevel.nLevel = VENC_H264Level51;

    logv("nProfile %d nLevel %d", h264_func->h264Param.sProfileLevel.nProfile, h264_func->h264Param.sProfileLevel.nLevel);

     if(h264_func->h264Param.nMaxKeyInterval == 0)
    {
        h264_func->h264Param.nMaxKeyInterval = 30;
    }

    if(0 < encode_param->i_qp_min && encode_param->i_qp_max < 52
        && encode_param->i_qp_min < encode_param->i_qp_max)
    {
        h264_func->h264Param.sQPRange.nMinqp = encode_param->i_qp_min;
        h264_func->h264Param.sQPRange.nMaxqp = encode_param->i_qp_max;

    }
    else
    {
        h264_func->h264Param.sQPRange.nMinqp = 10;
        h264_func->h264Param.sQPRange.nMaxqp = 50;
    }

    if(0 < encode_param->p_qp_min && encode_param->p_qp_max < 52
        && encode_param->p_qp_min < encode_param->p_qp_max)
    {
        h264_func->h264Param.sQPRange.nMinPqp = encode_param->p_qp_min;
        h264_func->h264Param.sQPRange.nMaxPqp = encode_param->p_qp_max;

    }
    else
    {
        h264_func->h264Param.sQPRange.nMinPqp = 10;
        h264_func->h264Param.sQPRange.nMaxPqp = 50;
    }

    if(0 < encode_param->qp_init && encode_param->qp_init < 52)
    {
        h264_func->h264Param.sQPRange.nQpInit = encode_param->qp_init;
    }
    else
    {
        h264_func->h264Param.sQPRange.nQpInit = 30;
    }

    //h264_func->h264Param.bLongRefEnable = 1;
    //h264_func->h264Param.nLongRefPoc = 0;

#if 0
    h264_func->sH264Smart.img_bin_en = 1;
    h264_func->sH264Smart.img_bin_th = 27;
    h264_func->sH264Smart.shift_bits = 2;
    h264_func->sH264Smart.smart_fun_en = 1;
#endif

    //init VencMBModeCtrl
    init_mb_mode(&h264_func->h264MBMode, encode_param);

    //init VencMBInfo
    init_mb_info(&h264_func->MBInfo, encode_param);

    //init VencH264FixQP
    init_fix_qp(&h264_func->fixQP);

    //init VencSuperFrameConfig
    init_super_frame_cfg(&h264_func->sSuperFrameCfg);

    //init VencH264SVCSkip
    init_svc_skip(&h264_func->SVCSkip);

    //init VencH264AspectRatio
    init_aspect_ratio(&h264_func->sAspectRatio);

    //init VencH264AspectRatio
    init_video_signal(&h264_func->sVideoSignal);

    //init CyclicIntraRefresh
    init_intra_refresh(&h264_func->sIntraRefresh);

    //init VencROIConfig
    init_roi(h264_func->sRoiConfig);

    //init proc info
    init_enc_proc_info(&h264_func->sVeProcInfo);

    //init VencOverlayConfig
    init_overlay_info(&h264_func->sOverlayInfo, encode_param);

    h264_func->mTiming.fixed_frame_rate_flag  = 1;
    h264_func->mTiming.num_units_in_tick = 1000;
    h264_func->mTiming.time_scale = h264_func->mTiming.num_units_in_tick*encode_param->frame_rate*2;

    return 0;
}

int initH265Func(encode_param_t *encode_param)
{
    h265_func_t *h265_func = &encode_param->h265_func;

    h265_func->h265Param.nBitrate = encode_param->bit_rate;
    h265_func->h265Param.nFramerate = encode_param->frame_rate;
    h265_func->h265Param.sProfileLevel.nProfile = VENC_H265ProfileMain;
    h265_func->h265Param.sProfileLevel.nLevel = VENC_H265Level41;
    h265_func->h265Param.nQPInit = 30;
    if(h265_func->h265Param.idr_period == 0)
    {
        h265_func->h265Param.idr_period = 30;
    }
    if(h265_func->h265Param.nGopSize == 0)
    {
        h265_func->h265Param.nGopSize = h265_func->h265Param.idr_period;
    }
    h265_func->h265Param.nIntraPeriod = h265_func->h265Param.idr_period;

    if(0 < encode_param->i_qp_min && encode_param->i_qp_max < 52
        && encode_param->i_qp_min < encode_param->i_qp_max)
    {
        h265_func->h265Param.sQPRange.nMaxqp = encode_param->i_qp_max;
        h265_func->h265Param.sQPRange.nMinqp = encode_param->i_qp_min;
    }
    else
    {
        h265_func->h265Param.sQPRange.nMaxqp = 52;
        h265_func->h265Param.sQPRange.nMinqp = 10;
    }

    if(0 < encode_param->p_qp_min && encode_param->p_qp_max < 52
        && encode_param->p_qp_min < encode_param->p_qp_max)
    {
        h265_func->h265Param.sQPRange.nMinPqp = encode_param->p_qp_min;
        h265_func->h265Param.sQPRange.nMaxPqp = encode_param->p_qp_max;

    }
    else
    {
        h265_func->h265Param.sQPRange.nMinPqp = 10;
        h265_func->h265Param.sQPRange.nMaxPqp = 50;
    }

    if(0 < encode_param->qp_init && encode_param->qp_init < 52)
    {
        h265_func->h265Param.sQPRange.nQpInit = encode_param->qp_init;
    }
    else
    {
        h265_func->h265Param.sQPRange.nQpInit = 30;
    }

    //h265_func->h265Param.bLongTermRef = 1;

#if 0
    h265_func->h265Hvs.hvs_en = 1;
    h265_func->h265Hvs.th_dir = 24;
    h265_func->h265Hvs.th_coef_shift = 4;

    h265_func->h265Trc.inter_tend = 63;
    h265_func->h265Trc.skip_tend = 3;
    h265_func->h265Trc.merge_tend = 0;

    h265_func->h265Smart.img_bin_en = 1;
    h265_func->h265Smart.img_bin_th = 27;
    h265_func->h265Smart.shift_bits = 2;
    h265_func->h265Smart.smart_fun_en = 1;
#endif

    h265_func->h265_rc_frame_total = 20*h265_func->h265Param.nGopSize;

    //init H265Gop
    //init_h265_gop(&h265_func->h265Gop);

    //init VencMBModeCtrl
    init_mb_mode(&h265_func->h265MBMode, encode_param);

    //init VencMBInfo
    init_mb_info(&h265_func->MBInfo, encode_param);

    //init VencH264FixQP
    init_fix_qp(&h265_func->fixQP);

    //init VencSuperFrameConfig
    init_super_frame_cfg(&h265_func->sSuperFrameCfg);

    //init VencH264SVCSkip
    init_svc_skip(&h265_func->SVCSkip);

    //init VencH264AspectRatio
    init_aspect_ratio(&h265_func->sAspectRatio);

    //init VencH264AspectRatio
    init_video_signal(&h265_func->sVideoSignal);

    //init CyclicIntraRefresh
    init_intra_refresh(&h265_func->sIntraRefresh);

    //init VencROIConfig
    init_roi(h265_func->sRoiConfig);

    //init alter frameRate info
    init_alter_frame_rate_info(&h265_func->sAlterFrameRateInfo);

    //init proc info
    init_enc_proc_info(&h265_func->sVeProcInfo);

    //init VencOverlayConfig
    init_overlay_info(&h265_func->sOverlayInfo, encode_param);

    return 0;
}

int initJpegFunc(jpeg_func_t *jpeg_func, encode_param_t *encode_param)
{
    memset(jpeg_func, 0, sizeof(jpeg_func_t));

    jpeg_func->quality = 95;
    if(encode_param->encode_frame_num > 1)
        jpeg_func->jpeg_mode = 1;
    else
        jpeg_func->jpeg_mode = 0;

    if(0 == jpeg_func->jpeg_mode)
        init_jpeg_exif(&jpeg_func->exifinfo);
    else if(1 == jpeg_func->jpeg_mode)
        init_jpeg_rate_ctrl(jpeg_func);
    else
    {
        loge("encoder do not support the jpeg_mode:%d\n", jpeg_func->jpeg_mode);
        return -1;
    }
    logv("jpeg_mode:%d\n", jpeg_func->jpeg_mode);
     //init VencOverlayConfig
    init_overlay_info(&jpeg_func->sOverlayInfo, encode_param);

    return 0;

}

static void initHwCropInfo(VencHwCrop *pHwCrop, VencBaseConfig *pbaseConfig)
{
    pHwCrop->bEnCrop = 1;
    pHwCrop->CropRect.nLeft = 240;
    pHwCrop->CropRect.nTop = 240;
    pHwCrop->CropRect.nWidth = 640;
    pHwCrop->CropRect.nHeight = 480;
    //original output size used for encpp use.
    pHwCrop->ori_out_width = pbaseConfig->nDstWidth;
    pHwCrop->ori_out_height = pbaseConfig->nDstHeight;
    //HW crop, output size is crop size.
    pbaseConfig->nDstWidth = pHwCrop->CropRect.nWidth;
    pbaseConfig->nDstHeight = pHwCrop->CropRect.nHeight;
}

static int setEncParam(VideoEncoder *pVideoEnc ,encode_param_t *encode_param, VencBaseConfig *pbaseConfig)
{
    int result = 0;
    VeProcSet mProcSet;
    mProcSet.bProcEnable = 1;
    mProcSet.nProcFreq = 30;
    mProcSet.nStatisBitRateTime = 1000;
    mProcSet.nStatisFrRateTime  = 1000;
    VideoEncSetParameter(pVideoEnc, VENC_IndexParamProcSet, &mProcSet);

#if ENABLE_GET_BIN_IMAGE_DATA
    VencBinImageParam bin_image_param;
    bin_image_param.enable = 1;
    bin_image_param.moving_th = 20;

    VideoEncSetParameter(pVideoEnc, VENC_IndexParamEnableGetBinImage, &bin_image_param);
#endif

#if ENABLE_GET_MV_INFO_DATA
    unsigned int bEnable = 1;
    VideoEncSetParameter(pVideoEnc, VENC_IndexParamEnableMvInfo, &bEnable);
#endif

#ifdef USE_VIDEO_SIGNAL
    VencH264VideoSignal mVencVideoSignal;
    memset(&mVencVideoSignal, 0, sizeof(VencH264VideoSignal));
    mVencVideoSignal.video_format = DEFAULT;
    mVencVideoSignal.full_range_flag = 0;
    mVencVideoSignal.src_colour_primaries = VENC_BT709;
    mVencVideoSignal.dst_colour_primaries = VENC_BT709;
#endif

    if(encode_param->encode_format == VENC_CODEC_JPEG)
    {
        result = initJpegFunc(&encode_param->jpeg_func, encode_param);
        if(result)
        {
            loge("initJpegFunc error, return \n");
            return -1;
        }
        unsigned int vbv_size = encode_param->vbv_size > 0 ? encode_param->vbv_size : 2 * encode_param->dst_width * encode_param->dst_height;
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetVbvSize, &vbv_size);
        if(1 == encode_param->jpeg_func.jpeg_mode)
        {
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamJpegEncMode, &encode_param->jpeg_func.jpeg_mode);
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamBitrate, &encode_param->jpeg_func.jpeg_biteRate);
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamFramerate, &encode_param->jpeg_func.jpeg_frameRate);
            VideoEncSetParameter(pVideoEnc,
                                    VENC_IndexParamSetBitRateRange, &encode_param->jpeg_func.bitRateRange);

        }
        else
        {
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamJpegQuality, &encode_param->jpeg_func.quality);
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamJpegExifInfo, &encode_param->jpeg_func.exifinfo);
        }

        if(encode_param->jpeg_func.pRoiConfig.bEnable == 1)
        {
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamRoi, &encode_param->jpeg_func.pRoiConfig);
        }

        if(encode_param->test_overlay_flag == 1)
        {
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetOverlay, &encode_param->jpeg_func.sOverlayInfo);
        }
    }
    else if(encode_param->encode_format == VENC_CODEC_H264)
    {
        result = initH264Func(encode_param);
        if(result)
        {
            loge("initH264Func error, return \n");
            return -1;
        }

        VideoEncSetParameter(pVideoEnc, VENC_IndexParamProductCase, &encode_param->is_ipc);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamIsNightCaseFlag, &encode_param->is_night);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSensorType, &encode_param->sensor_type);

        unsigned int vbv_size = MAX((2*1024*1024), encode_param->vbv_size);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264VideoTiming, &encode_param->h264_func.mTiming);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetVbvSize, &vbv_size);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264Param, &encode_param->h264_func.h264Param);
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264FixQP, &h264_func.fixQP);
        if(encode_param->test_overlay_flag == 1)
        {
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetOverlay, &encode_param->h264_func.sOverlayInfo);
        }

        VideoEncSetParameter(pVideoEnc, VENC_IndexParamProcSet, &encode_param->h264_func.sVeProcInfo);

#ifdef USE_VIDEO_SIGNAL
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264VideoSignal, &mVencVideoSignal);
#endif

#ifdef DETECT_MOTION
        MotionParam mMotionPara;
        mMotionPara.nMaxNumStaticFrame = 4;
        mMotionPara.nMotionDetectEnable = 1;
        mMotionPara.nMotionDetectRatio = 0;
        mMotionPara.nMV64x64Ratio = 0.01;
        mMotionPara.nMVXTh = 6;
        mMotionPara.nMVYTh = 6;
        mMotionPara.nStaticBitsRatio = 0.2;
        mMotionPara.nStaticDetectRatio = 2;
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamMotionDetectStatus, &mMotionPara);
#endif

        //int tmptmp = 60;
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamVirtualIFrame, &tmptmp);

#ifdef GET_MB_INFO
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamMBInfoOutput, &encode_param->h264_func.MBInfo);
#endif

    if (encode_param->rotate_value)
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamRotation, &encode_param->rotate_value);
    if (encode_param->hflip)
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamHorizonFlip, &encode_param->hflip);
    if (encode_param->wbyuv_info.b_wb_yuv)
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamWbYuv, &encode_param->wbyuv_info);
    if(encode_param->gdc_en == 1)
    {
        sInputPara mGdcParam;
        memset(&mGdcParam, 0, sizeof(sInputPara));
        initGdcFunc(&mGdcParam, encode_param);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamGdcConfig, &mGdcParam);
    }
    if (encode_param->mHwCrop.bEnCrop || encode_param->mHwCrop.bVirZoom) {//only support setting in init stage.
        initHwCropInfo(&encode_param->mHwCrop, pbaseConfig);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamHwCropConfig, &encode_param->mHwCrop);
    }

#if 0
        unsigned char value = 1;
        //set the specify func
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264SVCSkip, &h264_func.SVCSkip);
        value = 0;
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamIfilter, &value);
        value = 0; //degree
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamRotation, &value);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264FixQP, &h264_func.fixQP);
        VideoEncSetParameter(pVideoEnc,
            VENC_IndexParamH264CyclicIntraRefresh, &h264_func.sIntraRefresh);
        value = 720/4;
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSliceHeight, &value);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamROIConfig, &h264_func.sRoiConfig[0]);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamROIConfig, &h264_func.sRoiConfig[1]);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamROIConfig, &h264_func.sRoiConfig[2]);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamROIConfig, &h264_func.sRoiConfig[3]);
        value = 0;
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetPSkip, &value);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264AspectRatio, &h264_func.sAspectRatio);
        value = 0;
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamFastEnc, &value);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264VideoSignal, &h264_func.sVideoSignal);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSuperFrameConfig, &h264_func.sSuperFrameCfg);
#endif
    }
    else if(encode_param->encode_format == VENC_CODEC_H265)
    {
        result = initH265Func(encode_param);
        if(result)
        {
            loge("initH265Func error, return \n");
            return -1;
        }

        VideoEncSetParameter(pVideoEnc, VENC_IndexParamProductCase, &encode_param->is_ipc);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamIsNightCaseFlag, &encode_param->is_night);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSensorType, &encode_param->sensor_type);

        unsigned int vbv_size = MAX((2*1024*1024), encode_param->vbv_size);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetVbvSize, &vbv_size);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamH265Param, &encode_param->h265_func.h265Param);


        unsigned int value = 1;
        if(encode_param->test_overlay_flag == 1)
        {
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamSetOverlay, &encode_param->h265_func.sOverlayInfo);
        }
        //VideoEncSetParameter(pVideoEnc,
        //VENC_IndexParamAlterFrame, &h265_func.sAlterFrameRateInfo);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamChannelNum, &value);
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamProcSet, &encode_param->h265_func.sVeProcInfo);
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamVirtualIFrame, &encode_param->frame_rate);
        //value = 0;
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamPFrameIntraEn, &value);
        //value = 1;
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamEncodeTimeEn, &value);
        //VideoEncSetParameter(pVideoEnc,
        //VENC_IndexParamH265ToalFramesNum,  &h265_func.h265_rc_frame_total);
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamH265Gop, &h265_func.h265Gop);

        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamROIConfig, &h265_func.sRoiConfig[0]);
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamH264FixQP, &h265_func.fixQP);
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamH265HVS, &h265_func.h265Hvs);
        //VideoEncSetParameter(pVideoEnc, VENC_IndexParamH265TendRatioCoef, &h265_func.h265Trc);
#ifdef GET_MB_INFO
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamMBInfoOutput, &encode_param->h265_func.MBInfo);
#endif

#ifdef USE_VIDEO_SIGNAL
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamVUIVideoSignal, &mVencVideoSignal);
#endif

    }

    return 0;
}

void setMbMode(VideoEncoder *pVideoEnc, encode_param_t *encode_param)
{
    if(encode_param->encode_format == VENC_CODEC_H264 && encode_param->h264_func.h264MBMode.mode_ctrl_en)
    {
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamMBModeCtrl, &encode_param->h264_func.h264MBMode);
    }
    else if(encode_param->encode_format == VENC_CODEC_H265 && encode_param->h265_func.h265MBMode.mode_ctrl_en)
    {
        VideoEncSetParameter(pVideoEnc, VENC_IndexParamMBModeCtrl, &encode_param->h265_func.h265MBMode);
    }
    else
        return;
}

void getMbMinfo(encode_param_t *encode_param)
{
    VencMBInfo *pMBInfo;

    if(encode_param->encode_format == VENC_CODEC_H264 && encode_param->h264_func.h264MBMode.mode_ctrl_en)
    {
        pMBInfo = &encode_param->h264_func.MBInfo;
    }
    else if(encode_param->encode_format == VENC_CODEC_H265 && encode_param->h265_func.h265MBMode.mode_ctrl_en)
    {
        pMBInfo = &encode_param->h265_func.MBInfo;
    }
    else
        return;


    unsigned int i;
    for(i = 0; i < pMBInfo->num_mb; i++)
    {
        logv("No.%d MB: mad=%d, qp=%d, sse=%d, psnr=%f\n",i,pMBInfo->p_para[i].mb_mad,
        pMBInfo->p_para[i].mb_qp, pMBInfo->p_para[i].mb_sse, pMBInfo->p_para[i].mb_psnr);
    }
}

void releaseMb(encode_param_t *encode_param)
{
    VencMBInfo *pMBInfo;
    VencMBModeCtrl *pMBMode;
    if(encode_param->encode_format == VENC_CODEC_H264 && encode_param->h264_func.h264MBMode.mode_ctrl_en)
    {
        pMBInfo = &encode_param->h264_func.MBInfo;
        pMBMode = &encode_param->h264_func.h264MBMode;
    }
    else if(encode_param->encode_format == VENC_CODEC_H265 && encode_param->h265_func.h265MBMode.mode_ctrl_en)
    {
        pMBInfo = &encode_param->h264_func.MBInfo;
        pMBMode = &encode_param->h265_func.h265MBMode;
    }
    else
        return;

    if(pMBInfo->p_para)
        free(pMBInfo->p_para);
    if(pMBMode->p_info)
        free(pMBMode->p_info);
}

/* unit test: encpp unit begain */
int AWIspUintTest(encode_param_t *pEncodeParam)
{
    int ret = 0;
    struct ScMemOpsS *memOps;
    VideoEncoderIsp *isp;

    VencIspFunction mIspFunction;
    VencIspBufferInfo mInBuffer;
    VencIspBufferInfo mOutBuffer;
    unsigned int nInBufferSize;
    unsigned int nOutBufferSize;
    FILE *inFile = NULL;
    FILE *outFile = NULL;
    unsigned int readSize;

    sInputPara mGdcParam;
    VencRect mCropInfo;

    memset(&mGdcParam, 0, sizeof(sInputPara));
    memset(&mIspFunction, 0, sizeof(VencIspFunction));

    /* init->memory */
    memOps = MemAdapterGetOpsS();
    if (!memOps)
    {
        loge("MemAdapterGetOpsS failed");
        ret = -1;
        goto exit;
    }
    CdcMemOpen(memOps);

    /* init->isp */
    isp = VideoEncIspCreate();          /* ISP api->create */
    if (!isp)
    {
        loge("VideoEncIspCreate failed");
        ret = -1;
        goto exit;
    }

    /* proc pre->alloc buf to save YUV */
    mInBuffer.colorFormat = pEncodeParam->pixel_format;
    mInBuffer.nWidth = ALIGN_XXB(16, pEncodeParam->src_width);
    mInBuffer.nHeight = ALIGN_XXB(16, pEncodeParam->src_height);
    nInBufferSize = mInBuffer.nWidth * mInBuffer.nHeight * 3 / 2;
    mInBuffer.pAddrVirY = CdcMemPalloc(memOps, nInBufferSize, NULL, NULL);
    if(!mInBuffer.pAddrVirY)
    {
        loge("palloc failed, size = %u", nInBufferSize);
        ret = -1;
        goto exit;
    }
    mInBuffer.pAddrVirC = mInBuffer.pAddrVirY + mInBuffer.nWidth * mInBuffer.nHeight;
    mInBuffer.pAddrPhyY = CdcMemGetPhysicAddress(memOps, mInBuffer.pAddrVirY);
    mInBuffer.pAddrPhyC0 = mInBuffer.pAddrPhyY + mInBuffer.nWidth * mInBuffer.nHeight;
    mInBuffer.pAddrPhyC1 = mInBuffer.pAddrPhyC0 + mInBuffer.nWidth * mInBuffer.nHeight / 4;
    logd("inbuffer:width=%d, height=%d, Y=%p, C0=%p, C1=%p",
         mInBuffer.nWidth, mInBuffer.nHeight,
         mInBuffer.pAddrPhyY, mInBuffer.pAddrPhyC0, mInBuffer.pAddrPhyC1);

    mOutBuffer.colorFormat = pEncodeParam->pixel_format;
    mOutBuffer.nWidth = ALIGN_XXB(16, pEncodeParam->dst_width);
    mOutBuffer.nHeight = ALIGN_XXB(16, pEncodeParam->dst_height);
    nOutBufferSize = mOutBuffer.nWidth * mOutBuffer.nHeight * 3 / 2;
    mOutBuffer.pAddrVirY = CdcMemPalloc(memOps, nOutBufferSize, NULL, NULL);
    if(!mOutBuffer.pAddrVirY)
    {
        loge("palloc failed, size = %u", nOutBufferSize);
        ret = -1;
        goto exit;
    }
    mOutBuffer.pAddrVirC = mOutBuffer.pAddrVirY + mOutBuffer.nWidth * mOutBuffer.nHeight;
    mOutBuffer.pAddrPhyY = CdcMemGetPhysicAddress(memOps, mOutBuffer.pAddrVirY);
    mOutBuffer.pAddrPhyC0 = mOutBuffer.pAddrPhyY + mOutBuffer.nWidth * mOutBuffer.nHeight;
    mOutBuffer.pAddrPhyC1 = mOutBuffer.pAddrPhyC0 + mOutBuffer.nWidth * mOutBuffer.nHeight / 4;
    logd("outbuffer:width=%d, height=%d, Y=%p, C0=%p, C1=%p",
         mOutBuffer.nWidth, mOutBuffer.nHeight,
         mOutBuffer.pAddrPhyY, mOutBuffer.pAddrPhyC0, mOutBuffer.pAddrPhyC1);

    /* proc do-while->read input YUV to inbuf */
    inFile = fopen(pEncodeParam->intput_file, "r");
    if(!inFile)
    {
        loge("open inFile fail %s", pEncodeParam->intput_file);
        ret = -1;
        goto exit;
    }
    outFile = fopen(pEncodeParam->output_file, "wb");
    if(!outFile)
    {
        loge("open outFile fail %s", pEncodeParam->output_file);
        ret = -1;
        goto exit;
    }
    fseek(inFile, 0L, SEEK_SET);
    readSize = fread(mInBuffer.pAddrVirY, 1, nInBufferSize, inFile);
    logd("fread data: %u, %u", readSize, nInBufferSize);
    if(readSize != nInBufferSize)
    {
        loge("in file size small");
        ret = -1;
        goto exit;
    }
    CdcMemFlushCache(memOps, mInBuffer.pAddrVirY, nInBufferSize);

    /* proc do-while->start isp */
    if (pEncodeParam->gdc_en)
    {
        initGdcFunc(&mGdcParam, pEncodeParam);
        mIspFunction.bGdcFlag = 1;
        mIspFunction.pGdcInfo = &mGdcParam;
        mIspFunction.bGdcInfoChange = 1;
    }
    if (pEncodeParam->mHwCrop.bEnCrop)
    {
        mCropInfo.nLeft = ALIGN_XXB(16, 240);
        mCropInfo.nTop = ALIGN_XXB(16, 240);
        mCropInfo.nWidth = ALIGN_XXB(16, 640);
        mCropInfo.nHeight = ALIGN_XXB(16, 480);
        mIspFunction.bCropFlag = 1;
        mIspFunction.pCropInfo = &mCropInfo;
    }
    VideoEncIspFunction(isp, &mInBuffer, &mOutBuffer, &mIspFunction);

    /* proc do-while->save output YUV to outfile */
    CdcMemFlushCache(memOps, mOutBuffer.pAddrVirY, nOutBufferSize);
    fwrite(mOutBuffer.pAddrVirY, 1, nOutBufferSize, outFile);

exit:
    /* exit */
    if(inFile)
        fclose(inFile);
    if(outFile)
        fclose(outFile);
    if (memOps)
    {
        if(mInBuffer.pAddrVirY)
            CdcMemPfree(memOps, mInBuffer.pAddrVirY, NULL, NULL);
        if(mOutBuffer.pAddrVirY)
            CdcMemPfree(memOps, mOutBuffer.pAddrVirY, NULL, NULL);
        CdcMemClose(memOps);
    }
    if (isp)
    {
        VideoEncIspDestroy(isp);        /* ISP api->destroy */
    }
    return ret;
}
/* unit test: encpp unit end */

/* unit test: encpp crop begain */
int AWIspCropTest(encode_param_t *pEncodeParam)
{
    int ret = 0;
    aw_crop_data_t crop;
    VencIspBufferInfo mInBuffer;
    VencIspBufferInfo mOutBuffer;
    VencRect sCropInfo;
    int isAlign = 1;
    unsigned int nInBufferSize;
    unsigned int nOutBufferSize;
    FILE *inFile = NULL;
    FILE *outFile = NULL;
    unsigned int readSize;

    logd("start");

    memset(&crop, 0, sizeof(aw_crop_data_t));
    memset(&mInBuffer, 0, sizeof(VencIspBufferInfo));
    memset(&mOutBuffer, 0, sizeof(VencIspBufferInfo));
    memset(&sCropInfo, 0, sizeof(VencRect));

    if (AWCropInit(&crop))
    {
        loge("AWCropInit failed");
        return -1;
    }

    inFile = fopen(pEncodeParam->intput_file, "r");
    if(inFile == NULL)
    {
        loge("open inFile fail %s", pEncodeParam->intput_file);
        ret = -1;
        goto exit;
    }
    outFile = fopen(pEncodeParam->output_file, "wb");
    if(outFile == NULL)
    {
        loge("open outFile fail %s", pEncodeParam->output_file);
        ret = -1;
        goto exit;
    }

    mInBuffer.colorFormat = pEncodeParam->pixel_format;
    mInBuffer.nWidth = ALIGN_XXB(16, pEncodeParam->src_width);
    mInBuffer.nHeight = ALIGN_XXB(16, pEncodeParam->src_height);
    mOutBuffer.nWidth = ALIGN_XXB(16, pEncodeParam->dst_width);
    mOutBuffer.nHeight = ALIGN_XXB(16, pEncodeParam->dst_height);

    nInBufferSize = mInBuffer.nWidth * mInBuffer.nHeight * 3 / 2;
    mInBuffer.pAddrVirY = CdcMemPalloc(crop.pCropMemOps, nInBufferSize, NULL, NULL);
    if(!mInBuffer.pAddrVirY)
    {
        loge("palloc failed, size = %d", nInBufferSize);
        ret = -1;
        goto exit;
    }
    mInBuffer.pAddrVirC = mInBuffer.pAddrVirY + mInBuffer.nWidth * mInBuffer.nHeight;
    mInBuffer.pAddrPhyY = CdcMemGetPhysicAddress(crop.pCropMemOps, mInBuffer.pAddrVirY);
    mInBuffer.pAddrPhyC0 = mInBuffer.pAddrPhyY + mInBuffer.nWidth * mInBuffer.nHeight;
    mInBuffer.pAddrPhyC1 = mInBuffer.pAddrPhyC0 + mInBuffer.nWidth * mInBuffer.nHeight / 4;
    logd("inbuffer:width=%d, height=%d, Y=%p, C0=%p, C1=%p",
         mInBuffer.nWidth, mInBuffer.nHeight,
         mInBuffer.pAddrPhyY, mInBuffer.pAddrPhyC0, mInBuffer.pAddrPhyC1);

    nOutBufferSize = mOutBuffer.nWidth * mOutBuffer.nHeight * 3 / 2;
    mOutBuffer.pAddrVirY = CdcMemPalloc(crop.pCropMemOps, nOutBufferSize, NULL, NULL);
    if(!mOutBuffer.pAddrVirY)
    {
        loge("palloc failed, size = %d",nOutBufferSize);
        ret = -1;
        goto exit;
    }
    mOutBuffer.pAddrVirC = mOutBuffer.pAddrVirY + mOutBuffer.nWidth * mOutBuffer.nHeight;
    mOutBuffer.pAddrPhyY = CdcMemGetPhysicAddress(crop.pCropMemOps, mOutBuffer.pAddrVirY);
    mOutBuffer.pAddrPhyC0 = mOutBuffer.pAddrPhyY + mOutBuffer.nWidth * mOutBuffer.nHeight;
    mOutBuffer.pAddrPhyC1 = mOutBuffer.pAddrPhyC0 + mOutBuffer.nWidth * mOutBuffer.nHeight / 4;
    logd("outbuffer:width=%d, height=%d, Y=%p, C0=%p, C1=%p",
         mOutBuffer.nWidth, mOutBuffer.nHeight,
         mOutBuffer.pAddrPhyY, mOutBuffer.pAddrPhyC0, mOutBuffer.pAddrPhyC1);

    /* read input data */
    readSize = fread(mInBuffer.pAddrVirY, 1, nInBufferSize, inFile);
    logd("fread data: %d, %d", readSize, nInBufferSize);
    if(readSize != nInBufferSize)
    {
        fseek(inFile, 0L, SEEK_SET);
        readSize = fread(mInBuffer.pAddrVirY, 1, nInBufferSize, inFile);
    }
    CdcMemFlushCache(crop.pCropMemOps, mInBuffer.pAddrVirY, nInBufferSize);

    /* TODO: get from argv */
    sCropInfo.nLeft = ALIGN_XXB(16, 240);
    sCropInfo.nTop = ALIGN_XXB(16, 240);
    sCropInfo.nWidth = ALIGN_XXB(16, 640);
    sCropInfo.nHeight = ALIGN_XXB(16, 480);
    AWCropYuv(&crop, &mInBuffer, &sCropInfo, &mOutBuffer, isAlign);

    /* save data */
    fwrite(mOutBuffer.pAddrVirY, 1, nOutBufferSize, outFile);

exit:
    if(inFile)
        fclose(inFile);
    if(outFile)
        fclose(outFile);
    if (mInBuffer.pAddrVirY)
        CdcMemPfree(crop.pCropMemOps, mInBuffer.pAddrVirY, NULL, NULL);
    if (mOutBuffer.pAddrVirY)
        CdcMemPfree(crop.pCropMemOps, mOutBuffer.pAddrVirY, NULL, NULL);
    AWCropExit(&crop);
    logd("end");
    return ret;
}
/* unit test: encpp crop end */

/* unit test: enc jpec begain */
int AWJpecEncTest(encode_param_t *pEncodeParam)
{
    int ret = 0;
    JpegEncInfo sjpegInfo;
    EXIFInfo exifInfo;
    unsigned int nSizeY, nInSizeY;
    unsigned int nSizeC, nInSizeC;
    FILE *inFile = NULL;
    FILE *outFile = NULL;
    unsigned int readSize;
    char *jpegBuf = NULL;
    unsigned int jpegBufSize;

    memset(&sjpegInfo, 0, sizeof(JpegEncInfo));
    memset(&exifInfo, 0, sizeof(EXIFInfo));

    inFile = fopen(pEncodeParam->intput_file, "r");
    if(inFile == NULL)
    {
        loge("open inFile fail %s", pEncodeParam->intput_file);
        ret = -1;
        goto exit;
    }
    outFile = fopen(pEncodeParam->output_file, "wb");
    if(outFile == NULL)
    {
        loge("open outFile fail %s", pEncodeParam->output_file);
        ret = -1;
        goto exit;
    }

    sjpegInfo.sBaseInfo.eInputFormat = pEncodeParam->pixel_format;
    sjpegInfo.sBaseInfo.nStride = ALIGN_XXB(16, pEncodeParam->src_width);
    sjpegInfo.sBaseInfo.nInputWidth = ALIGN_XXB(16, pEncodeParam->src_width);
    sjpegInfo.sBaseInfo.nInputHeight = ALIGN_XXB(16, pEncodeParam->src_height);
    sjpegInfo.sBaseInfo.nDstWidth = ALIGN_XXB(16, pEncodeParam->dst_width);
    sjpegInfo.sBaseInfo.nDstHeight = ALIGN_XXB(16, pEncodeParam->dst_height);
    if (sjpegInfo.sBaseInfo.nDstWidth != sjpegInfo.sBaseInfo.nInputWidth
     || sjpegInfo.sBaseInfo.nDstHeight != sjpegInfo.sBaseInfo.nInputHeight)
    {
        loge("src size not equal dst size");
        ret = -1;
        goto exit;
    }
    else
    {
        sjpegInfo.bEnableCorp = 0;
    }
    sjpegInfo.quality = 100;

    nInSizeY = pEncodeParam->src_width * pEncodeParam->src_height;
    nInSizeC = nInSizeY >> 1;
    nSizeY = sjpegInfo.sBaseInfo.nInputWidth * sjpegInfo.sBaseInfo.nInputHeight;
    nSizeC = nSizeY >> 1;
    sjpegInfo.pAddrVirY = calloc(1, nSizeY + nSizeC);
    if (!sjpegInfo.pAddrVirY)
    {
        loge("no memory");
        ret = -1;
        goto exit;
    }
    sjpegInfo.pAddrVirC = sjpegInfo.pAddrVirY + nSizeY;
    sjpegInfo.pAddrPhyY = NULL;
    sjpegInfo.pAddrPhyC = NULL;
    sjpegInfo.bNoUseAddrPhy = 1;
    sjpegInfo.nShareBufFd = 0;

    exifInfo.ThumbWidth = 640;
    exifInfo.ThumbHeight = 480;
    strcpy((char*)exifInfo.CameraMake, "allwinner make test");
    strcpy((char*)exifInfo.CameraModel, "allwinner model test");
    strcpy((char*)exifInfo.DateTime, "2014:02:21 10:54:05");
    strcpy((char*)exifInfo.gpsProcessingMethod, "allwinner gps");
    exifInfo.Orientation = 0;
    exifInfo.ExposureTime.num = 2;
    exifInfo.ExposureTime.den = 1000;
    exifInfo.FNumber.num = 20;
    exifInfo.FNumber.den = 10;
    exifInfo.ISOSpeed = 50;
    exifInfo.ExposureBiasValue.num= -4;
    exifInfo.ExposureBiasValue.den= 1;
    exifInfo.MeteringMode = 1;
    exifInfo.FlashUsed = 0;
    exifInfo.FocalLength.num = 1400;
    exifInfo.FocalLength.den = 100;
    exifInfo.DigitalZoomRatio.num = 4;
    exifInfo.DigitalZoomRatio.den = 1;
    exifInfo.WhiteBalance = 1;
    exifInfo.ExposureMode = 1;
    exifInfo.enableGpsInfo = 1;
    exifInfo.gps_latitude = 23.2368;
    exifInfo.gps_longitude = 24.3244;
    exifInfo.gps_altitude = 1234.5;
    exifInfo.gps_timestamp = (long)time(NULL);
    strcpy((char*)exifInfo.CameraSerialNum,  "123456789");
    strcpy((char*)exifInfo.ImageName,  "exif-name-test");
    strcpy((char*)exifInfo.ImageDescription,  "exif-descriptor-test");

    jpegBuf = calloc(1, nInSizeY + nInSizeC);
    if (!jpegBuf)
    {
        loge("no memory");
        ret = -1;
        goto exit;
    }

    readSize = fread(sjpegInfo.pAddrVirY, 1, nInSizeY, inFile);
    if (readSize < nInSizeY)
    {
        loge("input file size invalid");
        ret = -1;
        goto exit;
    }
    logd("fread Y data: %d, %d", readSize, nSizeY);
    readSize = fread(sjpegInfo.pAddrVirC, 1, nInSizeC, inFile);
    if (readSize < nInSizeC)
    {
        loge("input file size invalid");
        ret = -1;
        goto exit;
    }
    logd("fread C data: %d, %d", readSize, nSizeC);

    if (AWJpecEnc(&sjpegInfo, &exifInfo, (void *)jpegBuf, &jpegBufSize) < 0)
    {
        loge("AWJpecEnc failed");
        ret = -1;
        goto exit;
    }

    /* save data */
    fwrite(jpegBuf, 1, jpegBufSize, outFile);

exit:
    if(inFile)
        fclose(inFile);
    if(outFile)
        fclose(outFile);
    if (sjpegInfo.pAddrVirY)
        free(sjpegInfo.pAddrVirY);
    if (jpegBuf)
        free(jpegBuf);
    logd("end");
    return ret;
}
/* unit test: enc jpec end */

void* ChannelThread(void* param)
{
    encoder_Context* pEncContext = (encoder_Context*)param;

    VencBaseConfig baseConfig;
    VencAllocateBufferParam bufferParam;
    VideoEncoder* pVideoEnc = NULL;
    VencInputBuffer inputBuffer;
    VencOutputBuffer outputBuffer;
    VencHeaderData sps_pps_data;
    unsigned char *uv_tmp_buffer = NULL;
    unsigned int afbc_header_size;

    int result = 0;
    int i = 0;
    long long pts = 0;
    unsigned char yu12_nv12_flag = 0;
    unsigned char yu12_nv21_flag = 0;
    char logcat_buf[1024];

    FILE *in_file = NULL;
    FILE *out_file = NULL;
    FILE *reference_file = NULL;
    FILE *log_file = NULL;
    char *input_path = NULL;
    char *output_path = NULL;
    char *reference_path = NULL;
    char *log_path = NULL;
    char *reference_buffer = NULL;
    char *log_buffer = logcat_buf;
    int log_len = 0;
    int value;

    unsigned int m = 0;
    unsigned int cycle_num = 1;
    long long timeMin = 0;
    long long timeMax = 0;
    long long time1=0;
    long long time2=0;
    long long time3=0;
    long long time_start=0;
    long long time_end=0;
    long long time_begin=0;

    int bHadStartTimeFlag = 0;
    long long nFirstEncodePicTime = 0;
    long long curSysTime  = 0;

    int64_t nCurPts = 0;
    int64_t nDuration = 0;

    VencCopyROIConfig pRoiConfig;
    memset(&pRoiConfig, 0, sizeof(VencCopyROIConfig));

    double pre_psnr = 0;
    AvTimer* pAvTimer = AvTimerCreate();

    time_begin = GetNowUs()/1000/1000;
    printf("***************************************************************\n");
    printf("*******test begin time[%llds] *******\n", time_begin);
    printf("***************************************************************\n");
    printf("\n");
    for(m=0; m<cycle_num; m++)
    {
        time_start = GetNowUs()/1000/1000;
        printf("*************[%u] cycle demo start time[%llds]**************\n", m,time_start);
        VencMBSumInfo_V2 sMbSumInfo;
        memset(&sMbSumInfo, 0, sizeof(VencMBSumInfo_V2));
        unsigned long long sum_sse = 0;
        unsigned long long min_sse = 0;
        unsigned long long max_sse = 0;
        unsigned long long avr_sse = 0;
        unsigned int       min_sse_frame = 0;
        unsigned int       max_sse_frame = 0;
        unsigned long long avr_sse_period = 0;

        /******** begin set the default encode param ********/
        encode_param_t    encode_param;
        memset(&encode_param, 0, sizeof(encode_param));
        encode_param.src_width = 1280;
        encode_param.src_height = 736;
        encode_param.dst_width = 1280;
        encode_param.dst_height = 736;
        encode_param.frame_rate = 30;
        encode_param.maxKeyFrame = 30;
        encode_param.encode_format = VENC_CODEC_H264;
        encode_param.encode_frame_num = 100;
        encode_param.test_cycle = 1;
        encode_param.nChannel = pEncContext->nChannel;
        strcpy((char*)encode_param.intput_file,        "/data/camera/720p-30zhen.yuv");
        strcpy((char*)encode_param.output_file,        "/data/camera/720p.264");
        strcpy((char*)encode_param.reference_file,
        "/mnt/bsp_ve_test/reference_data/reference.jpg");

        /******** end set the default encode param ********/

        encode_param.encoder_num = pEncContext->nEncoderChannalNum;
        /******** begin parse the config paramter ********/
        if(pEncContext->argc >= 2)
        {
            printf("******************************\n");
            for(i = 1; i < (int)pEncContext->argc; i += 2)
            {
                ParseArgument(&encode_param, pEncContext->argv[i], pEncContext->argv[i + 1]);
            }
            printf("******************************\n");
        }
        else
        {
            printf(" we need more arguments \n");
            PrintDemoUsage();
            return 0;
        }

        /* unit test */
        switch (encode_param.encode_format)
        {
        case 100:
            AWIspUintTest(&encode_param);
            return 0;
        case 101:
            AWJpecEncTest(&encode_param);
            return 0;
        case 102:
            AWIspCropTest(&encode_param);
            return 0;
        default:
            break;
        }

        if (encode_param.bit_rate == 0) {
            if(encode_param.dst_width == 3840)
                encode_param.bit_rate = 20*1024*1024;
            else if(encode_param.dst_width == 1920)
                encode_param.bit_rate = 10*1024*1024;
            else if(encode_param.dst_width ==1280)
                encode_param.bit_rate = 6*1024*1024;//6*1024*1024;
            else if(encode_param.dst_width == 640)
                encode_param.bit_rate = 2*1024*1024;
            else if(encode_param.dst_width == 288)
                encode_param.bit_rate = 1*1024*1024;
            else
                encode_param.bit_rate = 4*1024*1024;
        }
        /******** end parse the config paramter ********/

        nDuration = 1000/encode_param.frame_rate;

		#if 1
        logd("pEncContext->nChannel %d", pEncContext->nChannel);
        if (pEncContext->nChannel == 1) {
            encode_param.encode_format = VENC_CODEC_JPEG;
        }
		#endif
        /******** begin open input , output and reference file ********/
        input_path = encode_param.intput_file;
        output_path = encode_param.output_file;
        log_path = encode_param.log_file;
        cycle_num = encode_param.test_cycle;

        in_file = fopen(input_path, "r");
        if(in_file == NULL)
        {
            loge("open in_file fail\n");
            goto out;
        }
        if (encode_param.encode_format == VENC_CODEC_JPEG) {
            if (encode_param.encode_frame_num > 1)
                strcat(output_path, ".mjpeg");
            else
                strcat(output_path, ".jpeg");
        }
        out_file = fopen(output_path, "wb");
        if(out_file == NULL)
        {
            loge("open out_file fail\n");
            fclose(in_file);
            goto out;
        }

        log_file = fopen(log_path, "ab");
        if(log_file == NULL)
        {
            logd("open log_file fail\n");
        }

        if(encode_param.compare_flag)
        {
            reference_path = encode_param.reference_file;
            reference_file = fopen(reference_path, "r");
            if(reference_file == NULL)
            {
                loge("open reference_file fail\n");
                goto out;
            }

            reference_buffer = (char*)malloc(1*1024*1024);
            if(reference_buffer == NULL)
            {
                loge("malloc reference_buffer error\n");
                goto out;
            }
        }
        /******** end open input , output and reference file ********/

        /******** begin set baseConfig param********/
        memset(&baseConfig, 0 ,sizeof(VencBaseConfig));
        memset(&bufferParam, 0 ,sizeof(VencAllocateBufferParam));
        baseConfig.memops = MemAdapterGetOpsS();
        if (baseConfig.memops == NULL)
        {
            printf("MemAdapterGetOpsS failed\n");
            goto out;
        }
        CdcMemOpen(baseConfig.memops);
        baseConfig.nInputWidth= encode_param.src_width;
        baseConfig.nInputHeight = encode_param.src_height;
        baseConfig.nStride = encode_param.src_width;
        baseConfig.nDstWidth = encode_param.dst_width;
        baseConfig.nDstHeight = encode_param.dst_height;
        baseConfig.bEncH264Nalu = 0;
        baseConfig.nFrameNumInGroup = pEncContext->nEncoderChannalNum;
        baseConfig.bVcuAutoMode = encode_param.vcu_auto_mode;
        baseConfig.en_vcu = encode_param.en_vcu;

        logd("bVcuAutoMode = %d, nFrameNumInGroup = %d, nEncoderChannalNum = %d",
            baseConfig.bVcuAutoMode, baseConfig.nFrameNumInGroup, pEncContext->nEncoderChannalNum);
        /*
            * the format of yuv file is yuv420p, but the old ic only support the yuv420sp,
            * so use the func yu12_nv12() to config all the format.
            */
        baseConfig.eInputFormat = encode_param.pixel_format;
        baseConfig.extend_flag = encode_param.extend_flag;
		logd("baseConfig.eInputFormat = %d", baseConfig.eInputFormat);

        if(baseConfig.eInputFormat == VENC_PIXEL_YUV420P)
        {
            #ifdef YU12_NV12
                    baseConfig.eInputFormat = VENC_PIXEL_YUV420SP;
                    yu12_nv12_flag = 1;
            #endif

            #ifdef YU12_NV21
                baseConfig.eInputFormat = VENC_PIXEL_YVU420SP;
                yu12_nv21_flag = 1;
            #endif
        }
        //* ve require 16-align
        int nAlignW = ALIGN_16B(baseConfig.nInputWidth);
        int nAlignH = ALIGN_16B(baseConfig.nInputHeight);

        if(baseConfig.eInputFormat > VENC_PIXEL_YUV422_BEGIN
           && baseConfig.eInputFormat < VENC_PIXEL_YUV422_END)
        {
            bufferParam.nSizeY = nAlignW*nAlignH*2;
            bufferParam.nSizeC = 0;
        }
        else if (baseConfig.eInputFormat == VENC_PIXEL_ARGB
            || baseConfig.eInputFormat == VENC_PIXEL_RGBA
            || baseConfig.eInputFormat == VENC_PIXEL_ABGR
            || baseConfig.eInputFormat == VENC_PIXEL_BGRA)
        {
            bufferParam.nSizeY = nAlignW * nAlignH * 4;
            bufferParam.nSizeC = 0;
            logd("nSizeY=%u, nAlignW=%d, nAlignH=%d", bufferParam.nSizeY, nAlignW, nAlignH);
        }
        else
        {
            bufferParam.nSizeY = nAlignW*nAlignH;
            bufferParam.nSizeC = nAlignW*nAlignH/2;
        }

        bufferParam.nBufferNum = 1;

        if(encode_param.test_afbc == 1)
        {
        afbc_header_size = ((baseConfig.nInputWidth +127)>>7)*((baseConfig.nInputHeight+31)>>5)*96;
        logd("size_y:%x, size_c:%x, afbc_header:%x\n",
                                    bufferParam.nSizeY,
                                    bufferParam.nSizeC,
                                    afbc_header_size);
        bufferParam.nSizeY += afbc_header_size + bufferParam.nSizeC;
        bufferParam.nSizeC = 0;
        logd("afbc buffer size:%x\n", bufferParam.nSizeY);

        baseConfig.eInputFormat = VENC_PIXEL_AFBC_AW;
        }

        if(encode_param.test_lbc != 0)
        {
        int y_stride = 0;
        int yc_stride = 0;
        int bit_depth = 8;
        int com_ratio_even = 0;
        int com_ratio_odd = 0;
        int pic_width_32align = (baseConfig.nInputWidth + 31) & ~31;
        int pic_height_16align = (baseConfig.nInputHeight + 15) & ~15;

        if(encode_param.test_lbc == 2)
            baseConfig.bLbcLossyComEnFlag2x = 1;
        else if(encode_param.test_lbc == 3)
            baseConfig.bLbcLossyComEnFlag2_5x = 1;

        if(baseConfig.bLbcLossyComEnFlag2x == 1)
        {
            com_ratio_even = 600;
            com_ratio_odd = 450;
            y_stride = ((com_ratio_even * pic_width_32align * bit_depth / 1000 +511) & (~511)) >> 3;
            yc_stride = ((com_ratio_odd * pic_width_32align * bit_depth / 500 + 511) & (~511)) >> 3;
        }
        else if(baseConfig.bLbcLossyComEnFlag2_5x == 1)
        {
            com_ratio_even = 440;
            com_ratio_odd = 380;
            y_stride = ((com_ratio_even * pic_width_32align * bit_depth / 1000 +511) & (~511)) >> 3;
            yc_stride = ((com_ratio_odd * pic_width_32align * bit_depth / 500 + 511) & (~511)) >> 3;
        }
        else
        {
            y_stride = ((pic_width_32align * bit_depth + pic_width_32align / 16 * 2 + 511) & (~511)) >> 3;
            yc_stride = ((pic_width_32align * bit_depth * 2 + pic_width_32align / 16 * 4 + 511) & (~511)) >> 3;
        }


        int total_stream_len = (y_stride + yc_stride) * pic_height_16align / 2;

        logd("LBC in buf:com_ratio: %d, %d, w32alin = %d, h16alin = %d, \
            y_s = %d, yc_s = %d, total_len = %d,\n",
             com_ratio_even, com_ratio_odd,
             pic_width_32align, pic_height_16align,
             y_stride, yc_stride, total_stream_len);

        bufferParam.nSizeY = total_stream_len;
        bufferParam.nSizeC = 0;
        baseConfig.eInputFormat = VENC_PIXEL_LBC_AW;

        }
        /******** end set baseConfig param********/

        //create encoder
        logd("encode_param.encode_format:%d\n", encode_param.encode_format);
        pVideoEnc = VideoEncCreate(encode_param.encode_format);

        pEncContext->pVideoEnc = pVideoEnc;


        //set enc parameter
        result = setEncParam(pVideoEnc ,&encode_param, &baseConfig);
        if(result)
        {
            loge("setEncParam error, return");
            goto out;
        }
        VideoEncInit(pVideoEnc, &baseConfig);
        memcpy(&pEncContext->baseConfig, &baseConfig, sizeof(VencBaseConfig));
        if (encode_param.roi_wb)
        {
            init_Roi_config(&baseConfig, &pRoiConfig);
            VideoEncSetParameter(pVideoEnc, VENC_IndexParamRoi, &pRoiConfig);
        }

        if(encode_param.frequency > 0)
            VideoEncoderSetFreq(pVideoEnc, encode_param.frequency);

        if(encode_param.encode_format == VENC_CODEC_H264 || \
        encode_param.encode_format == VENC_CODEC_H265)
        {
            unsigned int head_num = 0;
            if(encode_param.encode_format == VENC_CODEC_H264)
            {
                VideoEncGetParameter(pVideoEnc, VENC_IndexParamH264SPSPPS, &sps_pps_data);
                unsigned char value = 1;
                //VideoEncGetParameter(pVideoEnc, VENC_IndexParamAllParams, &value);
            }
            else if(encode_param.encode_format == VENC_CODEC_H265)
            {
                VideoEncGetParameter(pVideoEnc, VENC_IndexParamH265Header, &sps_pps_data);
                unsigned char value = 1;
                //VideoEncGetParameter(pVideoEnc, VENC_IndexParamAllParams, &value);
            }

        #if SAVE_AWSP
            char mask[16] = "awspcialstream";
            logd(" make special stream save special data size: %d ", sps_pps_data.nLength);
            fwrite(mask, 14, sizeof(char), out_file);
            value = 0x115;
            fwrite(&value, 1, sizeof(int), out_file);
            value = 1280;
            fwrite(&value, 1, sizeof(int), out_file);
            value = 736;
            fwrite(&value , 1, sizeof(int), out_file);
            value = 0;
            fwrite(&value, 1, sizeof(int), out_file);
            fwrite(&sps_pps_data.nLength, 1, sizeof(int), out_file);
        #endif
            if (out_file)
                fwrite(sps_pps_data.pBuffer, 1, sps_pps_data.nLength, out_file);
            logd("sps_pps_data.nLength: %d", sps_pps_data.nLength);
            //for(head_num=0; head_num<sps_pps_data.nLength; head_num++)
                //logd("the sps_pps :%02x\n", *(sps_pps_data.pBuffer+head_num));

            if(encode_param.compare_flag)
            {
                result = fread(reference_buffer, 1, sps_pps_data.nLength, reference_file);
                if(result != (int)sps_pps_data.nLength)
                {
                    loge("read reference_file sps info error\n");
                    goto out;
                }

                for(i=0; i<(int)sps_pps_data.nLength; i++)
                {
                    if(sps_pps_data.pBuffer[i] != reference_buffer[i])
                    {
                        loge("the sps %d byte is not same, ref[%02x], cur[%02x]\n",
                                                            i,
                                                            reference_buffer[i],
                                                            sps_pps_data.pBuffer[i]);
                        goto out;
                    }
                }
            }
        }

        AllocInputBuffer(pVideoEnc, &bufferParam);

        if(yu12_nv12_flag || yu12_nv21_flag)
        {
            uv_tmp_buffer = (unsigned char*)malloc(baseConfig.nInputWidth
                                            * baseConfig.nInputHeight/2);
            if(uv_tmp_buffer == NULL)
            {
                loge("malloc uv_tmp_buffer fail\n");
                goto out;
            }
        }

#ifdef USE_SVC
        // used for throw frame test with SVC
        int TemporalLayer = -1;
        char p9bytes[9] = {0};
#endif

        unsigned int testNumber = 0;
        struct ScMemOpsS *_memops = baseConfig.memops;
        void *veOps = (void *)baseConfig.veOpsS;
        void *pVeopsSelf = baseConfig.pVeOpsSelf;
        CEDARC_UNUSE(_memops);
        CEDARC_UNUSE(veOps);
        CEDARC_UNUSE(pVeopsSelf);
        while(testNumber < encode_param.encode_frame_num)
        {
        #if TEST_FORCE_KEY_FRAME
            if (testNumber == 10 || testNumber == 40) {
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamForceKeyFrame, NULL);
            }
        #endif
            GetOneAllocInputBuffer(pVideoEnc, &inputBuffer);
            {
#if NO_READ_WRITE
                if(testNumber == 0)
#endif
                {
                    if(encode_param.test_afbc == 1
                       || encode_param.test_lbc != 0
                       || (baseConfig.eInputFormat > VENC_PIXEL_YUV422_BEGIN
                       && baseConfig.eInputFormat < VENC_PIXEL_YUV422_END))
                    {
                        unsigned int size1, size2;
                        size1 = fread(inputBuffer.pAddrVirY, 1, bufferParam.nSizeY, in_file);

                        if(size1!= bufferParam.nSizeY)
                        {
                            fseek(in_file, 0L, SEEK_SET);
                            size1 = fread(inputBuffer.pAddrVirY, 1, bufferParam.nSizeY, in_file);
                        }
                    }
                    else if (baseConfig.eInputFormat == VENC_PIXEL_ARGB
                        || baseConfig.eInputFormat == VENC_PIXEL_RGBA
                        || baseConfig.eInputFormat == VENC_PIXEL_ABGR
                        || baseConfig.eInputFormat == VENC_PIXEL_BGRA)
                    {
                        unsigned int size1;

                        size1 = fread(inputBuffer.pAddrVirY, 1, bufferParam.nSizeY, in_file);
                        if(size1 != bufferParam.nSizeY)
                        {
                            fseek(in_file, 0L, SEEK_SET);
                            size1 = fread(inputBuffer.pAddrVirY, 1, bufferParam.nSizeY, in_file);
                        }
                    }
                    else
                    {
                        unsigned int size1, size2, csize;
#if 0
                        if(encode_param.encode_format == VENC_CODEC_H264)
                        {
                            csize = baseConfig.nInputWidth * ALIGN_XXB(16, baseConfig.nInputHeight) / 4;
                        }
                        else
#endif
                        {
                            csize = baseConfig.nInputWidth * baseConfig.nInputHeight / 4;
                        }
                        long long read_time1 = GetNowUs();
                        size1 = fread(inputBuffer.pAddrVirY, 1,
                            baseConfig.nInputWidth*baseConfig.nInputHeight, in_file);
                        size2 = fread(inputBuffer.pAddrVirC, 1,
                            baseConfig.nInputWidth*baseConfig.nInputHeight/4, in_file);
                        size2 += fread(inputBuffer.pAddrVirC+csize, 1,
                            baseConfig.nInputWidth*baseConfig.nInputHeight/4, in_file);

                        if((size1!= baseConfig.nInputWidth*baseConfig.nInputHeight)
                         || (size2!= baseConfig.nInputWidth*baseConfig.nInputHeight/2))
                        {
                            fseek(in_file, 0L, SEEK_SET);
                            size1 = fread(inputBuffer.pAddrVirY, 1,
                                     baseConfig.nInputWidth*baseConfig.nInputHeight, in_file);
                            size2 = fread(inputBuffer.pAddrVirC, 1,
                                     baseConfig.nInputWidth*baseConfig.nInputHeight/2, in_file);
                        }

                        if(yu12_nv12_flag)
                        {
                            yu12_nv12(baseConfig.nInputWidth, baseConfig.nInputHeight,
                                 inputBuffer.pAddrVirC, uv_tmp_buffer, encode_param.encode_format);
                        }
                        else if(yu12_nv21_flag)
                        {
                           yu12_nv21(baseConfig.nInputWidth, baseConfig.nInputHeight,
                                 inputBuffer.pAddrVirC, uv_tmp_buffer, encode_param.encode_format);
                        }
                        long long read_time2 = GetNowUs();
                        logv("read one frame cost %lld us", read_time2 - read_time1);
                    }
                }
            }
        #if 0//aw1912 not support sw crop.
            inputBuffer.bEnableCorp = 0;
            inputBuffer.sCropInfo.nLeft =  240;
            inputBuffer.sCropInfo.nTop  =  240;
            inputBuffer.sCropInfo.nWidth  =  240;
            inputBuffer.sCropInfo.nHeight =  240;
        #endif
            FlushCacheAllocInputBuffer(pVideoEnc, &inputBuffer);
            pts += 1*1000/encode_param.frame_rate;
            inputBuffer.nPts = pts;
            inputBuffer.envLV = 250;
            AddOneInputBuffer(pVideoEnc, &inputBuffer);

#ifdef SET_MB_INFO
            setMbMode(pVideoEnc, &encode_param);
#endif

#ifdef SET_SMART
            if(testNumber == 0)
            {
                if(encode_param.encode_format == VENC_CODEC_H264)
                {
                    VideoEncSetParameter(pVideoEnc, VENC_IndexParamSmartFuntion,
                                                            &h264_func.sH264Smart);
                }
                else if(encode_param.encode_format == VENC_CODEC_H265)
                {
                    VideoEncSetParameter(pVideoEnc, VENC_IndexParamSmartFuntion,
                                                            &h265_func.h265Smart);
                }
            }
#endif
            if (encode_param.mHwCrop.bVirZoom) {
                encode_param.mHwCrop.ori_out_width += 16;
                encode_param.mHwCrop.ori_out_height += 16;
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamHwCropConfig, &encode_param.mHwCrop);
            }
//#ifdef VBR
#if 0
            unsigned int bitRate = 50*1024*1024;
            if(testNumber == 0)
            {
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamBitrate, &bitRate);
            }
            if(testNumber == 90)
            {
                bitRate = 80*1024*1024;
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamBitrate, &bitRate);
            }
            else if(testNumber == 180)
            {
                bitRate = 50*1024*1024;
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamBitrate, &bitRate);
            }
            else if(testNumber == 250)
            {
                bitRate = 80*1024*1024;
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamBitrate, &bitRate);
            }
            else if(testNumber == 1500)
            {
                bitRate = 50*1024*1024;
                VideoEncSetParameter(pVideoEnc, VENC_IndexParamBitrate, &bitRate);
            }
#endif


            time1 = GetNowUs();
            result = VideoEncodeOneFrame(pVideoEnc);
            if(result < 0)
            {
                logd("encoder error, goto out");
                goto out;
            }
            time2 = GetNowUs();
            long long diff  = time2-time1;
            if(timeMin == 0 || timeMin > diff)
                timeMin = diff;
            if(timeMax == 0 || timeMax < diff)
                timeMax = diff;
            time3 += diff;
            logv("[%d]encode frame %d use time is %lldus..\n",
                    pEncContext->nChannel, testNumber,(time2-time1));
            logv("\n");
            logv("\n");

            #if ENABLE_GET_MV_INFO_DATA
            if(testNumber == 10)
            {
                if(encode_param.encode_format == VENC_CODEC_H264)
                {
                    get_mv_info_data_h264(pEncContext);
                }
                else if(encode_param.encode_format == VENC_CODEC_H265)
                {
                    get_mv_info_data_h265(pEncContext);
                }
            }
            #endif

            #if ENABLE_GET_BIN_IMAGE_DATA
            if(testNumber == 15)
                get_bin_image_data(pEncContext);
            #endif


#ifdef GET_MB_INFO
            getMbMinfo(&encode_param);

            if(encode_param.encode_format == VENC_CODEC_H264)
            {
                VideoEncGetParameter(pVideoEnc, VENC_IndexParamMBSumInfoOutput_V2, &sMbSumInfo);
            }
            else if(encode_param.encode_format == VENC_CODEC_H265)
            {
                VideoEncGetParameter(pVideoEnc, VENC_IndexParamMBSumInfoOutput_V2, &sMbSumInfo);
            }
            logv("mbInfo: mad = %d, sse = %lld, qp = %d, mbNum = %d",sMbSumInfo.sum_mad,sMbSumInfo.sum_sse,
                sMbSumInfo.sum_qp,h264_func.MBInfo.num_mb);

            unsigned pic_size = encode_param.dst_width * encode_param.dst_height;
            double cur_psnr = 10.0 * log10(255.0 * 255.0 * 1024 / (1.0 * sMbSumInfo.sum_sse / pic_size));




            avr_sse_period += sMbSumInfo.sum_sse;
            avr_sse += sMbSumInfo.sum_sse;
            sum_sse = avr_sse;

            if(testNumber%60 == 0)
            {
                avr_sse_period /= 60;
                double period_psnr = 10.0 * log10(255.0 * 255.0 * 1024 / (1.0 * avr_sse_period / pic_size));
                logd("frame num = %d, psnr = %0.2f , avr = %0.2f, diff = %0.2f, I frame",
                     testNumber,cur_psnr,
                     period_psnr, cur_psnr - period_psnr);
            }
            //else
            logv("frame num = %d, psnr = %0.2f, diff = %0.2f, sum_mad = %d",testNumber,cur_psnr,
            cur_psnr - pre_psnr, sMbSumInfo.sum_mad);

            pre_psnr = cur_psnr;

            if(testNumber == 0)
            {
                min_sse = sMbSumInfo.sum_sse;
                max_sse = sMbSumInfo.sum_sse;
            }
            else
            {
                if(sMbSumInfo.sum_sse < min_sse)
                {
                    min_sse = sMbSumInfo.sum_sse;
                    min_sse_frame = testNumber;
                }
                else if(sMbSumInfo.sum_sse > max_sse)
                {
                    max_sse = sMbSumInfo.sum_sse;
                    max_sse_frame = testNumber;
                }
            }
            if(testNumber == (encode_param.encode_frame_num - 1))
            {
                double min_psnr, max_psnr, avr_psnr;
                unsigned pic_size = encode_param.dst_width * encode_param.dst_height;

                avr_sse /= encode_param.encode_frame_num;
                max_psnr = 10.0 * log10(255.0 * 255.0 * 1024 / (1.0 * min_sse / pic_size));
                min_psnr = 10.0 * log10(255.0 * 255.0 * 1024 / (1.0 * max_sse / pic_size));
                avr_psnr = 10.0 * log10(255.0 * 255.0 * 1024 / (1.0 * avr_sse / pic_size));
                logd("frame[%d] get min_psnr:%f, frame[%d] get max_psnr:%f, average_psnr:%f\n",
                                                                    max_sse_frame,
                                                                    min_psnr,
                                                                    min_sse_frame,
                                                                    max_psnr,
                                                                    avr_psnr);
            }
#endif

#if 0
            VencEncodeTimeS sEncTime;
            VideoEncGetParameter(pVideoEnc, VENC_IndexParamGetEncodeTime, &sEncTime);
            logd("frame:%d, enc_time:%d, max_enc_time:%d, max_enc_time_frame:%d, avr_enc_time:%d",
                                sEncTime.frame_num, sEncTime.curr_enc_time, sEncTime.max_enc_time,
                                sEncTime.max_enc_time_frame_num,sEncTime.avr_enc_time);
            logd("empty_time:%d, max_empty_time:%d, max_empty_time_frame:%d, avr_empty_time:%d\n",
                                sEncTime.curr_empty_time, sEncTime.max_empty_time,
                                sEncTime.max_empty_time_frame_num,sEncTime.avr_empty_time);
#endif

            AlreadyUsedInputBuffer(pVideoEnc,&inputBuffer);
            ReturnOneAllocInputBuffer(pVideoEnc, &inputBuffer);

            if(encode_param.limit_encode_speed == 1)
            {
                if(bHadStartTimeFlag == 0)
                {
                    bHadStartTimeFlag = 1;
                    pAvTimer->SetTime(pAvTimer, nCurPts);
                    pAvTimer->Start(pAvTimer);

                    nFirstEncodePicTime = GetNowUs();
                }
                else
                {
                    nCurPts += (nDuration*1000);
                    int64_t nCurTime = pAvTimer->GetTime(pAvTimer);

                    int64_t nTimeDiff = nCurPts - nCurTime;
                    int64_t nWaitTimeMs = 0;
                    if(nTimeDiff > 5*1000)
                    {
                        nWaitTimeMs = nTimeDiff/1000;
                        usleep(nWaitTimeMs*1000);
                    }
                    logv("** encoder: nCurPts = %ld, nWaitTimeMs = %ld",nCurPts, nWaitTimeMs);

                }

                if((testNumber+1)%30 == 0)
                {
                    curSysTime = GetNowUs();
                    long long curTotalTime = curSysTime - nFirstEncodePicTime;
                    logd("The 1st encoder:encodeFrameCout=%d,costTime=%.2f s,renderFps=%.2f",
                         (testNumber+1), (double)curTotalTime/1000/1000,
                         (double)(testNumber+1)*1000*1000/curTotalTime);
                }
            }

            result = GetOneBitstreamFrame(pVideoEnc, &outputBuffer);
			if(result == VENC_RESULT_BITSTREAM_IS_EMPTY)
			{
				logd("bitstream is empty ,continue");
				continue;
			}
#ifdef USE_SUPER_FRAME
            if((sSuperFrameCfg.eSuperFrameMode==VENC_SUPERFRAME_DISCARD) && (result==-1))
            {
                logd("VENC_SUPERFRAME_DISCARD: discard frame %d\n",testNumber);
                continue;
            }
#endif
            if(result == -1)
            {
                goto out;
            }

#ifdef USE_SVC
            // used for throw frame test with SVC
            memcpy(p9bytes, outputBuffer.pData0, 9);
            TemporalLayer = SeekPrefixNAL(p9bytes);

            switch(TemporalLayer)
            {

                case 3:
                case 2:
                case 1:
                    logv("just write the PrefixNAL\n");
                    fwrite(outputBuffer.pData0, 1, 9, out_file);
                    break;

                default:
                    logv("\nTemporalLayer=%d,  testNumber=%d\n", TemporalLayer, testNumber);
                    fwrite(outputBuffer.pData0, 1, outputBuffer.nSize0, out_file);
                    //fwrite(outputBuffer.pData0+9, 1, outputBuffer.nSize0-9, out_file);
                    if(outputBuffer.nSize1)
                    {
                        fwrite(outputBuffer.pData1, 1, outputBuffer.nSize1, out_file);
                    }
                    break;
            }
#else

#if NO_READ_WRITE

#else
        #if SAVE_AWSP
            char mask[6] = "awsp";
            logd(" make special stream save data %d,%d ",outputBuffer.nSize0 , outputBuffer.nSize1);
            fwrite(mask, 4, sizeof(char), out_file);
            value =0;
            fwrite(&value, 1, sizeof(int), out_file);
            value = outputBuffer.nSize0 + outputBuffer.nSize1;
            fwrite(&value, 1, sizeof(int), out_file);
           int64_t value = 0;
            fwrite(&value, 1, sizeof(int64_t), out_file);
        #endif

            fwrite(outputBuffer.pData0, 1, outputBuffer.nSize0, out_file);

            if(outputBuffer.nSize1)
            {
                fwrite(outputBuffer.pData1, 1, outputBuffer.nSize1, out_file);
            }

            if (encode_param.wbyuv_info.b_wb_yuv && testNumber < 10) {
                VencThumbInfo WbYuvInfo;
                memset(&WbYuvInfo, 0, sizeof(WbYuvInfo));
                VideoEncGetParameter(pVideoEnc, VENC_IndexParamGetThumbYUV, &WbYuvInfo);
                if (WbYuvInfo.nThumbSize && WbYuvInfo.pThumbBuf) {
                    //logd("get one wb yuv %d", testNumber);
                    if (encode_param.wb_file == NULL) {
                        encode_param.wb_file = fopen("/mnt/mr536/wb_yuv.yuv", "wb");
                    }
                    if (encode_param.wb_file) {
                        fwrite(WbYuvInfo.pThumbBuf, WbYuvInfo.nThumbSize, 1, encode_param.wb_file);
                    } else {
                        logw("wb file is null");
                    }
                }
            }

           if(pRoiConfig.bEnable && testNumber < 3)
            {
                   int idx;
                   int nLen = 0;
                   for(idx=0; idx<pRoiConfig.num; idx++)
                   {
                        FILE *Roi_file;
                        char name[128];
                        sprintf(name, "/mnt/mr536/Roi_%dx%d_%d_%d.yuv", pRoiConfig.sRect[idx].nWidth,
                            pRoiConfig.sRect[idx].nHeight, testNumber, idx);
                        Roi_file = fopen(name, "wb");
                        if(Roi_file == NULL)
                        {
                             loge("open out_file fail\n");
                             goto out;
                        }

                        struct ScMemOpsS *_memops = baseConfig.memops;
                        void *veOps = (void *)baseConfig.veOpsS;
                        void *pVeopsSelf = baseConfig.pVeOpsSelf;
                        CEDARC_UNUSE(_memops);
                        CEDARC_UNUSE(veOps);
                      CEDARC_UNUSE(pVeopsSelf);
                         int yLen = pRoiConfig.sRect[idx].nWidth*pRoiConfig.sRect[idx].nHeight;
                         EncAdapterMemFlushCache(pRoiConfig.pRoiYAddrVir +nLen, yLen);
                       EncAdapterMemFlushCache(pRoiConfig.pRoiCAddrVir+nLen/2 , yLen/2);

                       fwrite(pRoiConfig.pRoiYAddrVir+nLen, 1, yLen, Roi_file);
                       fwrite(pRoiConfig.pRoiCAddrVir+nLen/2, 1, yLen/2, Roi_file);
                         fclose(Roi_file);
                         nLen += yLen;
                    }
          }

#endif
#endif

            if(encode_param.compare_flag)
            {
                result = fread(reference_buffer, 1, outputBuffer.nSize0, reference_file);
                if(result != (int)outputBuffer.nSize0)
                {
                    loge("read reference_file error\n");
                    goto out;
                }

                for(i=0; i<(int)outputBuffer.nSize0; i++)
                {
                    if(outputBuffer.pData0[i] != reference_buffer[i])
                    {
                        loge("the %d frame's ref_data_%d[%02x] and cur_data_%d[%02x] is not same\n",
                                                testNumber,
                                                i,
                                                reference_buffer[i],
                                                i,
                                                outputBuffer.pData0[i]);
                        goto out;
                    }
                }

                result = fread(reference_buffer, 1, outputBuffer.nSize1, reference_file);
                if(result != (int)outputBuffer.nSize1)
                {
                    loge("read reference_file error\n");
                    goto out;
                }

                for(i=0; i<(int)outputBuffer.nSize1; i++)
                {
                    if((outputBuffer.pData1)[i] != reference_buffer[i])
                    {
                        loge("the %d frame's data1 %d byte is not same\n", testNumber, i);
                        goto out;
                    }
                }
            }

            FreeOneBitStreamFrame(pVideoEnc, &outputBuffer);
            testNumber++;
            if(testNumber%20 == 0)
            {
                logd("had encoder frame num = %d", testNumber);
                printf("**had encoder frame num = %d\n", testNumber);
            }
        }

        if(encode_param.compare_flag)
        {
            encode_param.compare_result = 1;
            logd("the compare result is ok\n");
        }

        long long avr = time3/testNumber/1000;
        logd("encode costTime:avr=%0.2f ms,fps=%0.2f,min=%0.2f ms,max=%0.2f ms,cout=%d...\n",
             (float)avr,
             (float)1000/avr,
             (float)timeMin/1000,
             (float)timeMax/1000,testNumber);

        printf("output file is saved:%s\n",encode_param.output_file);

    out:

        AvTimerDestroy(pAvTimer);

            if(pRoiConfig.bEnable)
            {
                 if(pRoiConfig.pRoiYAddrVir != NULL)
                 {
                      EncAdapterMemPfree(pRoiConfig.pRoiYAddrVir);
                      pRoiConfig.pRoiYAddrVir = NULL;
                 }

                 if(pRoiConfig.pRoiCAddrVir != NULL)
                 {
                      EncAdapterMemPfree(pRoiConfig.pRoiCAddrVir);
                      pRoiConfig.pRoiCAddrVir = NULL;
                 }
            }

        if(pVideoEnc)
        {
            VideoEncDestroy(pVideoEnc);
        }
        pVideoEnc = NULL;

        if(out_file)
            fclose(out_file);
        if(in_file)
            fclose(in_file);
        if(uv_tmp_buffer)
            free(uv_tmp_buffer);
        if(baseConfig.memops)
        {
            CdcMemClose(baseConfig.memops);
        }
        if (encode_param.wb_file) {
            fclose(encode_param.wb_file);
            encode_param.wb_file = NULL;
        }
        releaseMb(&encode_param);

        if(encode_param.compare_flag)
        {
            if(reference_buffer)
                free(reference_buffer);
            if(reference_file)
                fclose(reference_file);

            printf("the %u cycle test, freq:%d\n", m, encode_param.frequency);

            if(encode_param.compare_result)
            {
                printf("encoder:ve_freq[%dMHz],the compare result is ok\n",encode_param.frequency);
                if(log_file)
                {
                    log_len = sprintf(log_buffer + log_len,             \
                        "encoder: ve_freq[%dMHz], the compare result is ok\n", \
                        encode_param.frequency);
                    fwrite(&logcat_buf, 1, log_len, log_file);
                    fclose(log_file);
                }
            }
            else
            {
                printf("encoder: ve_freq[%dMHz], the compare result is fail\n",\
                    encode_param.frequency);
                time_end = GetNowUs()/1000/1000;
                printf("*******demo end time[%llds] cur_cycle_time[%llds]*******\n",     \
                                                         time_end, time_end - time_start);
                if(log_file)
                {
                    log_len = sprintf(log_buffer + log_len,             \
                        "encoder: ve_freq[%dMHz], the compare result is fail\n", \
                        encode_param.frequency);
                    log_len += sprintf(log_buffer + log_len,              \
                        "*******demo end time[%llds] cur_cycle_time[%llds]*******\n",            \
                                                            time_end, time_end - time_start);
                    fwrite(&logcat_buf, 1, log_len, log_file);
                    fclose(log_file);
                }
                goto DEMO_END;
            }
        }

        time_end = GetNowUs()/1000/1000;
        printf("*******[%u]cycle demo end time[%llds] cur_cycle_time[%llds]*******\n",
                                                m, time_end, time_end - time_start);
        printf("\n");
    }

    time_end = GetNowUs()/1000/1000;

    printf("\n");
    printf("***************************************************************\n");
    printf("*******test end time[%llds] test_total_time[%llds]*******\n",
                                            time_end, time_end - time_begin);
    printf("***************************************************************\n");
DEMO_END:
    for(i=0; i<13; i++)
    {
        if(bit_map_info[i].argb_addr)
            free(bit_map_info[i].argb_addr);
    }
    return 0;
}

int main(int argc, char** argv)
{
    pthread_t tchanelEncoder[ENCODER_MAX_NUM];
    encoder_Context* pEncContext[ENCODER_MAX_NUM] = {NULL};
    int nRet = 0;
    int i = 0;
    int nEncoderNum = 1;

    //* get encoder num
    if(argc >= 2)
    {
        for(i = 1; i < argc; i += 2)
        {
            ARGUMENT_T arg;
            arg = GetArgument(argv[i]);
            switch(arg)
            {
                case HELP:
                    PrintDemoUsage();
                    exit(-1);
                case ENCODER_NUM:
                    sscanf(argv[i + 1], "%d", &nEncoderNum);
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        logd(" we need more arguments ");
        PrintDemoUsage();
        return 0;
    }

    if(nEncoderNum <= 0)
        nEncoderNum = 1;
    else if(nEncoderNum > ENCODER_MAX_NUM)
        nEncoderNum = ENCODER_MAX_NUM;

    logd("nEncoderNum = %d",nEncoderNum);

    for(i = 0; i < nEncoderNum; i++)
    {
        pEncContext[i] = calloc(sizeof(encoder_Context), 1);
        if(pEncContext[i] == NULL)
        {
            loge("malloc for pEncContext failed");
            goto OUT;
        }
        pEncContext[i]->argc = argc;
        pEncContext[i]->argv = argv;
        pEncContext[i]->nChannel = i;
        pEncContext[i]->nEncoderChannalNum = nEncoderNum;
    }

    for(i = 0; i < nEncoderNum; i++)
    {
        pthread_create(&tchanelEncoder[i], NULL, ChannelThread, (void*)(pEncContext[i]));
    }

    for(i = 0; i < nEncoderNum; i++)
    {
        pthread_join(tchanelEncoder[i], (void**)&nRet);
    }

OUT:

    for(i = 0; i < nEncoderNum; i++)
    {
        if(pEncContext[i])
            free(pEncContext[i]);
    }

    return 0;
}

