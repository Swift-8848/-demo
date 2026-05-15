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

#ifndef _SAMPLE_VIRVI_CONFIG_H_
#define _SAMPLE_VIRVI_CONFIG_H_

#define DEFAULT_SAMPLE_VIRVI_CONF_PATH      "/home/sample_virvi.conf"

#define SAMPLE_VirVi_Auto_Test_Count        "auto_test_count"
#define SAMPLE_VirVi_Get_Frame_Count        "get_frame_count"
#define SAMPLE_VirVi_Dev_Num                "dev_num"
#define SAMPLE_VirVi_ISP_Dev_Num            "isp_dev_num"
#define SAMPLE_VirVi_Pic_Width              "pic_width"
#define SAMPLE_VirVi_Pic_Height             "pic_height"
#define SAMPLE_VirVi_Frame_Rate             "frame_rate"
#define SAMPLE_VirVi_Pic_Format             "pic_format"
#define SAMPLE_VirVi_COLOR_SPACE            "color_space"
#define SAMPLE_VirVi_Enable_WDR             "enable_wdr_mode"
#define SAMPLE_VirVi_ViDropFrmCnt           "drop_frm_num"
#define SAMPLE_VirVi_ViTdmSpeedDownEn       "tdm_spdn_en"
#define SAMPLE_VirVi_ViTdmTxValidNum        "tdm_tx_vaild_num"
#define SAMPLE_VirVi_ViTdmTxInvalidNum      "tdm_tx_invaild_num"
#define SAMPLE_VirVi_ViTdmTxValidNumOffset  "tdm_tx_valid_num_offset"
#define SAMPLE_VirVi_ViStitchMode           "stitch_mode"
#define SAMPLE_VirVi_ViDmaOverlayEn         "dma_overlay_en"
#define SAMPLE_VirVi_ViDmaOverlayWidth      "dma_overlay_width"
#define SAMPLE_VirVi_ViDmaOverlayHeight     "dma_overlay_height"
#define SAMPLE_VirVi_ISP_TEST_ENABLE        "isp_test_enable"
#define SAMPLE_VirVi_ISP_TEST_IntrervMs     "isp_test_interv_ms"
#define SAMPLE_VirVi_DETECT_MIPI_ENABLE     "detect_mipi_desk_en"
#define SAMPLE_VirVi_DETECT_MIPI_IntrervMs  "detect_mipi_interv_ms"
#define SAMPLE_VirVi_DETECT_MIPI_CHANNEL    "detect_mipi_channel"
#define SAMPLE_VirVi_ViDmaMergeScalerEn     "dma_merge_scaler_en"
#define SAMPLE_VirVi_ViSclaerSensorAWidth   "sensorA_width"
#define SAMPLE_VirVi_ViSclaerSensorAHeight  "sensorA_height"
#define SAMPLE_VirVi_ViSclaerSensorBWidth   "sensorB_width"
#define SAMPLE_VirVi_ViSclaerSensorBHeight  "sensorB_height"
#define SAMPLE_VirVi_ViSyncCtrlEnable       "vi_sync_ctrl_enable"
#define SAMPLE_VirVi_BkFdMergeEn            "bk_fd_merge_en"
#define SAMPLE_VirVi_BkFdMergeTriglevel     "bk_fd_merge_triglevel"
#define SAMPLE_VirVi_BkFdMergeChSel         "bk_fd_merge_mrg_chsel"

#define SAMPLE_VirVi_SavePicDev             "save_pic_dev"
#define SAMPLE_VirVi_YuvFrameCount          "yuv_frm_count"
#define SAMPLE_VirVi_YuvFilePath            "yuv_file"

#define SAMPLE_VirVi_RawStoreCount          "raw_store_count"
#define SAMPLE_VirVi_RawStoreInterval       "raw_store_interval"
#define SAMPLE_VirVi_StoreDir               "store_dir"

#define SAMPLE_VirVi_Test_Duration          "test_duration"
#define SAMPLE_VirVi_SavePicBufferNum       "save_pic_buffer_num"
#define SAMPLE_VirVi_SavePicBufferLen       "save_pic_buffer_len"

#endif  /* _SAMPLE_VIRVI_CONFIG_H_ */
