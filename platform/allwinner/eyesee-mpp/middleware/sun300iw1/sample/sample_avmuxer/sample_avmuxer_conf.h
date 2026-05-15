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
#ifndef _SAMPLE_AVMUXER_CONF_H_
#define _SAMPLE_AVMUXER_CONF_H_

#define SAMPLE_AVMUXER_ONLINE_EN            "online_en"
#define SAMPLE_AVMUXER_ONLINE_SHARE_BUF_NUM "online_share_buf_num"
#define SAMPLE_AVMUXER_VIPP_ID              "vipp_id"
#define SAMPLE_AVMUXER_WDR_EN               "wdr_en"
#define SAMPLE_AVMUXER_VI_DROP_FRM_NUM      "vi_drop_frm_num"
#define SAMPLE_AVMUXER_VENC_DROP_FRM_NUM    "venc_drop_frm_num"
#define SAMPLE_AVMUXER_SRC_WIDTH            "src_width"
#define SAMPLE_AVMUXER_SRC_HEIGHT           "src_height"
#define SAMPLE_AVMUXER_SRC_FRAMERATE        "src_framerate"
#define SAMPLE_AVMUXER_VI_BUFFER_NUM        "vi_buffer_num"
#define SAMPLE_AVMUXER_SRC_PIXFMT           "src_pixfmt"
#define SAMPLE_AVMUXER_COLOR_SPACE          "color_space"
#define SAMPLE_AVMUXER_VENC_CH_ID           "venc_ch_id"
#define SAMPLE_AVMUXER_VIDEO_DST_FILE       "video_dst_file"
#define SAMPLE_AVMUXER_ADD_REPAIR_INFO      "add_repair_info"
#define SAMPLE_AVMUXER_FRMSTAG_BACKUP_INTERVAL "frmsTag_backup_interval"
#define SAMPLE_AVMUXER_DST_FILE_MAX_CNT     "dst_file_max_cnt"
#define SAMPLE_AVMUXER_VIDEO_DURATION       "video_duration"
#define SAMPLE_AVMUXER_VIDEO_FRAMERATE      "video_framerate"
#define SAMPLE_AVMUXER_VIDEO_BITRATE        "video_bitrate"
#define SAMPLE_AVMUXER_VIDEO_WIDTH          "video_width"
#define SAMPLE_AVMUXER_VIDEO_HEIGHT         "video_height"
#define SAMPLE_AVMUXER_VIDEO_ENCODER        "video_encoder"
#define SAMPLE_AVMUXER_PROFILE              "profile"
#define SAMPLE_AVMUXER_VE_REF_LBC_MODE      "ve_ref_lbc_mode"
#define SAMPLE_AVMUXER_PRODUCT_MODE         "product_mode"
#define SAMPLE_AVMUXER_KEY_FRAME_INTERVAL   "key_frame_interval"
#define SAMPLE_AVMUXER_VBR_OPT_EN           "vbr_opt_en"
#define SAMPLE_AVMUXER_RC_MODE              "rc_mode"
#define SAMPLE_AVMUXER_GOP_MODE             "gop_mode"
#define SAMPLE_AVMUXER_GOP_SIZE             "gop_size"
#define SAMPLE_AVMUXER_VBVBUFFERSIZE        "vbvBufferSize"
#define SAMPLE_AVMUXER_VBVTHRESHSIZE        "vbvThreshSize"
#define SAMPLE_AVMUXER_CROP_EN              "crop_en"
#define SAMPLE_AVMUXER_CROP_RECT_X          "crop_rect_x"
#define SAMPLE_AVMUXER_CROP_RECT_Y          "crop_rect_y"
#define SAMPLE_AVMUXER_CROP_RECT_W          "crop_rect_w"
#define SAMPLE_AVMUXER_CROP_RECT_H          "crop_rect_h"
#define SAMPLE_AVMUXER_VUI_TIMING_INFO_PRESENT_FLAG "vui_timing_info_present_flag"
#define SAMPLE_AVMUXER_ENCPP_ENABLE         "encpp_enable"
#define SAMPLE_AVMUXER_ISP_VE_LINKAGE_ENABLE "isp_ve_linkage_enable"
#define SAMPLE_AVMUXER_VE_REC_REF_BUF_REDUCE_ENABLE "ve_rec_ref_buf_reduce_enable"
#define SAMPLE_AVMUXER_SEI_ENABLE           "sei_enable"
#define SAMPLE_AVMUXER_SEI_DATA_ISP         "sei_data_isp"
#define SAMPLE_AVMUXER_SEI_DATA_VIPP        "sei_data_vipp"
#define SAMPLE_AVMUXER_SEI_DATA_VENC        "sei_data_venc"
#define SAMPLE_AVMUXER_SEI_FRAME_INTERVAL_ISPLEVEL1 "sei_frame_interval_ispLevel1"
#define SAMPLE_AVMUXER_SEI_FRAME_INTERVAL_ISPLEVEL2 "sei_frame_interval_ispLevel2"
#define SAMPLE_AVMUXER_SEI_FRAME_INTERVAL_ISPLEVEL3 "sei_frame_interval_ispLevel3"
#define SAMPLE_AVMUXER_SEI_FRAME_INTERVAL_VIPP      "sei_frame_interval_vipp"
#define SAMPLE_AVMUXER_SEI_FRAME_INTERVAL_VENCLEVEL1 "sei_frame_interval_vencLevel1"
#define SAMPLE_AVMUXER_SEI_FRAME_INTERVAL_VENCLEVEL2 "sei_frame_interval_vencLevel2"
#define SAMPLE_AVMUXER_PCM_CHN_CNT          "pcm_chn_cnt"
#define SAMPLE_AVMUXER_PCM_BIT_WIDTH        "pcm_bit_width"
#define SAMPLE_AVMUXER_PCM_SAMPLE_RATE      "pcm_sample_rate"
#define SAMPLE_AVMUXER_AI_VOLUME            "ai_volume"
#define SAMPLE_AVMUXER_AEC_EN               "aec_en"
#define SAMPLE_AVMUXER_AEC_NLP_MODE         "aec_nlp_mode"
#define SAMPLE_AVMUXER_ANS_EN               "ans_en"
#define SAMPLE_AVMUXER_ANS_MODE             "ans_mode"
#define SAMPLE_AVMUXER_AGC_EN               "agc_en"
#define SAMPLE_AVMUXER_AGC_TARGET_DB        "agc_target_db"
#define SAMPLE_AVMUXER_AGC_MAX_GAIN_DB      "agc_max_gain_db"
#define SAMPLE_AVMUXER_AUDIO_CODEC_TYPE     "audio_codec_type"
#define SAMPLE_AVMUXER_BITRATE              "bitRate"
#define SAMPLE_AVMUXER_TEST_DURATION        "test_duration"

#endif  /* _SAMPLE_AVMUXER_CONF_H_ */

