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
#include "port_network.h"
#include "SSLWrapper.h"

#define API_TRACE(f) do { if(f) printf("[API TRACE]"" %s:%d\n", __func__, __LINE__);} while(0)
static int32_t socketSetNonblocking(int socket, int on_off)
{
	int32_t	flags_orig , flags_new;

	// Get current socket flags; return if error.
	flags_orig = FCNTL( socket , F_GETFL , 0 );
	if ( flags_orig < 0 )
			return -1;

	// Adjust flags.
	if ( on_off != 0 )
		flags_new = flags_orig | O_NONBLOCK;
	else
		flags_new = flags_orig & ~O_NONBLOCK;

	// Set socket to blocking/nonblocking; return if error.
	if ( FCNTL( socket , F_SETFL , flags_new ) < 0 ) {
		// Set flags back to where they were.
		FCNTL( socket , F_SETFL , flags_orig );
		// And return.
		return -1;
	}
	return 0;
}

int SocketGetErr(void)
{
	return errno;
}

int32_t portNetworkInit(NetworkContext_t * pNetworkContext, int32_t use_ssl)
{
    int32_t returnStatus = EXIT_SUCCESS;

#if SUPPORT_SSL
	if (use_ssl) {
		NETWORK_DBG(("%s use SSL.\n",__func__));
		pNetworkContext->Flags |= CLIENT_FLAG_SECURE;
		pNetworkContext->verifyMode = SSL_VERIFY_NONE;
	} else
#endif
	{
		pNetworkContext->Flags &= ~CLIENT_FLAG_SECURE;
	}

	return returnStatus;
}

int32_t portDisconnectServer(NetworkContext_t * pNetworkContext)
{
    int32_t nRetCode = -1;
	int32_t tcpSocket = pNetworkContext->Socket;

	NETWORK_DBG(("%s disconnect server...\n",__func__));
	if( tcpSocket >= 0 ) {
		if ((pNetworkContext->Flags & CLIENT_FLAG_SECURE) == CLIENT_FLAG_SECURE) {
#if SUPPORT_SSL
			nRetCode = WrapperSSLClose(pNetworkContext->session);
#endif
		}
		( void ) shutdown( tcpSocket, SHUT_RDWR );
		nRetCode = close( tcpSocket );
	} else {
		NETWORK_ERR(( "Parameter check failed: tcpSocket was negative.\n" ));
		nRetCode = -1;
	}

	return nRetCode < 0? EXIT_FAILURE : EXIT_SUCCESS;
}

