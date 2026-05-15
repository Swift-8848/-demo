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
#ifndef __SAMPLE_VIRVI2VENCSYNC_CONF_H__
#define __SAMPLE_VIRVI2VENCSYNC_CONF_H__

#define CFG_VIPP_DEV_ID         "vipp_id"
#define CFG_SRC_WIDTH           "src_width"
#define CFG_SRC_HEIGHT          "src_height"
#define CFG_DST_VI_BUFFER_NUM   "vi_buffer_num"
#define CFG_SRC_PIXFMT          "src_pixfmt"
#define CFG_COLOR_SPACE         "color_space"
#define CFG_DROP_FRAME_NUM      "drop_frm_num"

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

#define CFG_online_en  "online_en"
#define CFG_online_share_buf_num  "online_share_buf_num"

#define CFG_EncppEnable "encpp_enable"
#define CFG_IspAndVeLinkageEnable       "isp_ve_linkage_enable"

#define CFG_TEST_DURATION  "test_duration"

#endif //#define __SAMPLE_VIRVI2VENCSYNC_CONF_H__
