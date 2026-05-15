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

#ifndef  __toc_v2_h
#define  __toc_v2_h


#include "spare_head.h"

#define  TOC0_MAGIC             "TOC0.GLH"
#define  TOC_MAIN_INFO_MAGIC    0x89119800

#define  SECURE_SWITCH_OTHER   0
#define  SECURE_SWITCH_NORMAL  1
#define  SECURE_NON_SECUREOS   2

//增加安全启动下，toc0的头部数据结构
typedef struct
{
	u8  name[8];	  //字符串，可以更改，没有作限制
	u32 magic;	      //必须是0x89119800
	u32 check_sum;    //整个数据的校验和，参考现在boot0做法

	u32 serial_num;   //序列号，可以更改，没有限制
	u32 status;       //可以更改，没有限制

	u32 items_nr;	  //总的项目个数，对TOC0来说，必须是2
	u32 length;	      //TOC0的长度
	u8  platform[4];  //toc_platform[0]标示启动介质
                      //0：nand；1：卡0；2：卡2；3：spinor
	u32 reserved[2];  //保留位
	u32 end;          //表示头部结构体结束，必须是0x3b45494d

}
toc0_private_head_t;

//增加安全启动下，toc1的头部数据结构
typedef struct sbrom_toc1_head_info
{
	char name[16]	;	//user can modify
	u32  magic	;	//must equal TOC_U32_MAGIC
	u32  add_sum	;

	u32  serial_num	;	//user can modify
	u32  status		;	//user can modify,such as TOC_MAIN_INFO_STATUS_ENCRYP_NOT_USED

	u32  items_nr;	//total entry number
	u32  valid_len;
	u32  reserved[5];	//reserved for future
	u32  end;
}
sbrom_toc1_head_info_t;


typedef struct sbrom_toc1_item_info
{
	char name[64];			//such as ITEM_NAME_SBROMSW_CERTIF
	u32  data_offset;
	u32  data_len;
	u32  encrypt;			//0: no aes   //1: aes
	u32  type;				//0: normal file, dont care  1: key certif  2: sign certif 3: bin file
	u32  run_addr;          //if it is a bin file, then run on this address; if not, it should be 0
	u32  index;             //if it is a bin file, this value shows the index to run; if not
	                       //if it is a certif file, it should equal to the bin file index
	                       //that they are in the same group
	                       //it should be 0 when it anyother data type
	u32  reserved[69];	   //reserved for future;
	u32  end;
}sbrom_toc1_item_info_t;


typedef struct sbrom_toc0_config
{
	unsigned char		config_vsn[4];
	unsigned int		dram_para[32];		// dram参数
	int					uart_port;		// UART控制器编号
	normal_gpio_cfg		uart_ctrl[2];		// UART控制器GPIO
	int			enable_jtag;		// JTAG使能
	normal_gpio_cfg		jtag_gpio[5];		// JTAG控制器GPIO
	normal_gpio_cfg		storage_gpio[50];	// 存储设备 GPIO信息
									// 0-23放nand，24-31存放卡0，32-39放卡2
									// 40-49存放spi
	char				storage_data[384];  // 0-159,存储nand信息；160-255,存放卡信息
	unsigned int       secure_dram_mbytes; //
	unsigned int       drm_start_mbytes;   //
	unsigned int       drm_size_mbytes;    //
	unsigned int       boot_cpu;           //
	special_gpio_cfg    a15_power_gpio;  //the gpio config is to a15 extern power enable gpio
	unsigned int       next_exe_pa;
    unsigned int       secure_without_OS;   //secure boot without semelis
    unsigned int       debug_mode;         //1:turn on printf; 0 :turn off printf
	unsigned int		res[3];				// 总共1024字节

}
sbrom_toc0_config_t;

#define ITEM_SCP_NAME             "scp"
#define ITEM_MONITOR_NAME         "monitor"
#define ITEM_UBOOT_NAME           "u-boot"

#endif     //  ifndef __toc_h

/* end of toc.h */
