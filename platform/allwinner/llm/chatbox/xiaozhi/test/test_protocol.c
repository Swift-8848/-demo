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
#include "protocol.h"
#include <stdio.h>

protocol_t *g_protocol;

static void test_protocol_rx_audio(void* user_data, const uint8_t* data, size_t size, int is_finished)
{
	printf("%s cb-\n", __func__);


}

static void test_protocol_incoming_json(void* user_data, const cJSON* root)
{
	printf("%s cb-\n", __func__);


}

static void test_protocol_audio_channel_opened(int sample_rate, int channels, void* user_data)
{
	printf("%s cb-\n", __func__);


}

static void test_protocol_audio_channel_closed(void* user_data)
{
	printf("%s cb-\n", __func__);


}

static void test_protocol_network_error(void* user_data, const char* message)
{
	printf("%s cb-\n", __func__);


}

void test_protocol_init(int argc, char *argv[])
{
	g_protocol = protocol_init(WEBSOCKET);

	if (g_protocol == NULL) {
		printf("protocol init failed.\n");
		return ;
	}

#if 1
	protocol_on_incoming_audio(g_protocol, test_protocol_rx_audio);

	protocol_on_incoming_json(g_protocol, test_protocol_incoming_json);

	protocol_on_audio_channel_opened(g_protocol, test_protocol_audio_channel_opened);

	protocol_on_audio_channel_closed(g_protocol, test_protocol_audio_channel_closed);

	protocol_on_network_error(g_protocol, test_protocol_network_error);
#endif

	printf("protocol init success.\n");
}

void test_protocol_open_audio_ch(int argc, char *argv[])
{
	if (g_protocol == NULL) {
		printf("protocol do not init. init it firstly.\n");
		return ;
	}

	if (protocol_open_audio_channel(g_protocol)) {
		printf("protocol open audio ch failed.\n");
		return ;
	}

	printf("protocol open audio ch success.\n");
}

void test_protocol_close_audio_ch(int argc, char *argv[])
{
	if (g_protocol == NULL) {
		printf("protocol do not init. init it firstly.\n");
		return ;
	}

	protocol_close_audio_channel(g_protocol);
}

void test_protocol_send_audio(int argc, char *argv[])
{
	if (g_protocol == NULL) {
		printf("protocol do not init. init it firstly.\n");
		return ;
	}

	uint8_t data[64] = {0};

	for (int i = 0; i < sizeof(data); i ++) {
		data[i] = i;
	}

	int bytes_sent = protocol_send_audio(g_protocol, data, sizeof(data));

	if (bytes_sent < 0) {
		printf("write bin failed.\n");
		return ;
	}

	printf("write audio success. bytes: %d\n", bytes_sent);
}

void test_protocol_deinit(int argc, char *argv[])
{
	if (g_protocol == NULL) {
		printf("protocol do not init. init it firstly.\n");
		return ;
	}

	if (protocol_deinit(g_protocol))
	{
		printf("protocol deinit failed.\n");
		return ;
	}

	g_protocol = NULL;

	printf("protocol deinit success.\n");
}

void main(int argc, char *argv[])
{
	test_protocol_init(0, NULL);

	test_protocol_open_audio_ch(0, NULL);

	test_protocol_close_audio_ch(0, NULL);

	test_protocol_deinit(0, NULL);
}

