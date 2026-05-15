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
#ifndef PROTOCOL_H
#define PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <string.h>
#include "cjson/cJSON.h"

#define CONFIG_WEBSOCKET_URL "wss://api.tenclass.net/xiaozhi/v1/"
#define TOKEN "test-token"

typedef struct protocol protocol_t;

enum abort_reason {
    ABORT_REASON_NONE,
    ABORT_REASON_WAKE_WORD_DETECTED
};

enum listening_mode {
    LISTENING_MODE_AUTO_STOP,
    LISTENING_MODE_MANUAL_STOP,
    LISTENING_MODE_ALWAYS_ON
};

#ifndef NETWORK_PROTOCOL_TYPE
#define NETWORK_PROTOCOL_TYPE
typedef enum {
	WEBSOCKET,
	MQTT
} network_protocol_type;
#endif /* NETWORK_PROTOCOL_TYPE */

void protocol_on_incoming_json(protocol_t* protocol,
		void (*callback)(void* user_data, const cJSON* root));
void protocol_on_incoming_audio(protocol_t* protocol,
		void (*callback)(void* user_data, const uint8_t* data, size_t size, int is_finished));
void protocol_on_audio_channel_opened(protocol_t* protocol,
		void (*callback)(int sample_rate, int channels, void* user_data));
void protocol_on_audio_channel_closed(protocol_t* protocol,
		void (*callback)(void* user_data));
void protocol_on_network_error(protocol_t* protocol,
		void (*callback)(void* user_data, const char* message));

protocol_t *protocol_init(network_protocol_type type);
int protocol_deinit(protocol_t *protocol);

int  protocol_open_audio_channel(protocol_t *protocol);
void protocol_close_audio_channel(protocol_t* protocol);
int  protocol_is_audio_channel_opened(protocol_t* protocol);
int  protocol_send_audio(protocol_t* protocol, const uint8_t* data, size_t size);
void protocol_send_wake_word_detected(protocol_t* protocol, const char* wake_word);
void protocol_send_start_listening(protocol_t* protocol, enum listening_mode mode);
void protocol_send_stop_listening(protocol_t* protocol);
void protocol_send_abort_speaking(protocol_t* protocol, enum abort_reason reason);
void protocol_send_iot_descriptors(protocol_t* protocol, const char* descriptors);
void protocol_send_iot_states(protocol_t* protocol, const char* states);
void protocol_send_mcp_message(protocol_t* protocol, const char* payload);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif // PROTOCOL_H
