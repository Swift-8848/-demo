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
* JL AC6328A BLE Configures network demo.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/time.h>
#include <termios.h>
#include <json-c/json.h>
#include <pthread.h>

#include <wifimg.h>
#include <wifi_log.h>
#include <linkd.h>

#define HEADER_BYTE1 0xAA
#define HEADER_BYTE2 0xAA
#define FOOTER_BYTE1 0xBB
#define FOOTER_BYTE2 0xBB

#define UART_DEVICE "/dev/ttyS1"
#define BAUDRATE B115200
#define DATA_BITS 8
#define STOP_BITS 1
#define PARITY 'N'
#define FLOW_CTRL 0

// #define DEBUG

const unsigned char CRC8Table[] = {
	0, 94, 188, 226, 97, 63, 221, 131, 194, 156, 126, 32, 163, 253, 31, 65,
	157, 195, 33, 127, 252, 162, 64, 30, 95, 1, 227, 189, 62, 96, 130, 220,
	35, 125, 159, 193, 66, 28, 254, 160, 225, 191, 93, 3, 128, 222, 60, 98,
	190, 224, 2, 92, 223, 129, 99, 61, 124, 34, 192, 158, 29, 67, 161, 255,
	70, 24, 250, 164, 39, 121, 155, 197, 132, 218, 56, 102, 229, 187, 89, 7,
	219, 133, 103, 57, 186, 228, 6, 88, 25, 71, 165, 251, 120, 38, 196, 154,
	101, 59, 217, 135, 4, 90, 184, 230, 167, 249, 27, 69, 198, 152, 122, 36,
	248, 166, 68, 26, 153, 199, 37, 123, 58, 100, 134, 216, 91, 5, 231, 185,
	140, 210, 48, 110, 237, 179, 81, 15, 78, 16, 242, 172, 47, 113, 147, 205,
	17, 79, 173, 243, 112, 46, 204, 146, 211, 141, 111, 49, 178, 236, 14, 80,
	175, 241, 19, 77, 206, 144, 114, 44, 109, 51, 209, 143, 12, 82, 176, 238,
	50, 108, 142, 208, 83, 13, 239, 177, 240, 174, 76, 18, 145, 207, 45, 115,
	202, 148, 118, 40, 171, 245, 23, 73, 8, 86, 180, 234, 105, 55, 213, 139,
	87, 9, 235, 181, 54, 104, 138, 212, 149, 203, 41, 119, 244, 170, 72, 22,
	233, 183, 85, 11, 136, 214, 52, 106, 43, 117, 151, 201, 74, 20, 246, 168,
	116, 42, 200, 150, 21, 75, 169, 247, 182, 232, 10, 84, 215, 137, 107, 53
};

typedef enum {
	BLE_LINKD_IDLE = 0,
	BLE_LINKD_BUSY,
} state_t;

typedef struct blink_priv {
	state_t current_state;
	// sem_t sem;
	char ssid[32];
	char ssid_len;
	char password[32];
	char password_len;
} ble_linkd_t;

static ble_linkd_t ble_linkd;

static int uart_fd;
static bool _main_loop;

unsigned char response_ok[16] = 	{0xAA, 0xAA, 0x01, 0x01, 0x00, 0x00, 0xBB, 0xBB};
unsigned char response_err[16] = 	{0xAA, 0xAA, 0x01, 0x01, 0x02, 0x00, 0xBB, 0xBB};

unsigned char calculate_crc8(unsigned char *p, unsigned char counter)
{
	unsigned char crc8 = 0;
	for ( ; counter > 0; counter--) {
		crc8 = CRC8Table[crc8^*p];
		p++;
	}
	return(crc8);
}

unsigned char get_buff_crc(unsigned char *buff, int len)
{
	unsigned char crc;
	unsigned char tmp_buff[256] = {0};
	memcpy(tmp_buff, buff, len);
	tmp_buff[len - 3] = 0xBB; // instead of crc byte
	crc = calculate_crc8(tmp_buff, len - 1);

	return crc;
}

