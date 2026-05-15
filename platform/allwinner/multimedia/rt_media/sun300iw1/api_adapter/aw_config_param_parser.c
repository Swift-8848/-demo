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


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <fcntl.h>
#include <expat.h>
#include <string.h>

#include "awrt_log.h"
#include "aw_config_param_parser.h"
#include "aw_util.h"

#define BUF_SIZE 1024
#define VE_PARAM_FILE_PATH "/tmp/ve_param_file_path.conf"
#define VE_PARAM_XML_NAME "/etc/ve_param_"

/*typedef struct
{
    int is_static;
    VideoInputConfig *pCurConf;
    RT_VENC_CODEC_TYPE codecType;
    int parsingStatic;
    int parsingDynamic;
    int channnel_id;
    unsigned int        nInputWidth;
    unsigned int        nInputHeight;
    unsigned int        nDstWidth;
    unsigned int        nDstHeight;
    rt_pixelformat_type      eInputFormat;
    rt_outputformat_type     eOutputFormat;
    unsigned int        fps;
    video_qp_range qp_range;
    int bit_rate;
    //VencH264Param       h264Param;
    unsigned int vbv_size;
    VencForceConfWin conf_win;
    int jpeg_quality;
    VencFixQP           fixQP;
    VencTargetBitsClipParam bits_clip_param;
    VencVbrParam            sVbrParam;
    s2DfilterParam m2DfilterParam;
    Venc3dFilterParam m3DfilterParam;
    //RTVencRegionD3DParam mRegionD3DParam;
    int mb_rc_level;
    RTVenWeakTextTh        st_weak_text_th;
    VencH264VideoTiming mH264VideoTiming;
    VencH265TimingS mH265VideoTiming;
} VencParamFromFiles;*/

const static struct {
    int        val;
    const char *str;
} VENC_FMT_CONVERSION [] = {
   {0,  "RT_PIXEL_YUV420SP"   },
   {1,  "RT_PIXEL_YVU420SP"   },
   {2,  "RT_PIXEL_YUV420P"    },
   {3,  "RT_PIXEL_YVU420P"    },
   {4,  "RT_PIXEL_YUV422SP"   },
   {5,  "RT_PIXEL_YVU422SP"   },
   {6,  "RT_PIXEL_YUV422P"    },
   {7,  "RT_PIXEL_YVU422P"    },
   {8,  "RT_PIXEL_YUYV422"    },
   {9,  "RT_PIXEL_UYVY422"    },
   {10, "RT_PIXEL_YVYU422"    },
   {11, "RT_PIXEL_VYUY422"    },
   {12, "RT_PIXEL_LBC_25X"    },
   {13, "RT_PIXEL_LBC_2X"     },
};

static int str2enum (const char *str)
{
     for (unsigned j = 0;  j < sizeof (VENC_FMT_CONVERSION)/sizeof (VENC_FMT_CONVERSION[0]);++j)
         if (!strcmp (str, VENC_FMT_CONVERSION[j].str))
             return VENC_FMT_CONVERSION[j].val;
     aw_logv("no such enum ofr VENC_PIXEL_FMT");
     return -1;
}

static int parse_frame_rate_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "value") == 0)
    {
        ve_param->fps = strtol(attr[i + 1], NULL, 0);
        aw_logw("frame_rate: %d", ve_param->fps);
    }
	return 0;
}

static int parse_bit_rate_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "value") == 0)
    {
        ve_param->bit_rate = strtol(attr[i + 1], NULL, 0);
        aw_logw("bit_rate: %d", ve_param->bit_rate);
    }
	return 0;
}

static int parse_vbv_size_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "value") == 0)
    {
        ve_param->vbv_size = strtol(attr[i + 1], NULL, 0);
        aw_logw("vbv_size: %d", ve_param->vbv_size);
    }
	return 0;
}

static int parse_pixel_format_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "pxl_format") == 0)
    {
        ve_param->eInputFormat = str2enum(attr[i + 1]);
		aw_logw("pxl_format: %d", ve_param->eInputFormat);
	}
    else if (strcmp(attr[i], "out_pxl_format") == 0)
    {
        ve_param->eOutputFormat = strtol(attr[i + 1], NULL, 0);
        aw_logw("out_pxl_format: %d", ve_param->eOutputFormat);
    }
	return 0;
}

static int parse_resolution_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "src_width") == 0)
    {
        ve_param->nInputWidth = strtol(attr[i + 1], NULL, 0);
        aw_logw("src_width: %d", ve_param->nInputWidth);
    }
    else if (strcmp(attr[i], "src_height") == 0)
    {
        ve_param->nInputHeight = strtol(attr[i + 1], NULL, 0);
        aw_logw("src_height: %d", ve_param->nInputHeight);
    }
    else if (strcmp(attr[i], "dst_width") == 0) {
        ve_param->nDstWidth = strtol(attr[i + 1], NULL, 0);
        aw_logw("dst_width: %d", ve_param->nDstWidth);
    }
    else if (strcmp(attr[i], "dst_height") == 0) {
        ve_param->nDstHeight = strtol(attr[i + 1], NULL, 0);
        aw_logw("dst_height: %d", ve_param->nDstHeight);
    }
	return 0;
}

