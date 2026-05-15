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
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <getopt.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

typedef struct {
	uint32_t action;	/* 0:add, 1:remove, 2:update */
	uint32_t type;		/* 0:file, 2:dir */
	uint32_t srcPathLen;	/* src path buffer length */
	uint32_t destPathLen;	/* dest path buffer length */
	char *path;		/* object path */
}mtp_command_t;
#define MTP_FIFO_NAME	"/tmp/.mtp_fifo"

enum {
	MTP_TOOLS_FUNCTION_ADD = 0,
	MTP_TOOLS_FUNCTION_REMOVE,
	MTP_TOOLS_FUNCTION_UPDATE,
	MTP_TOOLS_FUNCTION_CUT,
	MTP_TOOLS_FUNCTION_COPY,
	MTP_TOOLS_FUNCTION_UEVENT_CONNECT = 50,
	MTP_TOOLS_FUNCTION_UEVENT_DISCONNECT,
	MTP_TOOLS_FUNCTION_CONNECT = 100,
};

int mtp_tools_send_command(int fd, uint32_t action, uint32_t type, const char *spath, const char *dpath)
{
	int ret;
	mtp_command_t *command;
	size_t spathLen = 0, dpathLen = 0, pathLen = 0;
	size_t command_size = 0;

	if (spath != NULL) {
		spathLen = strlen(spath) + 1;
		dpathLen = (dpath != NULL) ? (strlen(dpath) + 1) : 0;
		pathLen = spathLen + dpathLen;
	} else if (action != MTP_TOOLS_FUNCTION_CONNECT &&
		action != MTP_TOOLS_FUNCTION_UEVENT_CONNECT &&
		action != MTP_TOOLS_FUNCTION_UEVENT_DISCONNECT) {
		fprintf(stderr, "spath is NULL!\n");
		return -1;
	}

	command_size = sizeof(mtp_command_t) + pathLen;

#if 0
	printf("action:%u, type:%u\n", action, type);
	if (spathLen > 1)
		printf("spath:%s\n", spath);
	if (dpathLen > 1)
		printf("dpath:%s\n", dpath);
#endif

	command = calloc(1, command_size);
	if (command == NULL) {
		fprintf(stderr, "%s failed, command calloc failed\n", __func__);
		return -1;
	}
	command->action = action;
	command->type = type;
	command->srcPathLen =  spathLen;
	command->destPathLen =  dpathLen;
	if (spathLen > 1) {
		command->path = (char *)&command[1];
		strcpy(command->path, spath);
	} else if (action != MTP_TOOLS_FUNCTION_CONNECT &&
			action != MTP_TOOLS_FUNCTION_UEVENT_CONNECT &&
			action != MTP_TOOLS_FUNCTION_UEVENT_DISCONNECT) {
		printf("spath error: %s\n", spath);
		free(command);
		return -1;
	}
	if (dpathLen > 1) {
		strcpy(command->path + spathLen, dpath);
	}

	ret = write(fd, command, command_size);
	if (ret != command_size) {
		printf("write failed, command size:%zu, but only write %d\n",
			command_size, ret);
		free(command);
		return -1;
	}
	free(command);
	return 0;
}


static void usage()
{
	printf("MtpTools usage:\n");
	printf("MtpTools [function] [path]\n");
	printf(" -f, --function      function opion, contains add,remove,update,cut,copy\n");
	printf(" -t, --type          object type, FILE or DIR\n");
	printf(" -s, --spath         object src path\n");
	printf(" -d, --dpath         object dest path, specify dest path of object which will be cut or copy\n");
	printf(" -h, --help          show help\n");
	printf("\n");
	printf("example:\n");
	printf("MtpTools -f add -t FILE -s /mnt/UDISK/test\n");
	printf("\n");
	exit(-1);
}

int main(int argc, char *argv[])
{
	int fd;
	enum {
		MTP_TOOLS_TYPE_FILE = 0,
		MTP_TOOLS_TYPE_DIR,
	} type = MTP_TOOLS_TYPE_FILE;
	int func = MTP_TOOLS_FUNCTION_ADD;
	char *spath = NULL;
	char *dpath = NULL;

	while (1) {
		const struct option long_options[] = {
			{"function", required_argument, NULL, 'f'},
			{"type", required_argument, NULL, 't'},
			{"spath", required_argument, NULL, 's'},
			{"dpath", required_argument, NULL, 'd'},
			{"uevent", required_argument, NULL, 'u'},
			{"help", no_argument, NULL, 'h'},
		};
		int option_index = 0;
		int c = 0;

		c = getopt_long(argc, argv, "f:t:s:d:u:h", long_options, &option_index);
		if (c == -1)
			break;

		switch (c) {
		case 'h':
			usage();
			break;
		case 'f':
			if (!strcmp(optarg, "add"))
				func = MTP_TOOLS_FUNCTION_ADD;
			else if (!strcmp(optarg, "remove"))
				func = MTP_TOOLS_FUNCTION_REMOVE;
			else if (!strcmp(optarg, "update"))
				func = MTP_TOOLS_FUNCTION_UPDATE;
			else if (!strcmp(optarg, "cut"))
				func = MTP_TOOLS_FUNCTION_CUT;
			else if (!strcmp(optarg, "copy"))
				func = MTP_TOOLS_FUNCTION_COPY;
			else if (!strcmp(optarg, "connect"))
				func = MTP_TOOLS_FUNCTION_CONNECT;
			else {
				printf("invalid function:[%s]\n", optarg);
				usage();
			}
			break;
		case 't':
			if (!strcmp(optarg, "FILE"))
				type = MTP_TOOLS_TYPE_FILE;
			else if (!strcmp(optarg, "DIR"))
				type = MTP_TOOLS_TYPE_DIR;
			else {
				printf("invalid type:[%s]\n", optarg);
				usage();
			}
			break;
		case 's':
			if (!optarg)
				usage();
			spath = strdup(optarg);
			break;
		case 'd':
			if (!optarg)
				usage();
			dpath = strdup(optarg);
			break;
		case 'u':
			if (!optarg)
				usage();
			if (!strcmp(optarg, "connect"))
				func = MTP_TOOLS_FUNCTION_UEVENT_CONNECT;
			else if (!strcmp(optarg, "disconnect"))
				func = MTP_TOOLS_FUNCTION_UEVENT_DISCONNECT;
			break;
		default:
			usage();
			break;
		}
	}

	if (optind < 2)
		usage();
	if ((func != MTP_TOOLS_FUNCTION_CONNECT &&
		func != MTP_TOOLS_FUNCTION_UEVENT_CONNECT &&
		func != MTP_TOOLS_FUNCTION_UEVENT_DISCONNECT)
		&& !spath) {
		printf("need spath!\n");
		usage();
	}

	fd = open(MTP_FIFO_NAME, O_WRONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		printf("open %s failed, %s\n", MTP_FIFO_NAME, strerror(errno));
		return -1;
	}

	mtp_tools_send_command(fd, func, type, spath, dpath);

	close(fd);
	if (spath)
		free(spath);
	if (dpath)
		free(dpath);

	return 0;
}
