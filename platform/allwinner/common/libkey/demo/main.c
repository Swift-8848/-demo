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
#include "private.h"
#include "test.h"
#include "api.h"
#include "sid.h"
#include "secure_storage.h"

#define TEST_SST_INIT		(0)
#define TEST_SST_READ		(1)
#define TEST_SST_WRITE		(2)
#define TEST_SST_VERIFY		(3)
#define TEST_PRI_INIT		(4)
#define TEST_PRI_READ		(5)
#define TEST_PRI_WRITE		(6)
#define TEST_PRI_VERIFY		(7)
#define TEST_SST_REBOOT		(8)
#define TEST_PRI_REBOOT		(9)

#define HDCPKEY_BIN_LEN		380
#define SUNXI_HDCP_KEY_LEN	288

int get_data_from_file(char *file_name, char *dst)
{
	size_t read_bytes;
	FILE *file;
	long file_size;

	file = fopen(file_name, "rb");
	if (!file) {
		printf("%s file cannot be opened\n", file_name);
		return -1;
	}

	fseek(file, 0, SEEK_END);
	file_size = ftell(file);
	rewind(file);

	read_bytes = fread(dst, 1, file_size, file);
	fclose(file);

	if (read_bytes != file_size) {
		printf("expected %d bytes, got %d, get data from %s fail\n",
					(int)file_size, (int)read_bytes, file_name);
		return -1;
	}

	printf("get %ld data from %s file success\n", read_bytes, file_name);
	return (int)read_bytes;
}

void help(void)
{
	printf("-w <name> <data>: write key to sst and private\n");
	printf("-r <name> <data>: read key from sst or private\n");
	printf("-t 0: write some key to secure storage\n");
	printf("-t 1: repetitve read + verify some key from secure storage\n");
	printf("-t 2: repetitve write + verify some key from secure storage\n");
	printf("-t 3: verify some key from secure storage\n");
	printf("-t 4: write some key to private\n");
	printf("-t 5: repetitve read + verify some key from private\n");
	printf("-t 6: repetitve write + verify some key from private\n");
	printf("-t 7: verify some key from private\n");
	printf("-l  : list\n");
	printf("-d  : printf hex\n");
	printf("-h  : help\n");
}