int32_t portConnectServer( NetworkContext_t * pNetworkContext,
						const ServerInfo_t * pServerInfo,
						uint32_t sendTimeoutMs,
						uint32_t recvTimeoutMs )
{
    int32_t nRetCode = -1;
    uint32_t Address = 0;
    struct sockaddr_in ServerAddress;                      // Socket address structure

	NETWORK_DBG(("%s connect server...\n",__func__));
	// Create a TCP/IP stream socket
	pNetworkContext->Socket = -1;
	pNetworkContext->Socket = socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
	if (pNetworkContext->Socket < 0) {
		NETWORK_ERR(("%s creat socket failed.\n",__func__));
		goto errorExit;
	}
	// Resolve the host name
	nRetCode = HostByName(pServerInfo->pHostName, &Address);
	if (!Address) {
		NETWORK_ERR(("%s dns error. hostname(%s) can not be resolved!!!\n",__func__,\
				pServerInfo->pHostName));
		goto errorExit;
	}
	NETWORK_DBG(("%s hostname: %s(%d.%d.%d.%d) - port: %d\n",__func__, pServerInfo->pHostName,\
			((uint8_t *)&Address)[0],((uint8_t *)&Address)[1],\
			((uint8_t *)&Address)[2],((uint8_t *)&Address)[3],\
			pServerInfo->port));

    memset(&ServerAddress, 0, sizeof(struct sockaddr_in));
	ServerAddress.sin_family        = AF_INET;
	ServerAddress.sin_addr.s_addr   = Address;       // Server's address
    ServerAddress.sin_port          = htons(pServerInfo->port);

	if((pNetworkContext->Flags & CLIENT_FLAG_SECURE) == CLIENT_FLAG_SECURE) {
#if SUPPORT_SSL
		nRetCode = WrapperSSLConnect(pNetworkContext->Socket, \
						(struct sockaddr *)&ServerAddress,	// Server address
						sizeof(struct sockaddr_in),	// Length of server address structure
			pServerInfo->pHostName, pNetworkContext->verifyMode);
#endif
		if (nRetCode < 0) goto errorExit;
#if SUPPORT_SSL
		pNetworkContext->session = WrapperSSLNegotiate(pNetworkContext->Socket, 0, 0, pServerInfo->pHostName);
#endif
		if (pNetworkContext->session == NULL) goto errorExit;
	} else {
		nRetCode = connect(pNetworkContext->Socket,	// Socket
						(struct sockaddr *)&ServerAddress,	// Server address
						sizeof(struct sockaddr_in));	// Length of server address structure
		if(nRetCode < 0) {
#if SOCKET_NOBLOCKING
			if (SocketGetErr() == EINPROGRESS) {
				NETWORK_DBG(("%s connect server:hostname: %s - port: %d. Operation now in progress...\n",\
						__func__, pServerInfo->pHostName, pServerInfo->port));
				return EXIT_SUCCESS;
			}
#endif
			goto errorExit;
		}
	}
	NETWORK_DBG(("%s connect server:hostname: %s - port: %d successfully!\n",__func__, \
			pServerInfo->pHostName, pServerInfo->port));
#if SOCKET_NOBLOCKING
    nRetCode = socketSetNonblocking(pNetworkContext->Socket, 1);
	if (nRetCode < 0) {
		NETWORK_ERR(("%s set socket noblocking failed.\n", __func__));
	}
#else
    nRetCode = socketSetNonblocking(pNetworkContext->Socket, 0);
	if (nRetCode < 0) {
		NETWORK_ERR(("%s set socket blocking failed.\n", __func__));
	}
	NETWORK_DBG(("%s set socket(%d) blocking time. sendTimeoutMs: %d, recvTimeoutMs: %d\n", __func__,\
			pNetworkContext->Socket, sendTimeoutMs, recvTimeoutMs));
	if (sendTimeoutMs > 0) {
		struct timeval tv;
		tv.tv_sec = sendTimeoutMs / 1000;
		tv.tv_usec = (sendTimeoutMs % 1000) * 1000;
		nRetCode = setsockopt( pNetworkContext->Socket, SOL_SOCKET, SO_SNDTIMEO, (void *)&tv, sizeof(tv) );
	}
	if (nRetCode < 0) {
		NETWORK_ERR(("%s setsocket SO_SNDTIMEO failed.\n", __func__));
	}

	if (recvTimeoutMs > 0) {
		struct timeval tv;
		tv.tv_sec = recvTimeoutMs / 1000;
		tv.tv_usec = (recvTimeoutMs % 1000) * 1000;
		nRetCode = setsockopt( pNetworkContext->Socket, SOL_SOCKET, SO_RCVTIMEO, (void *)&tv, sizeof(tv) );
	}
	if (nRetCode < 0) {
		NETWORK_ERR(("%s setsocket SO_RCVTIMEO failed.\n", __func__));
	}
#endif /* SOCKET_NOBLOCKING */
	return EXIT_SUCCESS;
errorExit:
	NETWORK_ERR(("%s connect server failed.\n",__func__));
	if (pNetworkContext->Socket >= 0) {
		close(pNetworkContext->Socket);
	}
	return EXIT_FAILURE;
}

