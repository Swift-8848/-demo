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
#ifndef _DEMO_CODEC_PARALLEL_CONFIG_H_
#define _DEMO_CODEC_PARALLEL_CONFIG_H_

/* common configure */
#define DEMO_CODEC_PARALLEL_TEST_DURATION                      "test_duration"

/* record configure */
#define DEMO_CODEC_PARALLEL_RECORD_ENABLE                      "record_enable"
#define DEMO_CODEC_PARALLEL_RECORD_VIPP_ID                     "record_vipp_id"
#define DEMO_CODEC_PARALLEL_RECORD_ONLINE_EN                   "record_online_en"
#define DEMO_CODEC_PARALLEL_RECORD_ONLINE_SHARE_BUF_NUM        "record_online_share_buf_num"
#define DEMO_CODEC_PARALLEL_RECORD_VIPP_BUF_NUM                "record_vipp_buf_num"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_PIXFORMAT             "record_vipp_pixformat"
#define DEMO_CODEC_PARALLEL_RECORD_VIPP_CAPTURE_WIDTH          "record_vipp_capture_width"
#define DEMO_CODEC_PARALLEL_RECORD_VIPP_CAPTURE_HEIGHT         "record_vipp_capture_height"
#define DEMO_CODEC_PARALLEL_RECORD_VIPP_FRAME_RATE             "record_vipp_frame_rate"
#define DEMO_CODEC_PARALLEL_RECORD_DEST_FILE_STR               "record_dest_file"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_FRAME_RATE            "record_video_frame_rate"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_BITRATE               "record_video_bitrate"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_WIDTH                 "record_video_width"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_HEIGHT                "record_video_heigth"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_ENCODER_TYPE          "record_video_encoder_type"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_RATE_CTRL_MODE        "record_video_rc_mode"
#define DEMO_CODEC_PARALLEL_RECORD_VIDEO_DURATION              "record_video_duration"

/* record sub configure */
#define DEMO_CODEC_PARALLEL_RECORD_SUB_ENABLE                  "record_sub_enable"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIPP_ID                 "record_sub_vipp_id"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIPP_BUF_NUM            "record_sub_vipp_buf_num"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_PIXFORMAT         "record_sub_vipp_pixformat"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIPP_CAPTURE_WIDTH      "record_sub_vipp_capture_width"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIPP_CAPTURE_HEIGHT     "record_sub_vipp_capture_height"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIPP_FRAME_RATE         "record_sub_vipp_frame_rate"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_DEST_FILE_STR           "record_sub_dest_file"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_FRAME_RATE        "record_sub_video_frame_rate"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_BITRATE           "record_sub_video_bitrate"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_WIDTH             "record_sub_video_width"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_HEIGHT            "record_sub_video_heigth"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_ENCODER_TYPE      "record_sub_video_encoder_type"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_RATE_CTRL_MODE    "record_sub_video_rc_mode"
#define DEMO_CODEC_PARALLEL_RECORD_SUB_VIDEO_DURATION          "record_sub_video_duration"

/* play configure */
#define DEMO_CODEC_PARALLEL_PLAY_ENABLE                        "play_enable"
#define DEMO_CODEC_PARALLEL_PLAY_VIDEO_DECODER_TYPE            "play_video_decoder_type"
#define DEMO_CODEC_PARALLEL_PLAY_SRC_FILE_STR                  "play_src_file"
#define DEMO_CODEC_PARALLEL_PLAY_SRC_LEN_FILE_STR              "play_src_len_file"
#define DEMO_CODEC_PARALLEL_PLAY_FRAME_RATE                    "play_frame_rate"
#define DEMO_CODEC_PARALLEL_PLAY_VDEC_OUTPUT_WIDTH             "play_vdec_width"
#define DEMO_CODEC_PARALLEL_PLAY_VDEC_OUTPUT_HEIGHT            "play_vdec_height"
#define DEMO_CODEC_PARALLEL_PLAY_VDEC_BUF_SIZE                 "play_vdec_buf_size"
#define DEMO_CODEC_PARALLEL_PLAY_VIDEO_PIXFORMAT               "play_vdec_pixformat"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DISPLAY_OR_SAVE            "play_vo_display_or_save"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DEV_ID                     "play_vo_dev_id"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DISPLAY_X                  "play_vo_display_x"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DISPLAY_Y                  "play_vo_display_y"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DISPLAY_WIDTH              "play_vo_display_width"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DISPLAY_HEIGHT             "play_vo_display_height"
#define DEMO_CODEC_PARALLEL_PLAY_VO_LAYER_NUM                  "play_vo_layer_num"
#define DEMO_CODEC_PARALLEL_PLAY_VO_DISP_TYPE                  "play_vo_disp_type"
#define DEMO_CODEC_PARALLEL_PLAY_VO_SAVE_FILE                  "play_vo_save_file"

#endif  /* _DEMO_CODEC_PARALLEL_CONFIG_H_ */