int parsed_wifi_info(unsigned char *data, int len)
{
	int ret = 0;
    struct json_object *json_obj, *ssid_obj, *pass_obj;
	const char *ssid_str;
	const char *pass_str;

    json_obj = json_tokener_parse(data);
    if (!json_obj) {
        WMG_ERROR("Error parsing JSON\n");
		return -1;
    }

    if (!json_object_object_get_ex(json_obj, "ssid", &ssid_obj)) {
        WMG_ERROR("JSON object does not have 'ssid'\n");
		ret = -1;
		goto end;
    } else {
        ssid_str = json_object_get_string(ssid_obj);
        WMG_INFO("SSID: %s\n", ssid_str);
    }

    if (!json_object_object_get_ex(json_obj, "pass", &pass_obj)) {
        WMG_ERROR("JSON object does not have 'pass'\n");
		ret = -1;
		goto end;
    } else {
        pass_str = json_object_get_string(pass_obj);
        WMG_INFO("Password: %s\n", pass_str);
    }
	memcpy(ble_linkd.ssid, ssid_str, strlen(ssid_str));
	memcpy(ble_linkd.password, pass_str, strlen(pass_str));

end:
    json_object_put(json_obj);
	return ret;
}

// 包头(2) + 数据长度(1) + 命令类型(1) + 数据 + CRC(1) + 包尾(2);CRC校验数据是除自身外的所有数据，包含包头包尾。
// {"ssid":"123545","pass":"Aa123456"}
// 0xAA 0xAA 0x23 0x00 0x7B 0x22 0x73 0x73 0x69 0x64 0x22 0x3A 0x22 0x31 0x32 0x33 0x35 0x34 0x35 0x22 0x2C 0x22 0x70 0x61 0x73 0x73 0x22 0x3A 0x22 0x41 0x61 0x31 0x32 0x33 0x34 0x35 0x36 0x22 0x7D 0xE4 0xBB 0xBB
//                     0x7B 0x22 0x73 0x73 0x69 0x64 0x22 0x3A 0x22 0x31 0x32 0x33 0x35 0x34 0x35 0x22 0x2C 0x22 0x70 0x61 0x73 0x73 0x22 0x3A 0x22 0x41 0x61 0x31 0x32 0x33 0x34 0x35 0x36 0x22 0x7D
// 0    1    2    3    4                                                                                                                                                                         38   39   40   41

int receive_handle(unsigned char *recv_buff, int recv_len)
{
	unsigned char data_len;
	unsigned char cmd_type;
	unsigned char received_crc;
	unsigned char calculated_crc;
	unsigned char write_buff[256];
	unsigned char write_len;
	unsigned char data_buff[256];

	if (recv_len < 7) {
		WMG_ERROR("recv_len too short:%d\n", recv_len);
		return -1;
	}

	data_len = recv_buff[2];
	WMG_INFO("data_len: %d\n", data_len);

	cmd_type = recv_buff[3];
	WMG_INFO("cmd type: 0x%02X\n", cmd_type);

	if (recv_buff[0] != HEADER_BYTE1 || recv_buff[1] != HEADER_BYTE2) {
		WMG_ERROR("Header error\n");
		return -1;
	}

	if (recv_buff[5 + data_len] != FOOTER_BYTE1 || recv_buff[6 + data_len] != FOOTER_BYTE2) {
		WMG_ERROR("Footer error\n");
		return -1;
	}

	received_crc = recv_buff[4 + data_len];
	calculated_crc = get_buff_crc(recv_buff, recv_len);

	if (received_crc != calculated_crc) {
		WMG_ERROR("crc fail, 0x%02X != 0x%02X\n", received_crc, calculated_crc);
		return -1;
	} else {
		WMG_INFO("crc check ok\n");
	}

	switch (cmd_type) {
		case 0x00:
			WMG_INFO("cmd type 0x00\n");
			memset(data_buff, 0, sizeof(data_buff));
			memcpy(data_buff, recv_buff + 4, data_len);
			data_buff[data_len] = "\0";
			WMG_INFO("data strings: %s\n", data_buff);
			if (parsed_wifi_info(data_buff, data_len) < 0) {
				WMG_ERROR("parsed wifi info fail\n");
				return -1;
			}

/* temporarily no necessary------return the distribution network status */
/*
			usleep(1000 * 1000 * 1);

			memset(write_buff, 0, sizeof(write_buff));
			write_len = response_ok[2] + 7;
			memcpy(write_buff, response_ok, response_ok[2] + 7);

			calculated_crc = calculate_crc8(write_buff, write_len);
			write_buff[write_buff[2] + 4] = calculated_crc;
#ifdef DEBUG
			for (int i = 0; i < 8; i++) {
				WMG_INFO("0x%02X ", write_buff[i]);
			}
			WMG_INFO("\n");
#endif
			int ret = write(uart_fd, write_buff, write_len);
			if (ret <= 0) {
				WMG_ERROR("write fail\n");
				return -1;
			}
			WMG_INFO("write success, len:%d\n", ret);
*/
			break;
		default:
			WMG_ERROR("unknow cmd type\n");
			return -1;
	}

	return 0;
}

