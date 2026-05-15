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
#ifndef _SAMPLE_MOTIONDETECT_CONFIG_H_
#define _SAMPLE_MOTIONDETECT_CONFIG_H_

#define SAMPLE_MOTIONDETECT_EncoderCount    "encoder_count"
#define SAMPLE_MOTIONDETECT_DevNum          "dev_num"
#define SAMPLE_MOTIONDETECT_SrcPicFormat    "src_pic_format"
#define SAMPLE_MOTIONDETECT_SrcWidth        "src_width"
#define SAMPLE_MOTIONDETECT_SrcHeight       "src_height"
#define SAMPLE_MOTIONDETECT_SrcFrameRate    "src_frame_rate"
#define SAMPLE_MOTIONDETECT_DstEncoderType  "dst_encoder_type"
#define SAMPLE_MOTIONDETECT_DstWidth        "dst_width"
#define SAMPLE_MOTIONDETECT_DstHeight       "dst_height"
#define SAMPLE_MOTIONDETECT_DstFrameRate    "dst_frame_rate"
#define SAMPLE_MOTIONDETECT_DstBitRate      "dst_bit_rate"
#define SAMPLE_MOTIONDETECT_OutputFilePath  "output_file_path"
#define SAMPLE_MOTIONDETECT_OnlineEnable    "online_en"
#define SAMPLE_MOTIONDETECT_OnlineShareBufNum  "online_share_buf_num"

#define SAMPLE_MOTIONDETECT_motionAlarm_on  "motionAlarm_on"
#define SAMPLE_MOTIONDETECT_motionAlarm_sensitivity  "motionAlarm_sensitivity"

#define SAMPLE_MOTIONDETECT_motionAlarm_support_zone  "motionAlarm_support_zone"
#define SAMPLE_MOTIONDETECT_motionAlarm_left_up_x  "motionAlarm_left_up_x"
#define SAMPLE_MOTIONDETECT_motionAlarm_left_up_y  "motionAlarm_left_up_y"
#define SAMPLE_MOTIONDETECT_motionAlarm_left_bottom_x  "motionAlarm_left_bottom_x"
#define SAMPLE_MOTIONDETECT_motionAlarm_left_bottom_y  "motionAlarm_left_bottom_y"
#define SAMPLE_MOTIONDETECT_motionAlarm_right_bottom_x  "motionAlarm_right_bottom_x"
#define SAMPLE_MOTIONDETECT_motionAlarm_right_bottom_y  "motionAlarm_right_bottom_y"
#define SAMPLE_MOTIONDETECT_motionAlarm_right_up_x  "motionAlarm_right_up_x"
#define SAMPLE_MOTIONDETECT_motionAlarm_right_up_y  "motionAlarm_right_up_y"

#define SAMPLE_MOTIONDETECT_motionAlarm_update_interval "motionAlarm_update_interval"
#define SAMPLE_MOTIONDETECT_motionAlarm_useDefaultCfgEnable "motionAlarm_useDefaultCfgEnable"
#define SAMPLE_MOTIONDETECT_motionAlarm_HorizontalRegionNum  "motionAlarm_HorizontalRegionNum"
#define SAMPLE_MOTIONDETECT_motionAlarm_VerticalRegionNum  "motionAlarm_VerticalRegionNum"

#define SAMPLE_MOTIONDETECT_motionAlarm_Threshold_High  "motionAlarm_Threshold_High"
#define SAMPLE_MOTIONDETECT_motionAlarm_Threshold_MediumHigh  "motionAlarm_Threshold_MediumHigh"
#define SAMPLE_MOTIONDETECT_motionAlarm_Threshold_Default  "motionAlarm_Threshold_Default"
#define SAMPLE_MOTIONDETECT_motionAlarm_Threshold_MediumLow  "motionAlarm_Threshold_MediumLow"
#define SAMPLE_MOTIONDETECT_motionAlarm_Threshold_Low  "motionAlarm_Threshold_Low"

#endif  /* _SAMPLE_MOTIONDETECT_CONFIG_H_ */

