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
#ifndef PORT_NETWORK_H_
#define PORT_NETWORK_H_
#ifdef __cplusplus
extern "C" {
#endif

#define portNetworkInit      httpNetworkInit
#define portConnectServer    httpConnectServer
#define portDisconnectServer httpDisconnectServer
#define portTransportRecv    httpTransportRecv
#define portTransportSend    httpTransportSend

/********************common********************/
#include <sys/socket.h>
#include <sys/select.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

/**
 *  * @brief Number of milliseconds in one second.
 *   */
#define ONE_SEC_TO_MS    ( 1000 )
/**
 *  * @brief Number of microseconds in one millisecond.
 *   */
#define ONE_MS_TO_US     ( 1000 )

#define FCNTL fcntl

#define PORT_NET_WORK_BIT(n) (1 << n)
#define CLIENT_FLAG_SECURE PORT_NET_WORK_BIT(0)

#ifndef NETWORK_DEBUG_ON
#define NETWORK_DEBUG_ON 0
#endif

#ifndef NETWORK_ERR_ON
#define NETWORK_ERR_ON 1
#endif

#if NETWORK_DEBUG_ON > 0
#define NETWORK_LOGD(fmt, arg...) printf("[NETWORK][DBG]"fmt"\n", ##arg)
#else
#define NETWORK_LOGD(fmt, arg...)
#endif

#if NETWORK_ERR_ON > 0
#define NETWORK_LOGE(fmt, arg...) printf("[NETWORK][ERR]"fmt"\n", ##arg)
#else
#define NETWORK_LOGE(fmt, arg...)
#endif

#define NETWORK_DBG(x) do { NETWORK_LOGD x; } while (0)
#define NETWORK_ERR(x) do { NETWORK_LOGE x; } while (0)

struct NetworkContext {
	fd_set FDWrite;
	fd_set FDRead;
	fd_set FDError;
	int32_t Socket;
	void *   session;
	uint32_t Flags;
	uint32_t verifyMode;
};

typedef struct ServerInfo {
    const char * pHostName; /**< @brief Server host name. */
    size_t hostNameLength;  /**< @brief Length of the server host name. */
    uint16_t port;          /**< @brief Server port in host-order. */
} ServerInfo_t;

typedef struct NetworkContext NetworkContext_t;

int32_t portNetworkInit(NetworkContext_t * pNetworkContext, int32_t use_ssl);
int32_t portDisconnectServer( NetworkContext_t * pNetworkContext);
int32_t portConnectServer( NetworkContext_t * pNetworkContext,
						const ServerInfo_t * pServerInfo,
						uint32_t sendTimeoutMs,
						uint32_t recvTimeoutMs );

int32_t portTransportSend( NetworkContext_t * pNetworkContext,
							 const void * pBuffer,
							 size_t bytesToSend );

int32_t portTransportRecv( NetworkContext_t * pNetworkContext,
                                     void * pBuffer,
                                     size_t bytesToRecv );
#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* PORT_NETWORK_H_ */
