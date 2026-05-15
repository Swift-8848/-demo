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
#include <errno.h>

#include "amp_device.h"

#define RAW_DATA_LINE_SIZE (512 - 16)

static amp_device *rdevice;
static amp_device *wdevice;

extern raw_device_ops rpmsg_ops;
static raw_device_ops *device_ops = &rpmsg_ops;

int amp_device_read(char *data, int len)
{
	if (!rdevice)
		return -1;
	return device_ops->read(rdevice, data, len);
}

int amp_device_write(char *data, int len)
{
	if (!wdevice)
		return -1;
	return device_ops->write(wdevice, data, len);
}

int amp_device_init(void)
{
	int err = -1;

	rdevice = malloc(sizeof(amp_device));
	if (!rdevice) {
		printf("alloc read device failed!\n");
		return -ENOMEM;
	}
	memset(rdevice, 0, sizeof(amp_device));
	rdevice->ops = device_ops;
	strncpy(rdevice->name, "rpmsg", sizeof(rdevice->name));
	wdevice = rdevice;
	if (device_ops->init) {
		err = device_ops->init(rdevice);
		if (err) {
			printf("raw device init failed!\n");
			goto error;
		}
	}

	return 0;
error:
	free(rdevice);
	rdevice = NULL;
	wdevice = NULL;
	return err;
}

int amp_device_deinit(void)
{
	/* The read task maybe use the device as the same time. */
	if (rdevice) {
		device_ops->deinit(rdevice);
		free(rdevice);
		rdevice = NULL;
		wdevice = NULL;
	}

	return 0;
}

int amp_device_getopt(int argc, char **argv)
{
	return device_ops->getopt(argc, argv);
}

void amp_device_usage(void)
{
	device_ops->usage();
}
