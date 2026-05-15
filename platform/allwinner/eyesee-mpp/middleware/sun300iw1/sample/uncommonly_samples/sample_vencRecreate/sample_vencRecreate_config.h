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
#ifndef __SAMPLE_VIRVI2VENC_CONF_H__
#define __SAMPLE_VIRVI2VENC_CONF_H__

#define CFG_VIPP_DEV_ID         "vipp_id"
#define CFG_SRC_WIDTH           "src_width"
#define CFG_SRC_HEIGHT          "src_height"
#define CFG_DST_VI_BUFFER_NUM   "vi_buffer_num"
#define CFG_SRC_PIXFMT          "src_pixfmt"
#define CFG_COLOR_SPACE         "color_space"
#define CFG_DROP_FRAME_NUM      "drop_frm_num"
#define CFG_SATURATION_CHANGE   "saturation_change"

#define CFG_VENC_CH_ID          "venc_ch_id"
#define CFG_DST_VIDEO_FILE_STR  "video_dst_file"
#define CFG_DST_VIDEO_WIDTH     "video_width"
#define CFG_DST_VIDEO_HEIGHT    "video_height"
#define CFG_DST_VIDEO_FRAMERATE "video_framerate"
#define CFG_DST_VIDEO_BITRATE   "video_bitrate"
#define CFG_DST_VIDEO_ENCODER   "video_encoder"
#define CFG_DST_ENCODE_PROFILE  "profile"
#define CFG_PRODUCT_MODE        "product_mode"
//#define CFG_SENSOR_TYPE         "sensor_type"
#define CFG_KEY_FRAME_INTERVAL  "key_frame_interval"
#define CFG_RC_MODE             "rc_mode"
#define CFG_INIT_QP             "init_qp"
#define CFG_MIN_I_QP            "min_i_qp"
#define CFG_MAX_I_QP            "max_i_qp"
#define CFG_MIN_P_QP            "min_p_qp"
#define CFG_MAX_P_QP            "max_p_qp"
#define CFG_MB_QP_LIMIT         "mb_qp_limit_en"
#define CFG_MOVING_TH           "moving_th"
#define CFG_QUALITY             "quality"
#define CFG_P_BITS_COEF         "p_bits_coef"
#define CFG_I_BITS_COEF         "i_bits_coef"


#define CFG_GOP_MODE  "gop_mode"
#define CFG_GOP_SIZE  "gop_size"

#define CFG_AdvancedRef_Base        "AdvancedRef_Base"
#define CFG_AdvancedRef_Enhance     "AdvancedRef_Enhance"
#define CFG_AdvancedRef_RefBaseEn   "AdvancedRef_RefBaseEn"
#define CFG_FAST_ENC  "enable_fast_enc"
#define CFG_ENABLE_SMART  "enable_smart"
#define CFG_SVC_LAYER  "svc_layer"
#define CFG_ENCODE_ROTATE "encode_rotate"
#define CFG_NORMAL_TEST_DURATION  "normal_test_duration"

#define CFG_MIRROR          "mirror"
#define CFG_COLOR2GREY      "color2grey"

#define CFG_2DNR_EN          "2dnr_en"
#define CFG_2DNR_STRENGTH_Y  "2dnr_strength_y"
#define CFG_2DNR_STRENGTH_C  "2dnr_strength_c"
#define CFG_2DNR_THRESHOLD_Y "2dnr_threshold_y"
#define CFG_2DNR_THRESHOLD_C "2dnr_threshold_c"

#define CFG_3DNR_EN                "3dnr_en"

#define CFG_ROI_NUM         "roi_num"
#define CFG_ROI_QP          "roi_qp"
#define CFG_ROI_BgFrameRateEnable       "roi_BgFrameRateEnable"
#define CFG_ROI_BgFrameRateAttenuation  "roi_BgFrameRateAttenuation"

#define CFG_IntraRefresh_BlockNum  "IntraRefresh_BlockNum"
#define CFG_ORL_NUM  "orl_num"

#define CFG_vbvBufferSize  "vbvBufferSize"
#define CFG_vbvThreshSize  "vbvThreshSize"

#define CFG_CROP_ENABLE       "crop_en"
#define CFG_CROP_RECT_X       "crop_rect_x"
#define CFG_CROP_RECT_Y       "crop_rect_y"
#define CFG_CROP_RECT_WIDTH   "crop_rect_w"
#define CFG_CROP_RECT_HEIGHT  "crop_rect_h"

#define CFG_vui_timing_info_present_flag  "vui_timing_info_present_flag"
#define CFG_Ve_Freq  "ve_freq"

#define CFG_online_en  "online_en"
#define CFG_online_share_buf_num  "online_share_buf_num"

#define CFG_WDR_EN   "wdr_en"

#define CFG_EnableVencRecreate "venc_recreate_enable"
#define CFG_DynamicVideoEncoder "dynamic_video_encoder"
#define CFG_DynamicVideoFramerate "dynamic_video_framerate"
#define CFG_DynamicVideoBitrate "dynamic_video_bitrate"
#define CFG_DynamicVideoWidth "dynamic_video_width"
#define CFG_DynamicVideoHeight "dynamic_video_height"
#define CFG_DynamicKeyFrameInterval "dynamic_key_frame_interval"
#define CFG_DynamicRcMode "dynamic_rc_mode"
#define CFG_DST_VIDEO_RECRETE_FILE_STR  "video_recreate_dst_file"
#define CFG_VencRecreateTestDuration "venc_recreate_test_duration"

#endif //#define __SAMPLE_VIRVI2VENC_CONF_H__