int uart_init(const char *device, int baudrate, int data_bits, int stop_bits, char parity, int flow_ctrl)
{
	int fd;
	struct termios options;

	fd = open(device, O_RDWR | O_NOCTTY);
	if (fd == -1) {
		WMG_ERROR("Unable to open UART device\n");
		return -1;
	}

	if (tcgetattr(fd, &options) != 0) {
		WMG_ERROR("Failed to get serial port attributes\n");
		close(fd);
		return -1;
	}

	bzero(&options, sizeof(options));
	options.c_cflag |= CLOCAL | CREAD;
	options.c_cflag &= ~CSIZE;

	cfsetispeed(&options, baudrate);
	cfsetospeed(&options, baudrate);

	switch (data_bits) {
		case 7:
			options.c_cflag |= CS7;
			break;
		case 8:
			options.c_cflag |= CS8;
			break;
		default:
			WMG_ERROR("Unsupported data bits\n");
			close(fd);
			return -1;
	}

	if (stop_bits == 1)
		options.c_cflag &= ~CSTOPB;
	else if (stop_bits == 2)
		options.c_cflag |= CSTOPB;
	else {
		WMG_ERROR("Unsupported stop bits\n");
		close(fd);
		return -1;
	}
	options.c_cc[VTIME] = 0;

	switch (parity) {
		case 'n':
		case 'N':
			options.c_cflag &= ~PARENB;
			break;
		case 'o':
		case 'O':
			options.c_cflag |= PARENB;
			options.c_cflag |= PARODD;
			options.c_iflag |= (INPCK | ISTRIP);
			break;
		case 'e':
		case 'E':
			options.c_iflag |= (INPCK | ISTRIP);
			options.c_cflag |= PARENB;
			options.c_cflag &= ~PARODD;
			break;
		default:
			WMG_ERROR("Unsupported parity\n");
			close(fd);
			return -1;
	}
	if (flow_ctrl) {
		options.c_cflag |= CRTSCTS;
	} else {
		options.c_cflag &= ~CRTSCTS;
	}

	tcflush(fd, TCIOFLUSH);
	if (tcsetattr(fd, TCSANOW, &options) != 0) {
		WMG_ERROR("Failed to set serial port attributes\n");
		close(fd);
		return -1;
	}

	WMG_INFO("init done\n\r");
	return fd;
}


