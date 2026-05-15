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
#ifndef __SAMPLE_VENC_COMMON_H__
#define __SAMPLE_VENC_COMMON_H__

#define VENC_CFG_SRC_FILE_STR          "src_file"
#define VENC_CFG_SRC_WIDTH             "src_width"
#define VENC_CFG_SRC_HEIGHT            "src_height"
#define VENC_CFG_DST_FILE_STR          "dst_file"
#define VENC_CFG_DST_WIDTH             "dst_width"
#define VENC_CFG_DST_HEIGHT            "dst_height"

#define VENC_CFG_SRC_PIXFMT            "src_pixfmt"
#define VENC_CFG_COLOR_SPACE           "color_space"
#define VENC_CFG_ENCODER               "encoder"
#define VENC_CFG_PROFILE               "profile"
#define VENC_CFG_FRAMERATE             "framerate"
#define VENC_CFG_BITRATE               "bitrate"
#define VENC_CFG_ROTATE                "rotate"

#define VENC_CFG_RC_MODE               "rc_mode"
#define VENC_CFG_GOP_MODE              "gop_mode"
#define VENC_CFG_GOP_SIZE              "gop_size"
#define VENC_CFG_PRODUCT_MODE          "product_mode"
//#define VENC_CFG_SENSOR_TYPE           "sensor_type"
#define VENC_CFG_KEY_FRAME_INTERVAL    "key_frame_interval"

#define VENC_CFG_INIT_QP               "init_qp"
#define VENC_CFG_MIN_I_QP              "min_i_qp"
#define VENC_CFG_MAX_I_QP              "max_i_qp"
#define VENC_CFG_MIN_P_QP              "min_p_qp"
#define VENC_CFG_MAX_P_QP              "max_p_qp"
#define VENC_CFG_I_QP                  "i_qp"
#define VENC_CFG_P_QP                  "p_qp"
#define VENC_CFG_MOVING_TH             "moving_th"
#define VENC_CFG_QUALITY               "quality"
#define VENC_CFG_P_BITS_COEF           "p_bits_coef"
#define VENC_CFG_I_BITS_COEF           "i_bits_coef"

#define VENC_CFG_TEST_DURATION         "test_duration"
#define VENC_CFG_FRONT_CUT_FRAME_NUM   "front_cut_frame_num"
#define VENC_CFG_BACK_CUT_FRAME_NUM    "back_cut_frame_num"
#define VENC_CFG_READ_FRAME_NUM        "read_frame_num"

#endif //__SAMPLE_VENC_COMMON_H__