static int parse_qp_range_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "i_qp_min") == 0)
    {
        ve_param->qp_range.nMinqp = strtol(attr[i + 1], NULL, 0);
        aw_logw("i_qp_min: %d", ve_param->qp_range.nMinqp);
    }
    else if (strcmp(attr[i], "i_qp_max") == 0)
    {
        ve_param->qp_range.nMaxqp = strtol(attr[i + 1], NULL, 0);
        aw_logw("i_qp_max: %d", ve_param->qp_range.nMaxqp);
    }
    else if (strcmp(attr[i], "p_qp_min") == 0)
    {
        ve_param->qp_range.nMinPqp = strtol(attr[i + 1], NULL, 0);
        aw_logw("p_qp_min: %d", ve_param->qp_range.nMinPqp);
    }
    else if (strcmp(attr[i], "p_qp_max") == 0)
    {
        ve_param->qp_range.nMaxPqp = strtol(attr[i + 1], NULL, 0);
        aw_logw("p_qp_max: %d", ve_param->qp_range.nMaxPqp);
    }
    else if (strcmp(attr[i], "qp_init") == 0)
    {
        ve_param->qp_range.nQpInit = strtol(attr[i + 1], NULL, 0);
        aw_logw("qp_init: %d", ve_param->qp_range.nQpInit);
    }
    else if (strcmp(attr[i], "mb_qp_limit") == 0)
    {
        ve_param->qp_range.bEnMbQpLimit = strtol(attr[i + 1], NULL, 0);
        aw_logw("mb_qp_limit: %d", ve_param->qp_range.bEnMbQpLimit);
    }
	return 0;
}

static int parse_fix_qp_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_en_fix_qp") == 0)
	{
		ve_param->fixQP.bEnable = strtol(attr[i + 1], NULL, 0);
		aw_logw("u8_en_fix_qp: %d", ve_param->fixQP.bEnable);
	}
    else if (strcmp(attr[i], "s32_fix_i_qp") == 0)
	{
		ve_param->fixQP.nIQp = strtol(attr[i + 1], NULL, 0);
		aw_logw("s32_fix_i_qp: %d", ve_param->fixQP.nIQp);
	}
    else if (strcmp(attr[i], "s32_fix_p_qp") == 0)
	{
		ve_param->fixQP.nPQp = strtol(attr[i + 1], NULL, 0);
		aw_logw("s32_fix_p_qp: %d", ve_param->fixQP.nPQp);
	}
	return 0;
}

static int parse_vbr_param_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "s32_quality") == 0)
	{
		ve_param->sVbrParam.nQuality = strtol(attr[i + 1], NULL, 0);
		aw_logw("nQuality: %d", ve_param->sVbrParam.nQuality);
	}
    else if (strcmp(attr[i], "s32_p_bits_coef") == 0)
	{
		ve_param->sVbrParam.nPFrmBitsCoef = strtol(attr[i + 1], NULL, 0);
		aw_logw("nPFrmBitsCoef: %d", ve_param->sVbrParam.nPFrmBitsCoef);
	}
    else if (strcmp(attr[i], "s32_i_bits_coef") == 0)
	{
		ve_param->sVbrParam.nIFrmBitsCoef = strtol(attr[i + 1], NULL, 0);
		aw_logw("nIFrmBitsCoef: %d", ve_param->sVbrParam.nIFrmBitsCoef);
	}
	return 0;
}

