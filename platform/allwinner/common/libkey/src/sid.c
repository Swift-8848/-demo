#include <stdlib.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <errno.h>
#include "sid.h"

typedef struct {
	unsigned char *data;
	int data_len;
	unsigned char *out;
	int out_len;
} hdcpkey_call;

#define SID_IOCTL_PATH		"/dev/sid_efuse"
#define SUNXI_DEAL_HDCP_KEY	_IOW('V', 3, hdcpkey_call)
#define SUNXI_INSTALL_HDCP_KEY	_IOW('V', 4, hdcpkey_call)
#define SUNXI_HDCP_KEY_LEN	288

int sunxi_deal_hdcpkey(char *input, char *output, int len)
{
	int fd, err = 0;
	hdcpkey_call hdcpkey_deal_ecall;

	if (!input || !output || !len) {
		printf("input para error\n");
		return -1;
	}

	hdcpkey_deal_ecall.data = input;
	hdcpkey_deal_ecall.data_len = len;
	hdcpkey_deal_ecall.out = output;
	hdcpkey_deal_ecall.out_len = SUNXI_HDCP_KEY_LEN;

	fd = open(SID_IOCTL_PATH, O_RDWR);
	if (fd <= 0) {
		printf("deal open sid device note fail\n");
		return fd;
	}

	err = ioctl(fd, SUNXI_DEAL_HDCP_KEY, (unsigned long)&hdcpkey_deal_ecall);
	if (err)
		printf("deal hdcpkey ioctl fail\n");

	close(fd);
	return err;
}

int sunxi_install_hdcpkey(char *hdcp_key)
{
	int i, fd, err = 0;
	hdcpkey_call hdcpkey_install_ecall;

	if (!hdcp_key) {
		printf("hdcp_key is NULL\n");
		return -1;
	}

	hdcpkey_install_ecall.data = hdcp_key;
	hdcpkey_install_ecall.data_len = SUNXI_HDCP_KEY_LEN;

	fd = open(SID_IOCTL_PATH, O_RDWR);
	if (fd <= 0) {
		printf("install open sid device note fail\n");
		return fd;
	}

	err = ioctl(fd, SUNXI_INSTALL_HDCP_KEY, (unsigned long)&hdcpkey_install_ecall);
	if (err)
		printf("install hdcpkey ioctl fail\n");

	close(fd);

	return err;
}