int32_t portTransportSend( NetworkContext_t * pNetworkContext,
                                     const void * pBuffer,
                                     size_t bytesToSend )
{
    int32_t bytesSent = 0;
    int32_t nSocketEvents, nRetCode = -1;
	struct timeval Timeval = {5, (100 * 1000)};

	NETWORK_DBG(("%s send...\n",__func__));
	FD_ZERO(&pNetworkContext->FDError);
	FD_ZERO(&pNetworkContext->FDWrite);

	FD_SET(pNetworkContext->Socket, &pNetworkContext->FDError);
	FD_SET(pNetworkContext->Socket, &pNetworkContext->FDWrite);

	nSocketEvents = select((pNetworkContext->Socket + 1), 0, \
							&pNetworkContext->FDWrite, \
							&pNetworkContext->FDError, \
							&Timeval);

	if (nSocketEvents < 0) {
		return -1;
	}
	if (nSocketEvents == 0) {
		NETWORK_ERR(("%s socket tx buf is fully.\n",__func__));
		return 0;
	}
	// We had a socket related error
	if(FD_ISSET(pNetworkContext->Socket, &pNetworkContext->FDError)) {
		FD_CLR((uint32_t)pNetworkContext->Socket,&pNetworkContext->FDError);
		NETWORK_ERR(("%s socket error.\n",__func__));
		return -1;
	}
	// Socket is writable (we are connected) so send the data
	if(FD_ISSET(pNetworkContext->Socket, &pNetworkContext->FDWrite)) {
		FD_CLR((int32_t)pNetworkContext->Socket,&pNetworkContext->FDWrite);
		// Send the data
		if ((pNetworkContext->Flags & CLIENT_FLAG_SECURE) == CLIENT_FLAG_SECURE) {
#if SUPPORT_SSL
			nRetCode = WrapperSSLSend(pNetworkContext->session, pBuffer, bytesToSend, 0);
#endif
		} else {
			nRetCode = send(pNetworkContext->Socket, pBuffer, bytesToSend, 0);
		}

		if(nRetCode < 0) {
			NETWORK_ERR(("%s error. retCode: %d errorCode: %d\n",__func__, nRetCode, SocketGetErr()));
			return -1;
		} else {
			bytesSent = nRetCode;
		}
	}

	NETWORK_DBG(("%s send bytes: %d\n",__func__, bytesSent));
    return bytesSent;
}

int32_t portTransportRecv( NetworkContext_t * pNetworkContext,
                                     void * pBuffer,
                                     size_t bytesToRecv )
{
    int32_t bytesReceived = 0, nSocketEvents, nRetCode = -1;
	struct timeval Timeval = {0, (3 * 1000)};

	//NETWORK_DBG(("%s wanto recv bytes: %d recv...\n",__func__, bytesToRecv));
	if (((pNetworkContext->Flags & CLIENT_FLAG_SECURE) == CLIENT_FLAG_SECURE)
#if SUPPORT_SSL
	&& (WrapperSSLRecvPending(pNetworkContext->session))
#endif
		) {
		goto recvData;
	}
	FD_ZERO(&pNetworkContext->FDError);
	FD_ZERO(&pNetworkContext->FDRead);
	// Reset socket events
	FD_SET(pNetworkContext->Socket, &pNetworkContext->FDRead);
	FD_SET(pNetworkContext->Socket, &pNetworkContext->FDError);
	// See if we got any events on the socket
	nSocketEvents = select(pNetworkContext->Socket + 1, &pNetworkContext->FDRead,
					 0,
					 &pNetworkContext->FDError,
					 &Timeval);
	if(nSocketEvents < 0) {
		return -1;
	}
	if(nSocketEvents == 0) {
		//NETWORK_DBG(("%s socket no data.\n",__func__));
		return 0; //no data. retry
	}
recvData:
	if((pNetworkContext->Flags & CLIENT_FLAG_SECURE) == CLIENT_FLAG_SECURE) {
#if SUPPORT_SSL
		nRetCode = WrapperSSLRecv(pNetworkContext->session, pBuffer, bytesToRecv, 0);
#endif
	} else {
		if(FD_ISSET(pNetworkContext->Socket, &pNetworkContext->FDError)) {
			FD_CLR((uint32_t)pNetworkContext->Socket,&pNetworkContext->FDError);
			return -1;
		}

		if(FD_ISSET(pNetworkContext->Socket, &pNetworkContext->FDRead)) {
			FD_CLR((uint32_t)pNetworkContext->Socket,&pNetworkContext->FDRead);
				nRetCode = recv(pNetworkContext->Socket, pBuffer, bytesToRecv, 0);
		}
	}

	if (nRetCode < 0) { //socket error
		NETWORK_ERR(("%s error. retCode: %d errorCode: %d\n",__func__, \
					nRetCode, SocketGetErr()));
		return -1;
	} else {
		bytesReceived = nRetCode;
	}

	//NETWORK_DBG(("%s recv bytes: %d\n",__func__, bytesReceived));
    return bytesReceived;
}