static int parse_h264_video_timing_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_timing_info_present_flag") == 0)
	{
		//ve_param->mH264VideoTiming. = strtol(attr[i + 1], NULL, 0);
		//if (ve_param->fps != 0xffff) aw_logw("vbv_size: %d", ve_param->vbv_size);
		//aw_logw("struct not this mem %s: %ld", attr[i], strtol(attr[i + 1], NULL, 0));
	}
    else if (strcmp(attr[i], "u8_fixed_frame_rate_flag") == 0)
	{
		ve_param->mH264VideoTiming.fixed_frame_rate_flag = strtol(attr[i + 1], NULL, 0);
		aw_logw("fixed_frame_rate_flag: %d", ve_param->mH264VideoTiming.fixed_frame_rate_flag);
	}
    else if (strcmp(attr[i], "u32_num_units_in_tick") == 0)
	{
		ve_param->mH264VideoTiming.num_units_in_tick = strtol(attr[i + 1], NULL, 0);
		aw_logw("num_units_in_tick: %ld", ve_param->mH264VideoTiming.num_units_in_tick);
	}
    else if (strcmp(attr[i], "u32_time_scale") == 0)
	{
		ve_param->mH264VideoTiming.time_scale = strtol(attr[i + 1], NULL, 0);
		aw_logw("time_scale: %ld", ve_param->mH264VideoTiming.time_scale);
	}
	return 0;
}
/*static int parse_h265_video_timing_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u32_timing_info_present_flag") == 0)
	{
		ve_param->mH265VideoTiming.timing_info_present_flag = strtol(attr[i + 1], NULL, 0);
		aw_logw("timing_info_present_flag: %d", ve_param->mH265VideoTiming.timing_info_present_flag);
	}
    else if (strcmp(attr[i], "u32_h265_num_units_in_tick") == 0)
	{
		ve_param->mH265VideoTiming.num_units_in_tick = strtol(attr[i + 1], NULL, 0);
		aw_logw("u32_h265_num_units_in_tick: %d", ve_param->mH265VideoTiming.num_units_in_tick);
	}
    else if (strcmp(attr[i], "u32_h265_time_scale") == 0)
	{
		ve_param->mH265VideoTiming.time_scale = strtol(attr[i + 1], NULL, 0);
		aw_logw("u32_h265_time_scale: %d", ve_param->mH265VideoTiming.time_scale);
	}
    else if (strcmp(attr[i], "num_ticks_poc_diff_one_minus1") == 0)
	{
		ve_param->mH265VideoTiming.num_ticks_poc_diff_one = strtol(attr[i + 1], NULL, 0);
		aw_logw("num_ticks_poc_diff_one: %d", ve_param->mH265VideoTiming.num_ticks_poc_diff_one);
	}
	return 0;
}*/

/*static int parse_region_d3d_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_en_region_d3d") == 0)
	{
		ve_param->mRegionD3DParam.en_region_d3d = strtol(attr[i + 1], NULL, 0);
		aw_logw("en_region_d3d: %d", ve_param->mRegionD3DParam.en_region_d3d);
	}
    else if (strcmp(attr[i], "u8_dis_default_para") == 0)
	{
		ve_param->mRegionD3DParam.dis_default_para = strtol(attr[i + 1], NULL, 0);
		aw_logw("dis_default_para: %d", ve_param->mRegionD3DParam.dis_default_para);
	}
    else if (strcmp(attr[i], "s32_result_num") == 0)
	{
		ve_param->mRegionD3DParam.result_num = strtol(attr[i + 1], NULL, 0);
		aw_logw("result_num: %d", ve_param->mRegionD3DParam.result_num);
	}
    else if (strcmp(attr[i], "s32_hor_region_num") == 0)
	{
		ve_param->mRegionD3DParam.hor_region_num = strtol(attr[i + 1], NULL, 0);
		aw_logw("hor_region_num: %d", ve_param->mRegionD3DParam.hor_region_num);
	}
    else if (strcmp(attr[i], "s32_ver_region_num") == 0)
	{
		ve_param->mRegionD3DParam.ver_region_num = strtol(attr[i + 1], NULL, 0);
		aw_logw("ver_region_num: %d", ve_param->mRegionD3DParam.ver_region_num);
	}
    else if (strcmp(attr[i], "s32_hor_expand_num") == 0)
	{
		ve_param->mRegionD3DParam.hor_expand_num = strtol(attr[i + 1], NULL, 0);
		aw_logw("hor_expand_num: %d", ve_param->mRegionD3DParam.hor_expand_num);
	}
    else if (strcmp(attr[i], "s32_ver_expand_num") == 0)
	{
		ve_param->mRegionD3DParam.ver_expand_num = strtol(attr[i + 1], NULL, 0);
		aw_logw("ver_expand_num: %d", ve_param->mRegionD3DParam.ver_expand_num);
	}
    else if (strcmp(attr[i], "u8_motion_coef_3") == 0)
	{
		ve_param->mRegionD3DParam.motion_coef[3] = strtol(attr[i + 1], NULL, 0);
		aw_logw("motion_coef[3]: %d", ve_param->mRegionD3DParam.motion_coef[3]);
	}
    else if (strcmp(attr[i], "u8_motion_coef_2") == 0)
	{
		ve_param->mRegionD3DParam.motion_coef[2] = strtol(attr[i + 1], NULL, 0);
		aw_logw("motion_coef[2]: %d", ve_param->mRegionD3DParam.motion_coef[2]);
	}
    else if (strcmp(attr[i], "u8_motion_coef_1") == 0)
	{
		ve_param->mRegionD3DParam.motion_coef[1] = strtol(attr[i + 1], NULL, 0);
		aw_logw("motion_coef[1]: %d", ve_param->mRegionD3DParam.motion_coef[1]);
	}
    else if (strcmp(attr[i], "u8_motion_coef_0") == 0)
	{
		ve_param->mRegionD3DParam.motion_coef[0] = strtol(attr[i + 1], NULL, 0);
		aw_logw("motion_coef[0]: %d", ve_param->mRegionD3DParam.motion_coef[0]);
	}
    else if (strcmp(attr[i], "f32_zero_mv_rate_th_2") == 0)
	{
		ve_param->mRegionD3DParam.zero_mv_rate_th[2] = strtof(attr[i + 1], NULL);
		aw_logw("zero_mv_rate_th[2]: %f", ve_param->mRegionD3DParam.zero_mv_rate_th[2]);
	}
    else if (strcmp(attr[i], "f32_zero_mv_rate_th_1") == 0)
	{
		ve_param->mRegionD3DParam.zero_mv_rate_th[1] = strtof(attr[i + 1], NULL);
		aw_logw("zero_mv_rate_th[1]: %f", ve_param->mRegionD3DParam.zero_mv_rate_th[1]);
	}
    else if (strcmp(attr[i], "f32_zero_mv_rate_th_0") == 0)
	{
		ve_param->mRegionD3DParam.zero_mv_rate_th[0] = strtof(attr[i + 1], NULL);
		aw_logw("zero_mv_rate_th[0]: %f", ve_param->mRegionD3DParam.zero_mv_rate_th[0]);
	}
    else if (strcmp(attr[i], "u8_static_coef_2") == 0)
	{
		ve_param->mRegionD3DParam.static_coef[2] = strtol(attr[i + 1], NULL, 0);
		aw_logw("static_coef[2]: %d", ve_param->mRegionD3DParam.static_coef[2]);
	}
    else if (strcmp(attr[i], "u8_static_coef_1") == 0)
	{
		ve_param->mRegionD3DParam.static_coef[1] = strtol(attr[i + 1], NULL, 0);
		aw_logw("static_coef[1]: %d", ve_param->mRegionD3DParam.static_coef[1]);
	}
    else if (strcmp(attr[i], "u8_static_coef_0") == 0)
	{
		ve_param->mRegionD3DParam.static_coef[0] = strtol(attr[i + 1], NULL, 0);
		aw_logw("static_coef[0]: %d", ve_param->mRegionD3DParam.static_coef[0]);
	}
    else if (strcmp(attr[i], "u8_chroma_offset") == 0)
	{
		ve_param->mRegionD3DParam.chroma_offset = strtol(attr[i + 1], NULL, 0);
		aw_logw("chroma_offset: %d", ve_param->mRegionD3DParam.chroma_offset);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_8") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[8] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[8]: %d", ve_param->mRegionD3DParam.lv_weak_th[8]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_7") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[7] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[7]: %d", ve_param->mRegionD3DParam.lv_weak_th[7]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_6") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[6] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[6]: %d", ve_param->mRegionD3DParam.lv_weak_th[6]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_5") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[5] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[5]: %d", ve_param->mRegionD3DParam.lv_weak_th[5]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_4") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[4] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[4]: %d", ve_param->mRegionD3DParam.lv_weak_th[4]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_3") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[3] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[3]: %d", ve_param->mRegionD3DParam.lv_weak_th[3]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_2") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[2] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[2]: %d", ve_param->mRegionD3DParam.lv_weak_th[2]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_1") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[1] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[1]: %d", ve_param->mRegionD3DParam.lv_weak_th[1]);
	}
    else if (strcmp(attr[i], "s32_lv_weak_th_0") == 0)
	{
		ve_param->mRegionD3DParam.lv_weak_th[0] = strtol(attr[i + 1], NULL, 0);
		aw_logw("lv_weak_th[0]: %d", ve_param->mRegionD3DParam.lv_weak_th[0]);
	}
	return 0;
}*/


