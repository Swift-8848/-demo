/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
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
#include "mac.h"
#include "log.h"
#include <time.h>
#include "wifimg.h"

static char *g_uuid;

static void fill_random_bytes(int8_t *buf, size_t len)
{
	srand((unsigned int)time(NULL));

	for (size_t i = 0; i < len; ++i) {
		buf[i] = (unsigned char)rand();
	}
}

static char *generate_uuid(void)
{
#if 0
	int8_t uuid[16];

	fill_random_bytes(uuid, sizeof(uuid));

	uuid[6] = (uuid[6] & 0x0F) | 0x40;    // 版本 4
	uuid[8] = (uuid[8] & 0x3F) | 0x80;    // 变体 1

	static char uuid_str[37] = {0};
	snprintf(uuid_str, sizeof(uuid_str),
			"%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
			uuid[0], uuid[1], uuid[2], uuid[3],
			uuid[4], uuid[5], uuid[6], uuid[7],
			uuid[8], uuid[9], uuid[10], uuid[11],
			uuid[12], uuid[13], uuid[14], uuid[15]);

	CHATBOX_INFO("generate_uuid: %s\n", uuid_str);

	return uuid_str;
#endif
	return UUID;
}

char *get_uuid(void)
{
	if (g_uuid == NULL) {
		g_uuid = generate_uuid();
	}

	return g_uuid;
}

static void uint8tochar(char *mac_addr_char, uint8_t *mac_addr_uint8)
{
	sprintf(mac_addr_char,"%02x:%02x:%02x:%02x:%02x:%02x",
									(unsigned char)mac_addr_uint8[0],
									(unsigned char)mac_addr_uint8[1],
									(unsigned char)mac_addr_uint8[2],
									(unsigned char)mac_addr_uint8[3],
									(unsigned char)mac_addr_uint8[4],
									(unsigned char)mac_addr_uint8[5]);
	mac_addr_char[17] = '\0';
}

int get_dev_mac(char *buf, int buf_len)
{
#if 1
	memcpy(buf, MAC, strlen(MAC));

	return 0;
#else
	uint8_t mac_addr[6];
	char macaddr_char[18] = {0};

	if (wifi_get_mac(NULL, mac_addr) == WMG_STATUS_SUCCESS) {
		uint8tochar(macaddr_char, mac_addr);

		if (strlen(macaddr_char) + 1 <= buf_len) {
			strcpy(buf, macaddr_char);
			return 0;
		} else {
			return -1;
		}
	}

	return -1;
#endif
}
