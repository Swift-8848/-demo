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
#ifndef __API_H__
#define __API_H__

#if defined(__cplusplus)
extern "C"{
#endif

/*
 *	function:	write the key data to secure storage or private partition
 *	input	:	item_name	: key name
 *				buffer	 	:		key data
 *				length		:		key lenth
 *	ruturn	:	0: seccure  -1: fail
 */
int private_data_write(const char *item_name, char *buffer, int length);
int private_data_write_by_name(const char *item_name, char *buffer, int length);

/*
 *	function:	get key data from secure storage or private partition
 *	input	:	item_name	: key name
 *				buffer	 	:
 *				buffer_len	:
 * 				data_len	: key lenth  (get key lenth from private partition or secure storage)
 *	ruturn	:	0: seccure  -1: fail
 */
int private_data_read(const char *item_name, char *buffer, int buffer_len,
		  int *data_len);
int private_data_read_by_name(const char *item_name, char *buffer, int buffer_len,
		  int *data_len);

int private_data_erase_by_name(const char *item_name);

int hdcp_widevine_write(char* name, void* data, size_t len);

int hdcp_widevine_read(void* name, void* buffer, size_t buffer_size);

#include <stdint.h>
int parse_secure_storage_info(void *blob, void *parsed, size_t input_len,
			      size_t *len);

#if defined(__cplusplus)
}
#endif
#endif