static int parse_3d_filter_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_d3d_en") == 0)
	{
		ve_param->m3DfilterParam.e3dEn = strtol(attr[i + 1], NULL, 0);
		aw_logw("e3dEn: %d", ve_param->m3DfilterParam.e3dEn);
	}
#if 0//new 3d filter haved change param, Currently, only set enable
    else if (strcmp(attr[i], "u8_d3d_max_mv_th") == 0)
	{
		ve_param->m3DfilterParam.max_mv_th = strtol(attr[i + 1], NULL, 0);
		aw_logw("max_mv_th: %d", ve_param->m3DfilterParam.max_mv_th);
	}
    else if (strcmp(attr[i], "u8_d3d_max_mad_th") == 0)
	{
		ve_param->m3DfilterParam.max_mad_th = strtol(attr[i + 1], NULL, 0);
		aw_logw("max_mad_th: %d", ve_param->m3DfilterParam.max_mad_th);
	}
    else if (strcmp(attr[i], "u8_d3d_pix_level_en") == 0)
	{
		ve_param->m3DfilterParam.adjust_pix_level_enable = strtol(attr[i + 1], NULL, 0);
		aw_logw("adjust_pix_level_enable: %d", ve_param->m3DfilterParam.adjust_pix_level_enable);
	}
    else if (strcmp(attr[i], "u8_d3d_pix_diff_th") == 0)
	{
		ve_param->m3DfilterParam.max_pix_diff_th = strtol(attr[i + 1], NULL, 0);
		aw_logw("max_pix_diff_th: %d", ve_param->m3DfilterParam.max_pix_diff_th);
	}
    else if (strcmp(attr[i], "u8_d3d_smooth_en") == 0)
	{
		ve_param->m3DfilterParam.smooth_filter_enable = strtol(attr[i + 1], NULL, 0);
		aw_logw("smooth_filter_enable: %d", ve_param->m3DfilterParam.smooth_filter_enable);
	}
    else if (strcmp(attr[i], "u8_min_coef") == 0)
	{
		ve_param->m3DfilterParam.min_coef = strtol(attr[i + 1], NULL, 0);
		aw_logw("min_coef: %d", ve_param->m3DfilterParam.min_coef);
	}
    else if (strcmp(attr[i], "u8_max_coef") == 0)
	{
		ve_param->m3DfilterParam.max_coef = strtol(attr[i + 1], NULL, 0);
		aw_logw("max_coef: %d", ve_param->m3DfilterParam.max_coef);
	}
