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
#ifndef _SAMPLE_TAKE_PICTURE_CONFIG_H_
#define _SAMPLE_TAKE_PICTURE_CONFIG_H_

#define DEFAULT_SAMPLE_VIRVI_CONF_PATH  "/mnt/extsd/sample_takePicture.conf"

#define CFG_Dev_Num            "dev_num"
#define CFG_ISP_Dev            "isp_dev"
#define CFG_Src_Width          "src_width"
#define CFG_Src_Height         "src_height"
#define CFG_Frame_Rate         "frame_rate"
#define CFG_Src_Format         "src_format"
#define CFG_Vi_Stitch_Mode      "vi_stitch_mode"
#define CFG_Tdm_Spdn_En         "tdm_spdn_en"
#define CFG_Output_Format      "output_format"
#define CFG_COLOR_SPACE        "color_space"
#define CFG_ONLINE_MODE        "online"
#define CFG_Tdm_Spdn_Vaild     "tdm_spdn_vaild_num"
#define CFG_Tdm_Spdn_Invaild   "tdm_spdn_invaild_num"
#define CFG_Tdm_Spdn_Vaild_Offset "tdm_spdn_vaild_offset"
#define CFG_VE_FREQ            "ve_freq"

#define CFG_ViDropFrmCnt         "drop_frm_num"

#define CFG_TakePictureMode      "take_picture_mode"
#define CFG_TakePictureInterval  "take_picture_interval"
#define CFG_TakePictureNum       "take_picture_num"
#define CFG_JpegWidth            "jpeg_width"
#define CFG_JpegHeight           "jpeg_height"
#define CFG_StoreDir             "store_dir"

#define CFG_ENCODE_ROTATE        "encode_rotate"
#define CFG_MIRROR               "mirror"

#define CFG_CROP_ENABLE          "crop_en"
#define CFG_CROP_RECT_X          "crop_rect_x"
#define CFG_CROP_RECT_Y          "crop_rect_y"
#define CFG_CROP_RECT_WIDTH      "crop_rect_w"
#define CFG_CROP_RECT_HEIGHT     "crop_rect_h"

#define CFG_THUMB_WIDTH         "thumb_width"
#define CFG_THUMB_HEIGHT        "thumb_height"
#define CFG_THUMB_QUALITY       "thumb_quality"
#define CFG_THUMB_SAVE_FLAG     "thumb_save_to_file_enable"

#define CFG_EncppEnable          "encpp_enable"

#endif  /* _SAMPLE_TAKE_PICTURE_CONFIG_H_ */
