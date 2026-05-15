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
#ifndef SSL_WRAPPER_H_
#define SSL_WRAPPER_H_

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include <sys/socket.h>
#include <sys/select.h>
#include <netdb.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <unistd.h>

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/x509.h>

#ifndef SUPPORT_SSL
#define SUPPORT_SSL 1
#endif

#if SUPPORT_SSL

#ifndef WPSSL_DEBUG_ON
#define WPSSL_DEBUG_ON 0
#endif

#if WPSSL_DEBUG_ON > 0
#define WPSSL_LOGD(fmt, arg...) printf("[SSL_WRAPPER][DBG]"fmt"\n", ##arg)
#else
#define WPSSL_LOGD(fmt, arg...)
#endif
#define WPSSL_LOGE(fmt, arg...) printf("[SSL_WRAPPER][ERR]"fmt"\n", ##arg)

#define WPSSL_DBG(x) do { WPSSL_LOGD x; } while (0)
#define WPSSL_ERR(x) do { WPSSL_LOGE x; } while (0)

static int32_t WrapperGetHostByName(const char *name, uint32_t *address);
#define HostByName WrapperGetHostByName

typedef struct {
	SSL *ssl;
	SSL_CTX *ctx;
} ssl_session_t;

static int32_t WrapperSSLConnect(int32_t s, struct sockaddr *name, int32_t namelen, \
		const char *hostname, int32_t verifyMode)
{
	int nRetCode = connect(s, name, namelen);

	return nRetCode;
}

static void *WrapperSSLNegotiate(int32_t s, struct sockaddr *name, \
		int32_t namelen, const char *hostname)
{
	ssl_session_t *session = (ssl_session_t *)malloc(sizeof(ssl_session_t));
	if (session == NULL) {
		perror("ssl session malloc failed");
		return NULL;
	}

	WPSSL_LOGD("1. ssl init()\n");
	SSL_library_init();
	OpenSSL_add_all_algorithms();
	SSL_load_error_strings();

	WPSSL_LOGD("2. ssl ctx new()\n");
	SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
	if (ctx == NULL) {
		perror("SSL_CTX_new failed");
		goto err_exit_0;
	}
	session->ctx = ctx;

	WPSSL_LOGD("3. ssl new()\n");
	SSL *ssl = SSL_new(ctx);
	if (ssl == NULL) {
		perror("SSL_new failed");
		goto err_exit_1;
	}
	session->ssl = ssl;

	SSL_set_fd(ssl, s);

	/* set SNI externd */
	if (SSL_set_tlsext_host_name(ssl, hostname) != 1) {
		fprintf(stderr, "Error setting SNI\n");
		goto err_exit_2;
	}

	WPSSL_LOGD("4. ssl connect() ...\n");
	if (SSL_connect(ssl) != 1) {
		perror("SSL_connect failed");
		goto err_exit_2;
	}
	WPSSL_LOGD("5. ssl connect() successfully\n");

	return (void *)session;

err_exit_2:
	SSL_free(ssl);
err_exit_1:
	SSL_CTX_free(ctx);
err_exit_0:
	free(session);

	return NULL;
}

static int32_t WrapperSSLSend(void *_session, const char *buf, int32_t len,int32_t flags)
{
	int32_t bytes_sent = 0;

	ssl_session_t *session = (ssl_session_t *)_session;

	SSL *ssl = session->ssl;

	bytes_sent = SSL_write(ssl, buf, len);

	return bytes_sent;
}

static int32_t WrapperSSLRecv(void *_session, char *buf, int32_t len, int32_t flags)
{
	int32_t bytes_received = 0;

	ssl_session_t *session = (ssl_session_t *)_session;

	SSL *ssl = session->ssl;

	bytes_received = SSL_read(ssl, buf, len);

	return bytes_received;
}

static int32_t WrapperSSLRecvPending(void *_session)
{
	ssl_session_t *session = (ssl_session_t *)_session;

	SSL *ssl = session->ssl;

	int pending = SSL_pending(ssl);

	return pending;
}

static int32_t WrapperSSLClose(void *_session)
{
	ssl_session_t *session = (ssl_session_t *)_session;

	SSL *ssl = session->ssl;
	SSL_CTX *ctx = session->ctx;

	SSL_shutdown(ssl);

	SSL_free(ssl);
	SSL_CTX_free(ctx);

	free(session);

	return 0;
}
#endif /* SUPPORT_SSL */

static int32_t WrapperGetHostByName(const char *name, uint32_t *address)
{
	struct  hostent     *HostEntry;
	int32_t iPos = 0, iLen = 0,iNumPos = 0,iDots =0;
	long    iIPElement;
	char    c = 0;
	char    Num[5];
	int32_t iHostType = 0; // 0 : numeric IP

	// Check if the name is an IP or host
	iLen = strlen(name);
	for(iPos = 0; iPos <= iLen;iPos++)
	{
		c = name[iPos];
		if((c >= 48 && c <= 57)  || (c == '.') )
		{
			// c is numeric or dot
			if(c != '.')
			{
				// c is numeric
				if(iNumPos > 3)
				{
					iHostType++;
					break;
				}
				Num[iNumPos] = c;
				Num[iNumPos + 1] = 0;
				iNumPos ++;
			}
			else
			{
				iNumPos = 0;
				iDots++;
				iIPElement = atol(Num);
				if(iIPElement > 256 || iDots > 3)
				{
					return 0; // error invalid IP
				}
			}
		}
		else
		{

			break; // this is an alpha numeric address type
		}
	}

	if(c == 0 && iHostType == 0 && iDots == 3)
	{
		iIPElement = atol(Num);
		if(iIPElement > 256)
		{
			return 0; // error invalid IP
		}
	}
	else
	{
		iHostType++;
	}

	if(iHostType > 0)
	{
		HostEntry = gethostbyname(name);
		if(HostEntry)
		{

			*(address) = *((u_long*)HostEntry->h_addr_list[0]);

			//*(address) = (unsigned long)HostEntry->h_addr_list[0];
			return 1; // Error
		}
		else
		{
			return 0; // OK
		}
	}

	else // numeric address - no need for DNS resolve
	{
		*(address) = inet_addr(name);
		return 1;

	}
	return 0;
}

#endif /* SSL_WRAPPER_H_ */