#endif
	return 0;
}

static int parse_2d_filter_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_d2d_en") == 0)
	{
		ve_param->m2DfilterParam.enable_2d_filter = strtol(attr[i + 1], NULL, 0);
		aw_logw("enable_2d_filter: %d", ve_param->m2DfilterParam.enable_2d_filter);
	}
    else if (strcmp(attr[i], "u8_d2d_strength_uv") == 0)
	{
		ve_param->m2DfilterParam.filter_strength_uv = strtol(attr[i + 1], NULL, 0);
		aw_logw("filter_strength_uv: %d", ve_param->m2DfilterParam.filter_strength_uv);
	}
    else if (strcmp(attr[i], "u8_d2d_strength_y") == 0)
	{
		ve_param->m2DfilterParam.filter_strength_y = strtol(attr[i + 1], NULL, 0);
		aw_logw("filter_strength_y: %d", ve_param->m2DfilterParam.filter_strength_y);
	}
    else if (strcmp(attr[i], "u8_d2d_th_uv") == 0)
	{
		ve_param->m2DfilterParam.filter_th_uv = strtol(attr[i + 1], NULL, 0);
		aw_logw("filter_th_uv: %d", ve_param->m2DfilterParam.filter_th_uv);
	}
    else if (strcmp(attr[i], "u8_d2d_th_y") == 0)
	{
		ve_param->m2DfilterParam.filter_th_y = strtol(attr[i + 1], NULL, 0);
		aw_logw("filter_th_y: %d", ve_param->m2DfilterParam.filter_th_y);
	}
	return 0;
}

