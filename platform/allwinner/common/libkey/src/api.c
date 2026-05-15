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
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "log.h"
#include "api.h"
#include "private.h"
#include "secure_storage.h"

#define SEC_BLK_SIZE                        (4096)

int private_data_write(const char *item_name, char *buffer, int length)
{
	int ret;
	char buffer_bak[SEC_BLK_SIZE];

	if (!item_name || !buffer) {
		ALOGE("[private_data_write] err: item_name or buffer is null");
		return -1;
	}

	if (length > SEC_BLK_SIZE) {
		ALOGE
		    ("[private_data_write] err: key length bigger than 4KB, %d",
		     length);
		return -1;
	}
	memset(buffer_bak, 0, SEC_BLK_SIZE);
	strncpy(buffer_bak, buffer, length);

	ret = private_bare_key_support();
	if (!ret) {		/*support */
		ret = sunxi_private_store_write(item_name, buffer_bak, length);
		if (ret) {
			ALOGE("[private_data_write] :Write private data fail\n");
		} else {
			ALOGD("(private_data_write]: write data to private done\n");
		}
	}

	ret = secure_storage_support();
	if (!ret) {		/*support */
		if (sunxi_secure_storage_init() < 0) {
			ALOGE("[private_data_write]:Secure storage init fail\n");
			return -1;
		}
		if (sunxi_secure_object_write(item_name, buffer_bak, length) < 0) {
			ALOGE("[private_data_write]: Secure storage write fail\n");
			sunxi_secure_storage_exit(0);
			return -1;
		}

		if (sunxi_secure_storage_exit(0) < 0) {
			ALOGE("[private_data_write]:Secure storage exit fail\n");
			return -1;
		}
		ALOGD("[private_data_write]: write data to secure storage done\n");
	}
	return 0;
}

/*
 * Read private area firstly.
 * If the private area read fail, then try the secure storage
 */
int private_data_read(const char *item_name, char *buffer, int buffer_len,
		  int *data_len)
{
	int ret;

	ret = secure_storage_support();
	if (!ret) {		/*support */
		if (sunxi_secure_storage_init() < 0) {
			ALOGE("[private_data_read]:Secure storage init fail\n");
			goto Next;
		}
		memset(buffer, 0x0, buffer_len);
		if (sunxi_secure_object_read
		    (item_name, buffer, buffer_len, data_len) < 0) {
			ALOGE("[private_data_read]: Secure storage read fail\n");
			sunxi_secure_storage_exit(0);
			goto Next;
		}

		if (sunxi_secure_storage_exit(0) < 0) {
			ALOGE("[private_data_read]:Secure storage exit fail\n");
			goto Next;
		}

		ALOGD("[private_data_read]: read data to secure storage done\n");
		return 0;
	}

Next:
	ret = private_bare_key_support();
	if (!ret) {		/*support */
		memset(buffer, 0x0, buffer_len);
		ret = sunxi_private_store_read(item_name, buffer, buffer_len, data_len);
		if (ret < 0) {
			ALOGE("[private_data_read] :read private data fail\n");
		}

		ALOGD("[private_data_read]: read data to private done\n");
	}
	return ret;
}

int private_data_erase_by_name(const char *item_name)
{

	return sunxi_secure_object_erase_one(item_name);
}

int parse_secure_storage_info(void *blob, void *parsed, size_t input_len,
			      size_t *len)
{
	sunxi_secure_storage_info tmp_object;
	if (input_len > sizeof(tmp_object)) {
		*len = 0;
		return -1;
	}
	memcpy(&tmp_object, blob, input_len);
	*len = tmp_object.len;
	//sanity check for len
	if (tmp_object.len > sizeof(tmp_object.key_data)) {
		*len = 0;
		return -2;
	}
	memcpy(parsed, tmp_object.key_data, tmp_object.len);
	return 0;
}

/*
int hdcp_widevine_write(char* name, void* data, size_t len)
{
	if ((strlen(name) == strlen("widevine")) && (strcmp(name, "widevine") == 0)) {
		return keybox_default_process(name, data, len);
	} else if (((strlen(name) == strlen("hdcpkey")) && (strcmp(name, "hdcpkey") == 0))) {
		return hdcp_process(name, data, len);
	} else if ((strlen(name) == strlen("hdcpkeyV22")) && (strcmp(name, "hdcpkeyV22") == 0)) {
		return hdcp_process(name, data, len);
	} else {
		return -1;
	}
}

int hdcp_widevine_read(void* name, void* buffer, size_t buffer_size)
{
	if ((strlen(name) == strlen("widevine")) && (strcmp(name, "widevine") == 0)) {
		return keybox_hash_read(name,buffer,buffer_size);
	} else if  (((strlen(name) == strlen("hdcpkey")) && (strcmp(name, "hdcpkey") == 0)) ||
		((strlen(name) == strlen("hdcpkeyV22")) && (strcmp(name, "hdcpkeyV22") == 0))) {
		return hdcp_hash_read(name, buffer,buffer_size);
	} else {
		return -1;
	}
}
*/
