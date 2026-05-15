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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include "log.h"
#include "common.h"

#define CMDLINE_FILE_PATH   ("/proc/cmdline")

static int flash_boot_type = FLASH_TYPE_UNKNOW;

static int spliteKeyAndValue(char* str, char** key, char** value)
{
	int elocation = strcspn(str,"=");
	if (elocation < 0){
		return -1;
	}
	str[elocation] = '\0';
	*key = str;
	*value = str + elocation + 1;
	return 0;
}

static int getInfoFromCmdline(const char* key, char* value, int val_len)
{
	FILE* fp;
	char cmdline[1024];

	/* read partition info from /proc/cmdline */
	if ((fp = fopen(CMDLINE_FILE_PATH, "r")) == NULL) {
		ALOGD("can't open %s \n", CMDLINE_FILE_PATH);
		return -1;
	}
	fgets(cmdline, 1024, fp);
	fclose(fp);

	/* splite the cmdline by space */
	char* p = NULL;
	char* lkey = NULL;
	char* lvalue = NULL;
	p = strtok(cmdline, " ");
	if (!spliteKeyAndValue(p, &lkey, &lvalue)){
		if (!strcmp(lkey,key)){
			goto done;
		}
	}

	while ((p = strtok(NULL, " "))){
		if (!spliteKeyAndValue(p, &lkey, &lvalue)){
			if (!strcmp(lkey,key)){
				goto done;
			}
		}
	}

	ALOGD("No key named %s in cmdline.\n", key);
	return -1;

done:
	strncpy(value, lvalue, val_len);
	return 0;
}

int flash_type_init(void)
{
	char ctype[20];
	flash_boot_type = FLASH_TYPE_UNKNOW;

	memset(ctype, 0, 16);
	if (getInfoFromCmdline("boot_type", ctype, 10) == 0) {
		/* get type from boot_type */
		ALOGD("flash type = %s\n", ctype);
		flash_boot_type = atoi(ctype);
		if (flash_boot_type == 0 && ctype[0] != '0')
			flash_boot_type = FLASH_TYPE_UNKNOW;

		if (flash_boot_type == FLASH_TYPE_SPI_NAND)
			flash_boot_type = FLASH_TYPE_NAND;

	} else if (getInfoFromCmdline("root", ctype, 20) == 0) {
		/* get type from root */
		if (!strncmp(ctype, "/dev/nand", sizeof("/dev/nand")-1))
			flash_boot_type = FLASH_TYPE_NAND;
		else if (!strncmp(ctype, "/dev/ubi", sizeof("/dev/ubi")-1))
			flash_boot_type = FLASH_TYPE_NAND;
		else if (!strncmp(ctype, "/dev/mtdblock", sizeof("/dev/mtdblock")-1))
			flash_boot_type = FLASH_TYPE_NOR;
		else if (!strncmp(ctype, "/dev/mmcblk", sizeof("/dev/mmcblk")-1))
			flash_boot_type = FLASH_TYPE_EMMC3;
	}
	return flash_boot_type;
}

int get_flash_type(void)
{
	ALOGD("Boot type %d\n", flash_boot_type);
	return flash_boot_type;
}
