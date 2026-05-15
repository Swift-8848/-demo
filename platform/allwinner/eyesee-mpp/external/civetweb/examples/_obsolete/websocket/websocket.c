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
/* This example uses deprecated interfaces: global websocket callbacks.
   They have been superseeded by URI specific callbacks.
   See examples/embedded_c for an up to date example.
   */

#include <stdio.h>
#include <ctype.h>
#include <string.h>

#include "civetweb.h"
#include "WebSockCallbacks.h"

int
main(void)
{
	struct mg_context *ctx = 0;
	struct mg_callbacks callback_funcs = {0};
	tWebSockContext ws_ctx;
	char inbuf[4];

	const char *server_options[] = {
	    /* document_root: The path to the test function websock.htm */
	    "document_root",
	    "../../examples/websocket",

	    /* port: use http standard to match websocket url in websock.htm:
	       ws://127.0.0.1/MyWebSock  */
	    /*       if the port is changed here, it needs to be changed in
	       websock.htm as well         */
	    "listening_ports",
	    "80",

	    NULL};

	callback_funcs.init_context = websock_init_lib;
	callback_funcs.exit_context = websock_exit_lib;

	ctx = mg_start(&callback_funcs, &ws_ctx, server_options);

	mg_set_websocket_handler(ctx,
	                         "/MyWebSock",
	                         NULL,
	                         websocket_ready_handler,
	                         websocket_data_handler,
	                         connection_close_handler,
	                         NULL);

	printf("Connect to localhost:%s/websock.htm\n",
	       mg_get_option(ctx, "listening_ports"));

	puts("Enter an (ASCII) character or * to exit:");
	for (;;) {
		fgets(inbuf, sizeof(inbuf), stdin);

		if (inbuf[0] == '*') {
			break;
		}
		inbuf[0] = toupper(inbuf[0]);
		websock_send_broadcast(ctx, inbuf, 1);
	}

	mg_stop(ctx);

	return 0;
}
