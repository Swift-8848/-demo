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
/*
 * =============================================================================
 *
 *       Filename:  decode.h
 *
 *    Description:
 *
 *     Created on:  2016年11月21日
 *
 *     Created by:  liuyitong
 *
 * =============================================================================
 */

#ifndef __DECODE__
#define __DECODE__

typedef enum{
	XRSC_STATUS_SEARCHING,
	XRSC_STATUS_SRC_LOCKED,
	XRSC_STATUS_COMPLETE
} xrsc_status_t;

struct ssidpwd_complete{
	u8 *ssid ;
	u8 *pwd ;
	int ssid_size ;
	int pwd_size ;
	int round_num;
};

struct ssid_pwd{
	u8 *ssid ;
	u8 *pwd ;
	int ssid_size ;
	int pwd_size ;
	int ssid_right ;
	int pwd_right ;
};

struct lead_info{
	int channel ;
	int ssidpwd_size ;
	int pwd_size ;
	int round_num ;

	int packet_sum ;
	int lead_complete ;
	int packet_count ;
	u8 *count_pkt ;

	u8 *ssidpwd_data ;
	u8 *source_mac ;
};

void printADDR(char *name, u8 *data, int level);
void set_status(xrsc_status_t status);
xrsc_status_t get_status(void);
int packet_filter(u8 * packet, struct lead_info* lead_code);
int check_leadcode(struct lead_info *lead_code);
void locked_sourcemac (u8 *source_mac, struct lead_info *lead_code);
int get_leadcode(u8 *packet, struct lead_info *lead_code);
struct ssid_pwd *p_ssid_pwd_data(void);
struct lead_info *p_lead_code(void);
int packet_deoced (u8 *packet, struct lead_info *lead_code);
int get_channel(void);
int packet_deoced (u8 *packet, struct lead_info *lead_code);
struct ssidpwd_complete *p_ssidpwd_complete_(void);
void restart_packet_decoed(struct lead_info *lead_code , struct ssid_pwd *ssid_pwd_data);

#endif //__DECODE__