static int parse_target_bits_clip_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_bits_clip_dis_default") == 0)
	{
		ve_param->bits_clip_param.dis_default_para = strtol(attr[i + 1], NULL, 0);
		aw_logw("dis_default_para: %d", ve_param->bits_clip_param.dis_default_para);
	}
    else if (strcmp(attr[i], "s32_bits_clip_mode") == 0)
	{
		ve_param->bits_clip_param.mode = strtol(attr[i + 1], NULL, 0);
		aw_logw("s32_bits_clip_mode: %d", ve_param->bits_clip_param.mode);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_0_0") == 0)
	{
		ve_param->bits_clip_param.coef_th[0][0] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[0][0]: %f", ve_param->bits_clip_param.coef_th[0][0]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_0_1") == 0)
	{
		ve_param->bits_clip_param.coef_th[0][1] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[0][1]: %f", ve_param->bits_clip_param.coef_th[0][1]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_1_0") == 0)
	{
		ve_param->bits_clip_param.coef_th[1][0] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[1][0]: %f", ve_param->bits_clip_param.coef_th[1][0]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_1_1") == 0)
	{
		ve_param->bits_clip_param.coef_th[1][1] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[1][1]: %f", ve_param->bits_clip_param.coef_th[1][1]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_2_0") == 0)
	{
		ve_param->bits_clip_param.coef_th[2][0] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[2][0]: %f", ve_param->bits_clip_param.coef_th[2][0]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_2_1") == 0)
	{
		ve_param->bits_clip_param.coef_th[2][1] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[2][1]: %f", ve_param->bits_clip_param.coef_th[2][1]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_3_0") == 0)
	{
		ve_param->bits_clip_param.coef_th[3][0] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[3][0]: %f", ve_param->bits_clip_param.coef_th[3][0]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_3_1") == 0)
	{
		ve_param->bits_clip_param.coef_th[3][1] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[3][1]: %f", ve_param->bits_clip_param.coef_th[3][1]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_4_0") == 0)
	{
		ve_param->bits_clip_param.coef_th[4][0] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[4][0]: %f", ve_param->bits_clip_param.coef_th[4][0]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_coef_4_1") == 0)
	{
		ve_param->bits_clip_param.coef_th[4][1] = strtof(attr[i + 1], NULL);
		aw_logw("coef_th[4][1]: %f", ve_param->bits_clip_param.coef_th[4][1]);
	}
    else if (strcmp(attr[i], "u8_bits_clip_gop_ratio_en") == 0)
	{
		ve_param->bits_clip_param.en_gop_clip = strtol(attr[i + 1], NULL, 0);
		aw_logw("en_gop_clip: %d", ve_param->bits_clip_param.en_gop_clip);
	}
    else if (strcmp(attr[i], "f32_bits_clip_gop_ratio_th_0") == 0)
	{
		ve_param->bits_clip_param.gop_bit_ratio_th[0] = strtof(attr[i + 1], NULL);
		aw_logw("gop_bit_ratio_th[0]: %f", ve_param->bits_clip_param.gop_bit_ratio_th[0]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_gop_ratio_th_1") == 0)
	{
		ve_param->bits_clip_param.gop_bit_ratio_th[1] = strtof(attr[i + 1], NULL);
		aw_logw("gop_bit_ratio_th[1]: %f", ve_param->bits_clip_param.gop_bit_ratio_th[1]);
	}
    else if (strcmp(attr[i], "f32_bits_clip_gop_ratio_th_2") == 0)
	{
		ve_param->bits_clip_param.gop_bit_ratio_th[2] = strtof(attr[i + 1], NULL);
		aw_logw("gop_bit_ratio_th[2]: %f", ve_param->bits_clip_param.gop_bit_ratio_th[2]);
	}
	return 0;
}

static int parse_force_conf_win_param(VencParamFromFiles *ve_param, const XML_Char **attr, int i)
{
    if (strcmp(attr[i], "u8_en_force_conf") == 0)
	{
		ve_param->conf_win.en_force_conf = strtol(attr[i + 1], NULL, 0);
		aw_logw("u8_en_force_conf: %d", ve_param->conf_win.en_force_conf);
	}
    else if (strcmp(attr[i], "u32_lefet_offset") == 0)
	{
		ve_param->conf_win.left_offset = strtol(attr[i + 1], NULL, 0);
		aw_logw("left_offset: %d", ve_param->conf_win.left_offset);
	}
    else if (strcmp(attr[i], "u32_right_offset") == 0)
	{
		ve_param->conf_win.right_offset = strtol(attr[i + 1], NULL, 0);
		aw_logw("right_offset: %d", ve_param->conf_win.right_offset);
	}
    else if (strcmp(attr[i], "u32_top_offset") == 0)
	{
		ve_param->conf_win.top_offset = strtol(attr[i + 1], NULL, 0);
		aw_logw("top_offset: %d", ve_param->conf_win.top_offset);
	}
    else if (strcmp(attr[i], "u32_bottom_offset") == 0)
	{
		ve_param->conf_win.bottom_offset = strtol(attr[i + 1], NULL, 0);
		aw_logw("bottom_offset: %d", ve_param->conf_win.bottom_offset);
	}
	return 0;
}

static int check_status(const XML_Char *name, const XML_Char *value)
{
	if (strcmp(name, "status") == 0 && strcmp(value, "off") == 0) {
		return 0;
	}

	return 1;
}


static void start_parse_tag(void *data, const XML_Char *tag_name,
                      const XML_Char **attr)
{
    VencParamFromFiles *ve_param = (VencParamFromFiles*)data;
    VideoInputConfig *pCurConf = (VideoInputConfig *)ve_param->pVideoEnc;
    static int output_index = 0;
	int ch_id = pCurConf->channelId;

    if (strcmp(tag_name, "static") == 0 && ve_param->is_static) {
		ve_param->parsingStatic = 1;
    }
    else if (strcmp(tag_name, "dynamic") == 0 && !ve_param->is_static) {
		ve_param->parsingDynamic = 1;
    }

	if (ve_param->parsingStatic && ve_param->is_static) {
		if (check_status(attr[0], attr[1]) == 0)
			return ;

		if (strcmp(tag_name, "frame_rate") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_frame_rate_param(ve_param, attr, i);
			}
			pCurConf->fps = ve_param->fps;
		}
		else if (strcmp(tag_name, "bit_rate") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_bit_rate_param(ve_param, attr, i);
			}
			pCurConf->bitrate = ve_param->bit_rate;
		}
		else if (strcmp(tag_name, "vbv_size") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_vbv_size_param(ve_param, attr, i);
			}
            pCurConf->vbv_buf_size = ve_param->vbv_size;
		}
		else if (strcmp(tag_name, "pixel_format") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_pixel_format_param(ve_param, attr, i);
			}
            pCurConf->pixelformat = ve_param->eInputFormat;
            pCurConf->outputformat = ve_param->eOutputFormat;
		}
		else if (strcmp(tag_name, "resolution") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_resolution_param(ve_param, attr, i);
			}
            pCurConf->width = ve_param->nInputWidth;
            pCurConf->height = ve_param->nInputHeight;
            pCurConf->dst_width = ve_param->nDstWidth;
            pCurConf->dst_height = ve_param->nDstHeight;
		}
		else if (strcmp(tag_name, "qp_range") == 0) {
			if (ve_param->codecType == VENC_CODEC_JPEG)
				return ;
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_qp_range_param(ve_param, attr, i);
			}
			memcpy(&pCurConf->qp_range, &ve_param->qp_range, sizeof(VencQPRange));
		}
	}
	else if (ve_param->parsingDynamic && !ve_param->is_static) {
		if (check_status(attr[0], attr[1]) == 0)
			return ;

		if (strcmp(tag_name, "frame_rate") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_frame_rate_param(ve_param, attr, i);
			}
			pCurConf->fps = ve_param->fps;
			AWVideoInput_SetFps(ch_id, ve_param->fps);
			return ;
		}
		else if (strcmp(tag_name, "bit_rate") == 0) {
			for (unsigned int i = 0; attr[i]; i += 2) {
				parse_bit_rate_param(ve_param, attr, i);
			}
			pCurConf->bitrate = ve_param->bit_rate;
			AWVideoInput_SetBitrate(ch_id, ve_param->bit_rate);
			return ;
		}

		if (ve_param->codecType == VENC_CODEC_JPEG) {
			if (strcmp(tag_name, "s32_jpeg_quality") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					if (strcmp(attr[i], "value") == 0)
					{
						ve_param->jpeg_quality = strtol(attr[i + 1], NULL, 0);
						aw_logw("jpeg_quality: %d", ve_param->jpeg_quality);
					}
				}
				AWVideoInput_SetJpgQuality(ch_id, ve_param->jpeg_quality);
			}
		}

		if (ve_param->codecType != VENC_CODEC_JPEG) {
			if (strcmp(tag_name, "force_conf_win") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_force_conf_win_param(ve_param, attr, i);
				}
				AWVideoInput_SetForceConfWin(ch_id, &ve_param->conf_win);
			}
			else if (strcmp(tag_name, "qp_range") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_qp_range_param(ve_param, attr, i);
				}
                AWVideoInput_SetQpRange(ch_id, &ve_param->qp_range);
			}
			else if (strcmp(tag_name, "fix_qp") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_fix_qp_param(ve_param, attr, i);
				}
                AWVideoInput_SetFixQp(ch_id, &ve_param->fixQP);
			}
			else if (strcmp(tag_name, "target_bits_clip") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_target_bits_clip_param(ve_param, attr, i);
				}
                AWVideoInput_SetVencTargetBitsClipParam(ch_id, &ve_param->bits_clip_param);
			}
			else if (strcmp(tag_name, "vbr_param") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_vbr_param_param(ve_param, attr, i);
				}
                AWVideoInput_SetVbrParam(ch_id, &ve_param->sVbrParam);
			}
			else if (strcmp(tag_name, "d2d_filter") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_2d_filter_param(ve_param, attr, i);
				}
                AWVideoInput_Set2dNR(ch_id, &ve_param->m2DfilterParam);
			}
			else if (strcmp(tag_name, "d3d_filter") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_3d_filter_param(ve_param, attr, i);
				}
				if (ve_param->m3DfilterParam.e3dEn)
					AWVideoInput_Set3dNR(ch_id, ve_param->m3DfilterParam.e3dEn);
			}
			/*else if (strcmp(tag_name, "region_d3d") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_region_d3d_param(ve_param, attr, i);
				}
                AWVideoInput_SetRegionD3DParam(ch_id, &ve_param->mRegionD3DParam);
			}*/
			else if (strcmp(tag_name, "mb_rc_level") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					if (strcmp(attr[i], "value") == 0)
					{
						ve_param->mb_rc_level = strtol(attr[i + 1], NULL, 0);
						aw_logw("mb_rc_level: %d", ve_param->mb_rc_level);
					}
				}
                AWVideoInput_SetEnIFrmMbRcMoveStatus(ch_id, ve_param->mb_rc_level);
			}
			else if (strcmp(tag_name, "f32_weak_text_th") == 0) {
				for (unsigned int i = 0; attr[i]; i += 2) {
					if (strcmp(attr[i], "f32_weak_text_th") == 0)
					{
						ve_param->weak_text_th = strtof(attr[i + 1], NULL);
						aw_logw("st_weak_text_th: %f", ve_param->weak_text_th);
					}
				}
				RTVenWeakTextTh stRTWeakTextureTh;
				memset(&stRTWeakTextureTh, 0, sizeof(stRTWeakTextureTh));
				stRTWeakTextureTh.en_weak_text_th = 1;
				stRTWeakTextureTh.weak_text_th = ve_param->weak_text_th;
				AWVideoInput_SetWeakTextTh(ch_id, &stRTWeakTextureTh);
			}
			else if (strcmp(tag_name, "h264_video_timing") == 0) {
				if (ve_param->codecType != VENC_CODEC_H264) {
					return ;
				}
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_h264_video_timing_param(ve_param, attr, i);
				}
				if (ve_param->mH264VideoTiming.time_scale == 0)
					ve_param->mH264VideoTiming.time_scale = ve_param->mH264VideoTiming.num_units_in_tick*ve_param->fps*2;
                AWVideoInput_SetH264VideoTiming(ch_id, &ve_param->mH264VideoTiming);
			}
			/*else if (strcmp(tag_name, "h265_video_timing") == 0) {
				if (ve_param->codecType != VENC_CODEC_H265) {
					return ;
				}
				for (unsigned int i = 0; attr[i]; i += 2) {
					parse_h265_video_timing_param(ve_param, attr, i);
				}
				if (ve_param->mH265VideoTiming.time_scale == 0)
					ve_param->mH265VideoTiming.time_scale = ve_param->mH265VideoTiming.num_units_in_tick*ve_param->fps*2;
                AWVideoInput_SetH265VideoTiming(ch_id, &ve_param->mH265VideoTiming);
			}*/
		}
	}

}

