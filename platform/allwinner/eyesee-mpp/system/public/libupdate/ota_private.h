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

#ifndef __OTA_PRIVATE_H____
#define __OTA_PRIVATE_H____

#include "sunxi_mbr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UPDATE_FILE_PATH            "/mnt/extsd/sun8iw12p1_linux_v5s_pro_lpddr3_uart0_limate.img"
#define UPDATE_FILE_PATH_NAND         "/home/sun8iw12p1_linux_dvb_uart0.img"
// #define UPDATE_FILE_PATH_NAND           "/mnt/udisk/sun8iw12p1_linux_dvb_uart0.img"

typedef struct
{
    int uboot_flag;
    int kernel_flag;
    int rootfs_flag;
    int boot_logo_flag;
    int env_flag;
    int data_flag;
    int private_flag;
    int misc_flag;
    int nor_flag;
    int nand_flag;
}ota_update_part_flg;

int ota_open_firmware(char *name);
int ota_get_partition_info(sunxi_download_info  *dl_map);

int ota_read_mbr(void  *img_mbr, ota_update_part_flg ota_partition_flag);
int ota_write_mbr(void  *img_mbr, unsigned int mbr_size, ota_update_part_flg ota_partition_flag);

int ota_update_normal_part(sunxi_download_info *dl_map, ota_update_part_flg ota_partition_flag);
int ota_update_normal_part_nand(sunxi_download_info *dl_map, ota_update_part_flg ota_partition_flag);
int ota_update_uboot(ota_update_part_flg ota_partition_flag);
int ota_update_uboot_nand(ota_update_part_flg ota_partition_flag);
int ota_update_boot0(ota_update_part_flg ota_partition_flag);
int ota_update_boot0_nand(ota_update_part_flg ota_partition_flag);

int ota_main(char *image_path, ota_update_part_flg ota_partition_flag);

#ifdef __cplusplus
}
#endif
#endif //__OTA_PRIVATE_H____
