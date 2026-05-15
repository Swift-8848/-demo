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
#include "mcp_server.h"
#include "protocol.h"
#include "task.h"
#include "ota.h"
#include "camera.h"

#include <stdio.h>

McpServer g_server;
void *cb_data;

protocol_t *g_protocol;

static void test_protocol_rx_audio(void* user_data, const uint8_t* data, size_t size, int is_finished)
{
	printf("%s cb-\n", __func__);


}

static void test_protocol_incoming_json(void* user_data, const cJSON* root)
{
	printf("%s cb-\n", __func__);

	printf("incoming json:%s\n", cJSON_Print(root));

	cJSON *type = cJSON_GetObjectItem(root, "type");

	if (!type) return;

#if CONFIG_IOT_PROTOCOL_MCP
	if (strcmp(type->valuestring, "mcp") == 0) {
		cJSON * payload = cJSON_GetObjectItem(root, "payload");
		if (cJSON_IsObject(payload)) {
			McpServer_ParseMessage(&g_server, payload);
		}
	}
#endif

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

int camera_capture(PropertyList* args, void* cb_data)
{

	return 0;
}

char result_message[128] = {0};
void camera_tool_func(PropertyList* args, int id, void* cb_data, char** result)
{

	/* capture */
	int ret = camera_capture(args, cb_data);

	if (ret) {
		memset(result_message, 0, sizeof(result_message));
		snprintf(result_message, sizeof(result_message), \
				"{\"success\": false, \"message\": \"Failed to capture photo\"}");
	} else {
		memset(result_message, 0, sizeof(result_message));
		snprintf(result_message, sizeof(result_message), \
				"{\"success\": true, \"message\": \"capture photo success\"}");
	}

	*result = result_message;
	return ;
}

int main(void)
{
	char *active_code_str = NULL;

	if (!active_device(&active_code_str)) {
		printf("active successfully!\n");
		if (active_code_str[0] != 0)
			printf("active code: %s\n", active_code_str);
	} else {
		printf("active failed!\n");
	}

	g_protocol = protocol_init(WEBSOCKET);

	if (g_protocol == NULL) {
		printf("protocol init failed.\n");
		return -1;
	}

#if 1
	protocol_on_incoming_audio(g_protocol, test_protocol_rx_audio);

	protocol_on_incoming_json(g_protocol, test_protocol_incoming_json);

	protocol_on_audio_channel_opened(g_protocol, test_protocol_audio_channel_opened);

	protocol_on_audio_channel_closed(g_protocol, test_protocol_audio_channel_closed);

	protocol_on_network_error(g_protocol, test_protocol_network_error);
#endif

	printf("protocol init success.\n");

	printf("protocol open audio ch...\n");

	if (protocol_open_audio_channel(g_protocol)) {
		printf("protocol open audio ch failed.\n");
		return -1;
	}

	printf("protocol open audio ch success.\n");

#if CONFIG_IOT_PROTOCOL_MCP
	/* MCP SERVER INIT */
	CHATBOX_INFO("MCP_server init.\n");
	McpServer_Init(&app_priv->server, NULL, (void *)app_priv->protocol);
	/* MCP ADD TOOLS */
	CHATBOX_INFO("MCP_server add tools.\n");
	McpServer_AddTool(&app_priv->server, &camera_tool);
#endif

	while(1) 
		thread_msleep(100);

	printf("MCP_server deinit.\n");
	McpServer_DeInit(&g_server);

	return 0;
}
