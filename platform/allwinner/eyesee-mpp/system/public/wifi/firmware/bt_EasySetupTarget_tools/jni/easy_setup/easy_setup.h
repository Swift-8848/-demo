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
#ifndef __EASY_SETUP_H__
#define __EASY_SETUP_H__

#include "common.h"

#define EASY_SETUP_STATE_DONE (5)

/* wlan security */
enum {
    WLAN_SECURITY_NONE = 0,
    WLAN_SECURITY_WEP,
    WLAN_SECURITY_WPA,
    WLAN_SECURITY_WPA2,
};

/* easy setup protocols */
enum {
    EASY_SETUP_PROTO_BCAST = 0,
    EASY_SETUP_PROTO_NEEZE,
    EASY_SETUP_PROTO_AKISS,
    EASY_SETUP_PROTO_XIAOYI,
    EASY_SETUP_PROTO_CHANGHONG,
    EASY_SETUP_PROTO_JINGDONG,
    EASY_SETUP_PROTO_JD,
    EASY_SETUP_PROTO_MAX,
};

enum {
    EASY_SETUP_STOP = 0,
    EASY_SETUP_START,
    EASY_SETUP_RESTART,
};

typedef struct {      
    uint8 enable;    /* START/STOP/RESTART easy setup */ 
    uint16 protocol_mask;  /* set parameters to which protocol */ 
    tlv_t param; /* param blocks for each protocol */
} easy_setup_param_t;

typedef struct {
    uint8          state;
    uint8          security_key[64];     /* target AP's password */
    uint8          security_key_length;  /* length of password */
    ssid_t         ap_ssid;              /* target AP's name */
    mac_t          ap_bssid;             /* target AP's mac address */
} easy_setup_result_t;

/* internal interface */
void easy_setup_get_param(uint16 proto_mask, tlv_t** pptr);
void easy_setup_set_result(uint8 protocol, void* p);

/*
 * public interface here!!!
 */

/* 
 * Set decryption key, if you have set it in sender side
 * parameter
 *   key: null-terminated key string
 * returns
 *   0: succ, -1: fail
 */
int easy_setup_set_decrypt_key(char* key);

/* enable easy setup protocols */
void easy_setup_enable_bcast(); /* broadcom bcast */
void easy_setup_enable_neeze(); /* broadcom neeze */
void easy_setup_enable_akiss(); /* wechat airkiss */
void easy_setup_enable_qqcon(); /* qq connect */
void easy_setup_enable_changhong(); /* changhong smart link */
void easy_setup_enable_jingdong(); /* changhong old smart link */
void easy_setup_enable_jd(); /* jd joylink */

/* enable protocols one time by bitmask
 * 0x0001 - bcast
 * 0x0002 - neeze
 * 0x0004 - airkiss
 * 0x0010 - changhong
 * 0x0020 - jingdong
 * 0x0040 - jd joylink
 */
void easy_setup_enable_protocols(uint16 proto_mask);

/* 
 * Start easy setup 
 * returns
 *   0: succ, -1: fail
 */
int easy_setup_start();

/* 
 * Stop easy setup 
 * returns
 *   0: succ, -1: fail
 */
int easy_setup_stop();

/*
 * Query easy setup result. This function blocks for some time (see EASY_SETUP_QUERY_TIMEOUT)
 * returns
 *   0: succ, -1: fail
 */
int easy_setup_query();

int easy_setup_iovar(int set, void* param, int size);
int easy_setup_ioctl(int cmd, int set, void* param, int size);

/* 
 * Get ssid. Call this after easy_setup_query() succeeds.
 * returns
 *   0: succ, -1: fail
 */
int easy_setup_get_ssid(char buff[], int buff_len);

/* 
 * Get password. Call this after easy_setup_query() succeeds.
 * returns
 *   0: succ, -1: fail
 */
int easy_setup_get_password(char buff[], int buff_len);

/* get protocol shot */
int easy_setup_get_protocol(uint8* protocol);

#if 0
/* 
 * Get security of configured SSID
 * returns
 *   WLAN_SCURITY_NONE: NONE
 *   WLAN_SCURITY_WEP: WEP 
 *   WLAN_SCURITY_WPA: WPA
 *   
 */
int easy_setup_get_security(void);
#endif

#endif /* __EASY_SETUP_H__ */
