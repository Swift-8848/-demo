#ifndef __RTC_BOT_UTILS_H__
#define __RTC_BOT_UTILS_H__

#include <arpa/inet.h>
#include <cjson/cJSON.h>
#include <ctype.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include "log.h"

#define CONFIG_USE_SSL 1
#define USE_SSL CONFIG_USE_SSL

#if USE_SSL
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>
#define PORT "443"
#else
#define PORT "80"
#endif

typedef struct {
    char room_id[129];
    char uid[129];
    char app_id[25];
    char token[257];
} rtc_room_info_t;

int start_voice_bot(rtc_room_info_t *room_info);
int stop_voice_bot();
int update_voice_bot(const rtc_room_info_t *room_info, const char *command, const char *message);
int interrupt_voice_bot(const rtc_room_info_t *room_info);
int voice_bot_function_calling(const rtc_room_info_t *room_info, const char *message);

#define TOKEN_VERSION "001"
#define TOKEN_VERSION_LENGTH 3
#define APP_ID_LENGTH 24

#define PRIV_PUBLISH_STREAM 0
#define PRIV_PUBLISH_AUDIO_STREAM 1
#define PRIV_PUBLISH_VIDEO_STREAM 2
#define PRIV_PUBLISH_DATA_STREAM 3
#define PRIV_SUBSCRIBE_STREAM 4

typedef struct {
    char app_id[APP_ID_LENGTH + 1];
    char app_key[129];
    char room_id[129];
    char user_id[129];
    uint32_t issued_at;
    uint32_t nonce;
    uint32_t expire_at;
    uint32_t privileges[64];
    int privilege_count;
    unsigned char signature[SHA256_DIGEST_LENGTH];
} rtc_token_t;

int generate_rtc_token(const rtc_room_info_t *room_info, const char *app_key, rtc_token_t *token);
int serialize_rtc_token(const rtc_token_t *token, char *output, size_t output_len);
int parse_rtc_token(const char *raw, const char *app_key, rtc_token_t *token);
int verify_rtc_token(const rtc_token_t *token, const char *app_key);
void add_token_privilege(rtc_token_t *token, uint16_t privilege, uint32_t expire_ts);

#endif  // __RTC_BOT_UTILS_H__