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
#ifndef _SAMPLE_CODECPARALLEL_CONFIG_H_
#define _SAMPLE_CODECPARALLEL_CONFIG_H_

/* common configure */
#define SAMPLE_CODECPARALLEL_KEY_TEST_DURATION                      "test_duration"
#define SAMPLE_CODECPARALLEL_KEY_FILE_DURATION                      "file_duration"

/* record configure */
#define SAMPLE_CODECPARALLEL_KEY_RECORD_ENABLE                      "record_enable"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIPP_ID                     "record_vipp_id"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_ONLINE_EN                   "record_online_en"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_ONLINE_SHARE_BUF_NUM        "record_online_share_buf_num"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIPP_BUF_NUM                "record_vipp_buf_num"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_PIXFORMAT             "record_vipp_pixformat"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIPP_CAPTURE_WIDTH          "record_vipp_capture_width"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIPP_CAPTURE_HEIGHT         "record_vipp_capture_height"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIPP_FRAME_RATE             "record_vipp_frame_rate"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_DEST_FILE_STR               "record_dest_file"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_FILE_FORMAT           "record_video_file_format"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_FRAME_RATE            "record_video_frame_rate"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_BITRATE               "record_video_bitrate"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_WIDTH                 "record_video_width"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_HEIGHT                "record_video_heigth"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_ENCODER_TYPE          "record_video_encoder_type"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_VIDEO_RATE_CTRL_MODE        "record_video_rc_mode"

/* record sub configure */
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_ENABLE                  "record_sub_enable"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIPP_ID                 "record_sub_vipp_id"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIPP_BUF_NUM            "record_sub_vipp_buf_num"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_PIXFORMAT         "record_sub_vipp_pixformat"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIPP_CAPTURE_WIDTH      "record_sub_vipp_capture_width"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIPP_CAPTURE_HEIGHT     "record_sub_vipp_capture_height"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIPP_FRAME_RATE         "record_sub_vipp_frame_rate"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_DEST_FILE_STR           "record_sub_dest_file"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_FILE_FORMAT       "record_sub_video_file_format"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_FRAME_RATE        "record_sub_video_frame_rate"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_BITRATE           "record_sub_video_bitrate"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_WIDTH             "record_sub_video_width"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_HEIGHT            "record_sub_video_heigth"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_ENCODER_TYPE      "record_sub_video_encoder_type"
#define SAMPLE_CODECPARALLEL_KEY_RECORD_SUB_VIDEO_RATE_CTRL_MODE    "record_sub_video_rc_mode"

/* preview configure */
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_ENABLE                     "preview_enable"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VIPP_ID                    "preview_vipp_id"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VIPP_FORMAT                "preview_vipp_format"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VIPP_CAPTURE_WIDTH         "preview_vipp_capture_width"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VIPP_CAPTURE_HEIGHT        "preview_vipp_capture_height"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VIPP_FRAME_RATE            "preview_vipp_frame_rate"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_DEV_ID                  "preview_vo_dev_id"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_DISPLAY_X               "preview_vo_display_x"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_DISPLAY_Y               "preview_vo_display_y"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_DISPLAY_WIDTH           "preview_vo_display_width"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_DISPLAY_HEIGHT          "preview_vo_display_height"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_LAYER_NUM               "preview_vo_layer_num"
#define SAMPLE_CODECPARALLEL_KEY_PREVIEW_VO_DISP_TYPE               "preview_vo_disp_type"

/* play configure */
#define SAMPLE_CODECPARALLEL_KEY_PLAY_ENABLE                        "play_enable"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_SRC_FILE_STR                  "play_src_file"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_DEV_ID                     "play_vo_dev_id"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_DISPLAY_X                  "play_vo_display_x"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_DISPLAY_Y                  "play_vo_display_y"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_DISPLAY_WIDTH              "play_vo_display_width"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_DISPLAY_HEIGHT             "play_vo_display_height"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_LAYER_NUM                  "play_vo_layer_num"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VO_DISP_TYPE                  "play_vo_disp_type"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VDEC_DST_FILE_STR             "play_vdec_dst_file"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VDEC_SAVE_FRAME_INTERVAL      "play_vdec_save_frame_interval"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VDEC_FRAME_NUM_IN_FILE        "play_vdec_frame_num_in_file"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VDEC_BUF_SIZE                 "play_vdec_buf_size"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_VDEC_EXTRA_FRAME_NUM          "play_vdec_extra_frame_num"
#define SAMPLE_CODECPARALLEL_KEY_PLAY_LOOP_ENABLE                   "play_loop_enable"

#endif  /* _SAMPLE_CODECPARALLEL_CONFIG_H_ */