int main(int argc, char **argv)
{
	char buf[256], hdcpkey_file_data[HDCPKEY_BIN_LEN], encrypt_hdcp_key[SUNXI_HDCP_KEY_LEN];
	int ret, retLen;
	sunxi_secure_storage_info secure_object;

	if (argc < 2) {
		goto error;
	}
	if (!strncmp(argv[1], "-r", 2)) {
		if (argv[2]) {	/* api read */
			ret = private_data_read(argv[2], buf, 256, &retLen);
			if (ret < 0) {
				printf("[api] Read %s fail\n", argv[2]);
			} else {
				printf("[api] %s = %s\n", argv[2], buf);
			}

			ret = secure_storage_support();
			if (!ret) {	/*support */
				if (sunxi_secure_storage_init() == 0) {
					memset(buf, 0x0, 256);
					ret =
					    sunxi_secure_object_read(argv[2],
								     buf, 256,
								     &retLen);
					if (ret < 0) {
						printf("[sst] Read %s fail\n",
						       argv[2]);
					} else {
						printf("[sst] %s = %s\n",
						       argv[2], buf);
					}

					if (sunxi_secure_storage_exit(0) < 0) {
						printf
						    ("Secure storage exit fail\n");
						return -1;
					}
				}
			}
			/* private read */
			ret = private_bare_key_support();
			if (!ret) {	/* support */
				memset(buf, 0x0, 256);
				ret =
				    sunxi_private_store_read(argv[2], buf, 256,
							     &retLen);
				if (ret < 0) {
					printf("[pri] Read %s fail\n", argv[2]);
				} else {
					printf("[pri] %s = %s\n", argv[2], buf);
				}
			}
		}
	} else if (!strncmp(argv[1], "-w", 2)) {
		if (argv[2] && argv[3]) {
			if ((strlen(argv[2]) == strlen("hdcpkey")) &&
					(strcmp(argv[2], "hdcpkey") == 0) &&
					!secure_storage_support()) {
				ret = get_data_from_file(argv[3], hdcpkey_file_data);
				if (ret < 0)
					return ret;

				ret = sunxi_deal_hdcpkey(hdcpkey_file_data, encrypt_hdcp_key, ret);
				if (ret)
					return ret;

				ret = sunxi_secure_storage_init();
				if (ret) {
					printf("secure storage init failed\n");
					return ret;
				}

				ret = sunxi_secure_object_down("hdcpkey", encrypt_hdcp_key,
								SUNXI_HDCP_KEY_LEN, 1, 0);
				if (ret < 0) {
					printf("Write hdcpkey fail\n");
					return ret;
				}

				ret = sunxi_secure_object_up("hdcpkey", (void *)&secure_object, sizeof(secure_object));
				if (ret < 0) {
					printf("[sst] Read hdcpkey fail\n");
					return ret;
				}

				ret = sunxi_secure_storage_exit(0);
				if (ret) {
					printf("Secure storage exit fail\n");
					return ret;
				}

				ret = sunxi_install_hdcpkey(secure_object.key_data);
				if (ret)
					return ret;
			} else {
				ret =
				    private_data_write(argv[2], argv[3],
						   strnlen(argv[3], 128));
				if (ret < 0) {
					printf("Write %s fail\n", argv[2]);
					goto error;
				}
			}
		}
	} else if (!strncmp(argv[1], "-t", 2)) {
		int mode = 0;
		if (!argv[2]) {
			printf("error: <cmd> -t <num>\n");
			goto error;
		}

		mode = atoi(argv[2]);
		printf("test mode = %d\n", mode);
		switch (mode) {
		case TEST_SST_INIT:
			test_sst_init();
			break;
		case TEST_SST_READ:
			test_sst_read();
			break;
		case TEST_SST_WRITE:
			test_sst_write();
			break;
		case TEST_SST_VERIFY:
			test_sst_verify();
			break;
		case TEST_PRI_INIT:
			test_private_init();
			break;
		case TEST_PRI_READ:
			test_private_read();
			break;
		case TEST_PRI_WRITE:
			test_private_write();
			break;
		case TEST_PRI_VERIFY:
			test_private_verify();
			break;
		case TEST_SST_REBOOT:
			if (!test_sst_verify()) {
				system("reboot");
			}
			break;
		case TEST_PRI_REBOOT:
			if (!test_private_verify()) {
				system("reboot");
			}
			break;
		default:
			printf("error: no test item\n");
		}
		printf("test done\n");
	} else if (!strncmp(argv[1], "-e", 2)) {
		int mode = 0;
		if (!argv[2]) {
			printf("error: <cmd> -e <num>\n");
			goto error;
		}

		mode = atoi(argv[2]);
		printf("test mode = %d\n", mode);
		switch (mode) {
		case 0:
			if (!secure_storage_support())
				sunxi_secure_object_erase();
			break;
		case 1:
			if (!private_bare_key_support())
				sunxi_private_store_erase();
			break;
		default:
			;
		}
	} else if (!strncmp(argv[1], "-E", 2)) {
		if (!secure_storage_support())
			private_data_erase_by_name(argv[2]);
	} else if (!strncmp(argv[1], "-d", 2)) {
		printf("no support\n");
	} else if (!strncmp(argv[1], "-l", 2)) {
		if (!secure_storage_support())
			sunxi_secure_object_list();
		if (!private_bare_key_support())
			sunxi_private_store_list();
	} else if (!strncmp(argv[1], "-h", 2)) {
		help();
	}
	return 0;

error:
	printf("-----------------------\n");
	printf("----  Test fail  ------\n");
	printf("----  Test fail  ------\n");
	printf("----  Test fail  ------\n");
	printf("-----------------------\n");

	return -1;

}
