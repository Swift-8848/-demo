#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <netdb.h>

#define NTP_PORT 123
#define NTP_SERVER "ntp1.aliyun.com" //"182.92.12.11" "8.149.241.96"
#define NTP_TIMESTAMP_DELTA 2208988800ULL // NTP 时间戳与 Unix 时间戳的偏移量 (1970 - 1900)
#define NTP_TIMESTAMP_OFFSET 28800  // 偏移量8小时

// NTP 数据包格式
typedef struct {
	uint8_t mode : 3;       // 模式 (客户端模式为 3)
	uint8_t version : 3;    // 版本号 (通常为 4)
	uint8_t leap : 2;       // 跃秒指示器
	uint8_t stratum;        // 时钟层级
	uint8_t poll;           // 最大间隔
	uint8_t precision;      // 精度
	uint32_t root_delay;    // 根延迟
	uint32_t root_dispersion;// 根分散
	uint32_t ref_id;        // 参考 ID
	uint32_t ref_timestamp[2]; // 参考时间戳
	uint32_t orig_timestamp[2]; // 原始时间戳
	uint32_t recv_timestamp[2]; // 接收时间戳
	uint32_t trans_timestamp[2];// 发送时间戳
} ntp_packet;

/* dns */
static int domain_get_host(char *name, char *res)
{
	struct hostent *hptr = gethostbyname(name);
	if (hptr == NULL) {
		printf("gethostbyname error for host: %s: %d\n", name, h_errno);
		return -1;
	}
	printf("hostname: %s\n", hptr->h_name);
	memcpy(res, hptr->h_addr_list[0], INET_ADDRSTRLEN);
	printf("ipaddress: %s\n", inet_ntop(hptr->h_addrtype,
		hptr->h_addr_list[0],
		res,
		INET_ADDRSTRLEN));
	return 0;
}

static void set_system_time(time_t timestamp)
{
	struct tm *tm_info = gmtime(&timestamp);
	if (!tm_info) {
		perror("gmtime");
		return;
	}

	struct timeval tv = { .tv_sec = timestamp, .tv_usec = 0 };
	if (settimeofday(&tv, NULL) < 0) {
		perror("settimeofday");
	} else {
		printf("System time updated to: %s", asctime(tm_info));
	}
}

static time_t get_ntp_timestamp(int sockfd)
{
	struct sockaddr_in serv_addr;
	ntp_packet packet = { 0 };
	char s_ip[INET_ADDRSTRLEN] = { 0 };

	packet.leap = 0;
	packet.version = 4;
	packet.mode = 3;
	packet.stratum = 0;
	packet.poll = 6;
	packet.precision = 0xEC;

	fd_set read_fds;
	FD_ZERO(&read_fds);
	FD_SET(sockfd, &read_fds);
	struct timeval timeout = { .tv_sec = 3, .tv_usec = 0 };

	if (!domain_get_host(NTP_SERVER, s_ip)) {
		printf("domain_get_host success\n");
	} else {
		printf("domain_get_host error\n");
	}
	memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(NTP_PORT);
	if (inet_pton(AF_INET, s_ip, &serv_addr.sin_addr) <= 0) {
		perror("inet_pton");
		close(sockfd);
		return -1;
	}

	printf("Sending NTP request to %s...\n", NTP_SERVER);
	if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
		perror("sendto");
		close(sockfd);
		return -1;
	}

	if (select(sockfd + 1, &read_fds, NULL, NULL, &timeout) <= 0) {
		printf("NTP server timeout.\n");
		close(sockfd);
		return -1;
	}

	if (FD_ISSET(sockfd, &read_fds)) {
		ssize_t recv_len = recvfrom(sockfd, &packet, sizeof(packet), 0, NULL, NULL);
		if (recv_len < 0) {
			perror("recvfrom");
			close(sockfd);
			return -1;
		}
	}

	uint32_t ntp_time = ntohl(packet.trans_timestamp[0]);
	return (time_t)(ntp_time - NTP_TIMESTAMP_DELTA + NTP_TIMESTAMP_OFFSET);
}

int get_ntp_time(void)
{
	int sockfd;

	if ((sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		perror("socket");
		return -1;
	}

	time_t unix_time = get_ntp_timestamp(sockfd);
	if (unix_time != -1) {
		printf("NTP server time: %s", ctime(&unix_time));
		set_system_time(unix_time);
	}
	close(sockfd);
	return 0;
}