int ble_linkd_start(int timeout_sec)
{
	unsigned char receive_buffer[256];
	int ret;
	int receive_len;
	int result;
	fd_set fds;
	struct timeval timeout;

	WMG_INFO("enter %s\n", __FUNCTION__);

	uart_fd = uart_init(UART_DEVICE, BAUDRATE, DATA_BITS, STOP_BITS, PARITY, FLOW_CTRL);
	if (uart_fd == -1) {
		WMG_ERROR("Failed to initialize UART\n");
		return -1;
	}

	FD_ZERO(&fds);
	FD_SET(uart_fd, &fds);

	timeout.tv_sec = timeout_sec;
	timeout.tv_usec = 0;
	_main_loop = true;
	WMG_INFO("Waiting for data from UART...\n");

	while (_main_loop) {
		ret = select(uart_fd + 1, &fds, NULL, NULL, &timeout);
		if (ret < 0) {
			WMG_ERROR("Error in select\n");
			goto exit;
		} else if (ret == 0) {
			WMG_ERROR("Timeout!\n");
			goto exit;
		} else {
			memset(receive_buffer, 0, sizeof(receive_buffer));
			receive_len = read(uart_fd, receive_buffer, sizeof(receive_buffer));
			if (receive_len <= 0) {
				continue;
			}
			WMG_INFO("\n\nReceived %d bytes\n", receive_len);
#ifdef DEBUG
			for (int i = 0; i < receive_len; i++) {
				WMG_INFO("0x%02X ", receive_buffer[i]);
			}
			WMG_INFO("\n");
#endif
			result = receive_handle(receive_buffer, receive_len);
			if (result == 0) {
				WMG_INFO("\nget wifi message success\n");
				goto success;
			}
		}
		usleep(10);
	}
success:
	return 0;
exit:
	return -1;
}

int ble_linkd_init(void)
{
	if (ble_linkd.current_state == BLE_LINKD_BUSY) {
		WMG_ERROR("ble config already is going on\n");
		return -1;
	}
	ble_linkd.current_state = BLE_LINKD_BUSY;
	memset(ble_linkd.ssid, 0, sizeof(ble_linkd.ssid));
	memset(ble_linkd.password, 0, sizeof(ble_linkd.password));
	ble_linkd.ssid_len = 0;
	ble_linkd.password_len = 0;

	return 0;
}

void ble_linkd_deinit(void)
{
	_main_loop = false;
	ble_linkd.current_state = BLE_LINKD_IDLE;
	if (uart_fd > 0) {
		close(uart_fd);
		uart_fd = -1;
		WMG_INFO("close fd\n");
	}
	WMG_INFO("Exiting ble_linkd\n");
	return 0;
}

void *_jl6328_mode_main_loop(void *arg)
{
	pthread_detach(pthread_self());
	WMG_INFO("enter JL6328A ble config net(%lu)\n", pthread_self());
	int wait_second = 60;
	int ret = -1;
	wifi_linkd_result_t linkd_result;
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;

	wait_second = main_loop_para->wait_second;
	if(wait_second <= 0) {
		wait_second = DEFAULT_SECOND;
	}

	pthread_cleanup_push(ble_linkd_deinit, NULL);
	WMG_INFO("wait second: %d\n", wait_second);

	ret = ble_linkd_init();
	if (ret) {
		WMG_ERROR("ble init error\n");
		main_loop_para->result_cb(NULL, pthread_self());
		return NULL;
	}

	ret = ble_linkd_start(wait_second);
	if (ret) {
		WMG_ERROR("ble config fail\n");
		main_loop_para->result_cb(NULL, pthread_self());
		goto end;
	} else {
		WMG_INFO("ble get wifi msg: [%s] [%s]\n", ble_linkd.ssid, ble_linkd.password);
		linkd_result.ssid = ble_linkd.ssid;
		linkd_result.psk = ble_linkd.password;
		main_loop_para->result_cb(&linkd_result, pthread_self());
		goto end;
	}

end:
	pthread_cleanup_pop(1);
	WMG_INFO("exit JL6328A ble config net(%lu)\n", pthread_self());
	return NULL;
}