static void end_parse_tag(void *data, const XML_Char *tag_name)
{
    VencParamFromFiles *ve_param = (VencParamFromFiles*)data;

    if (strcmp(tag_name, "static") == 0 && ve_param->is_static)
		ve_param->parsingStatic = 0;
	else if (strcmp(tag_name, "dynamic") == 0 && !ve_param->is_static)
		ve_param->parsingDynamic = 0;

}

int check_ve_param_file(int is_static, VideoInputConfig *pCurConf, int ch_id)
{
    char ve_param_filename[256] = {0};
    char ve_param_filename_used[256] = {0};
    void *buf;
    int  bytes_read;
    VencParamFromFiles st_ve_param;
    XML_Parser parser = NULL;
    FILE *xml_file = NULL;
    FILE *path_file = NULL;

    memset(&st_ve_param, 0, sizeof(VencParamFromFiles));
    st_ve_param.is_static = is_static;
    st_ve_param.pVideoEnc = (VideoEncoder *)pCurConf;
    st_ve_param.codecType = pCurConf->encodeType;

    path_file = fopen(VE_PARAM_FILE_PATH, "r");
    if(path_file) {
        char line[256] = {0};
        int file_size = 0;

        fseek(path_file, 0, SEEK_END);
        file_size = ftell(path_file);
        rewind(path_file);
        if (file_size > sizeof(line)) {
            aw_loge("file_size large than %d, please change.", sizeof(line));
            fclose(path_file);
            goto ERROR_FOPEN_XML_FILE;
        }
        if (fgets(line, sizeof(line), path_file) != NULL) {
            if (line[strlen(line) - 1] == '\n') line[strlen(line) - 1] = '\0';
            snprintf(ve_param_filename, sizeof(ve_param_filename), "%s%d.xml", line, ch_id);
            //aw_logw("read xml file path: %s", ve_param_filename);
        } else {
            aw_logw("read failed, maybe %s context is null, use %s\n", VE_PARAM_FILE_PATH, VE_PARAM_XML_NAME);
            snprintf(ve_param_filename, sizeof(ve_param_filename), "%s%d.xml", VE_PARAM_XML_NAME, ch_id);
        }
        fclose(path_file);
    } else {
        snprintf(ve_param_filename, sizeof(ve_param_filename), "%s%d.xml", VE_PARAM_XML_NAME, ch_id);
    }

    if (access(ve_param_filename, F_OK) == 0) {
        if (is_static)
            aw_logw("static get param xml file: %s", ve_param_filename);
        else
            aw_logw("dynamic get param xml file: %s", ve_param_filename);

        xml_file = fopen(ve_param_filename, "r");
        if(xml_file) {
            parser = XML_ParserCreate(NULL);
            if (!parser) {
                aw_loge("Failed to create XML parser");
                goto CREATE_ERROR;
            }
            XML_SetUserData(parser, &st_ve_param);
            XML_SetElementHandler(parser, start_parse_tag, end_parse_tag);

            for (;;) {
                buf = XML_GetBuffer(parser, BUF_SIZE);
                if (buf == NULL)
                    goto PARSER_ERROR;

                bytes_read = fread(buf, 1, BUF_SIZE, xml_file);
                if (bytes_read < 0)
                    goto PARSER_ERROR;

                if (XML_ParseBuffer(parser, bytes_read,
                            bytes_read == 0) == XML_STATUS_ERROR) {
                    aw_loge("Error in demo config xml (%s)", ve_param_filename);
                    goto PARSER_ERROR;
                }

                if (bytes_read == 0)
                    break;
            }

            if (is_static) {
                aw_logw("static_set_ve_param done!");
            } else {
                char *tmp = strstr(ve_param_filename, ".xml");
                strncpy(ve_param_filename_used, ve_param_filename, tmp - ve_param_filename);
                strcat(ve_param_filename_used, "_used");
                strcat(ve_param_filename_used, tmp);
                rename(ve_param_filename, ve_param_filename_used);
                aw_logw("dynamic_set_ve_param done! change file name to %s", ve_param_filename_used);
            }
        } else {
            aw_loge("Please push %s.xml", ve_param_filename);
        }
    }
    PARSER_ERROR:
        if (parser)
            XML_ParserFree(parser);
    CREATE_ERROR:
        if (xml_file)
            fclose(xml_file);
    ERROR_FOPEN_XML_FILE:
        return 0;
}
