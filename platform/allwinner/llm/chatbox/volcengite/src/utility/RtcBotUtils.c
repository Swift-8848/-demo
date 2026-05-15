#include "RtcBotUtils.h"

#include "../demo_volcengine_rtclite.h"
#include "VolcEngineRTCLite.h"
#include "base64.h"

/* 常量定义 */
#define SERVICE "rtc"                                      // 服务名称
#define VERSION "2024-12-01"                               // API版本
#define DEFAULT_CONTENT_TYPE "application/json"            // 默认内容类型
#define DEFAULT_PORT "443"                                 // 默认HTTPS端口
#define CONFIG_PATH "/etc/volcengite/rtc_bot_config.json"  // 统一配置文件路径
// #define CONFIG_PATH MOUNT_PATH "rtc_bot_config.json"  // 统一配置文件路径
#define MAX_CONFIG_LENGTH 256   // 配置项最大长度
#define MAX_BODY_LENGTH 4096    // 请求体最大长度
#define HTTP_STATUS_CODE_LEN 4  // HTTP状态码长度(3位+空字符)

/* API配置结构体 */
typedef struct {
    char access_key_id[MAX_CONFIG_LENGTH];
    char secret_access_key[MAX_CONFIG_LENGTH];
    char region[MAX_CONFIG_LENGTH];
    char host[MAX_CONFIG_LENGTH];
    char appid[MAX_CONFIG_LENGTH];
    char appkey[MAX_CONFIG_LENGTH];
    char rommid[MAX_CONFIG_LENGTH];
    char uid[MAX_CONFIG_LENGTH];
    char token[MAX_CONFIG_LENGTH];
} api_key_config_t;

/* 全局配置变量 */
static api_key_config_t api_config = {0};

/**
 * @brief 从JSON文件中加载API配置
 * @param json_root 根JSON对象
 * @return 成功返回0，失败返回-1
 */
static int load_api_config_from_json(cJSON *json_root)
{
    cJSON *api_config_json = cJSON_GetObjectItemCaseSensitive(json_root, "ApiConfig");
    if (!api_config_json) {
        RTCL_LOGE("Missing ApiConfig section in config file\n");
        return -1;
    }

    // 读取并验证配置项
#define SAFE_COPY_CONFIG(field, item_name)                                              \
    do {                                                                                \
        cJSON *item = cJSON_GetObjectItemCaseSensitive(api_config_json, item_name);     \
        if (item && cJSON_IsString(item)) {                                             \
            strncpy(api_config.field, item->valuestring, sizeof(api_config.field) - 1); \
            api_config.field[sizeof(api_config.field) - 1] = '\0';                      \
        } else {                                                                        \
            RTCL_LOGE("Missing or invalid %s in config\n", item_name);                  \
            return -1;                                                                  \
        }                                                                               \
    } while (0)

    SAFE_COPY_CONFIG(access_key_id, "Access Key ID");
    SAFE_COPY_CONFIG(secret_access_key, "Secret Access Key");
    SAFE_COPY_CONFIG(region, "Region");
    SAFE_COPY_CONFIG(host, "Host");
    SAFE_COPY_CONFIG(appid, "AppId");
    SAFE_COPY_CONFIG(appkey, "AppKey");
    SAFE_COPY_CONFIG(rommid, "RoomId");
    SAFE_COPY_CONFIG(uid, "UserId");

#undef SAFE_COPY_CONFIG

    RTCL_LOGI("API config loaded successfully\n");
    return 0;
}

/**
 * @brief 加载统一配置文件
 * @return 成功返回cJSON对象指针(需要调用者释放)，失败返回NULL
 */
static cJSON *load_unified_config()
{
    FILE *file = fopen(CONFIG_PATH, "r");
    if (!file) {
        RTCL_LOGE("Failed to open config file: %s\n", CONFIG_PATH);
        return NULL;
    }

    // 读取文件内容
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *buffer = malloc(file_size + 1);
    if (!buffer) {
        RTCL_LOGE("Memory allocation failed for config file\n");
        fclose(file);
        return NULL;
    }

    if (fread(buffer, 1, file_size, file) != file_size) {
        RTCL_LOGE("Failed to read config file\n");
        free(buffer);
        fclose(file);
        return NULL;
    }
    buffer[file_size] = '\0';
    fclose(file);

    // 解析JSON配置
    cJSON *json = cJSON_Parse(buffer);
    free(buffer);
    if (!json) {
        RTCL_LOGE("Config JSON parse error: %s\n", cJSON_GetErrorPtr());
        return NULL;
    }

    // 加载API配置部分
    if (load_api_config_from_json(json) != 0) {
        cJSON_Delete(json);
        return NULL;
    }

    return json;
}

/**
 * @brief 从配置中提取JSON对象并转换为字符串
 * @param json_root 根JSON对象
 * @param section_name 配置段名称
 * @return 成功返回JSON字符串(需要调用者释放)，失败返回NULL
 */
static char *get_config_section_string(cJSON *json_root, const char *section_name)
{
    cJSON *section = cJSON_GetObjectItemCaseSensitive(json_root, section_name);
    if (!section) {
        RTCL_LOGE("Missing %s section in config file\n", section_name);
        return NULL;
    }

    char *json_str = cJSON_PrintUnformatted(section);
    if (!json_str) {
        RTCL_LOGE("Failed to stringify %s config\n", section_name);
    }
    return json_str;
}

/**
 * @brief 计算HMAC-SHA256签名
 * @param key 密钥
 * @param key_len 密钥长度
 * @param data 要计算的数据
 * @param output 输出缓冲区(至少32字节)
 */
static void hmac_sha256(const unsigned char *key, int key_len, const char *data,
                        unsigned char *output)
{
    unsigned int len = SHA256_DIGEST_LENGTH;
    HMAC(EVP_sha256(), key, key_len, (const unsigned char *)data, strlen(data), output, &len);
}

/**
 * @brief 计算SHA256哈希
 * @param str 要计算的字符串
 * @param output 输出缓冲区(至少32字节)
 */
static void sha256(const char *str, unsigned char *output)
{
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
    SHA256_Update(&ctx, str, strlen(str));
    SHA256_Final(output, &ctx);
}

/**
 * @brief 二进制数据转十六进制字符串
 * @param bin 二进制数据
 * @param len 数据长度
 * @param hex 输出缓冲区(至少len*2+1字节)
 */
static void bin2hex(const unsigned char *bin, size_t len, char *hex)
{
    for (size_t i = 0; i < len; i++) {
        sprintf(hex + i * 2, "%02x", bin[i]);
    }
    hex[len * 2] = '\0';
}

/**
 * @brief 创建SSL连接
 * @param ctx 返回的SSL上下文
 * @param ssl 返回的SSL对象
 * @return 成功返回socket描述符，失败返回-1
 */
static int create_ssl_connection(SSL_CTX **ctx, SSL **ssl)
{
    // 初始化OpenSSL库
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();

    *ctx = SSL_CTX_new(TLS_client_method());
    if (!*ctx) {
        RTCL_LOGE("Unable to create SSL context\n");
        return -1;
    }

    // 解析目标主机地址
    struct addrinfo hints = {0}, *result;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int ret = getaddrinfo(api_config.host, DEFAULT_PORT, &hints, &result);
    if (ret != 0) {
        RTCL_LOGE("getaddrinfo error: %s\n", gai_strerror(ret));
        SSL_CTX_free(*ctx);
        return -1;
    }

    // 创建并连接socket
    int sockfd = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (sockfd < 0) {
        RTCL_LOGE("Unable to create socket\n");
        freeaddrinfo(result);
        SSL_CTX_free(*ctx);
        return -1;
    }

    // 设置socket超时(10秒)
    struct timeval timeout = {10, 0};
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    if (connect(sockfd, result->ai_addr, result->ai_addrlen) < 0) {
        RTCL_LOGE("Unable to connect to %s\n", api_config.host);
        close(sockfd);
        freeaddrinfo(result);
        SSL_CTX_free(*ctx);
        return -1;
    }
    freeaddrinfo(result);

    // 建立SSL连接
    *ssl = SSL_new(*ctx);
    SSL_set_fd(*ssl, sockfd);

    if (SSL_connect(*ssl) <= 0) {
        RTCL_LOGE("SSL_connect failed\n");
        ERR_print_errors_fp(stderr);
        SSL_free(*ssl);
        close(sockfd);
        SSL_CTX_free(*ctx);
        return -1;
    }

    return sockfd;
}

/**
 * @brief 发送HTTP请求
 * @param ssl SSL对象
 * @param method HTTP方法
 * @param path 请求路径
 * @param query 查询字符串
 * @param headers 请求头
 * @param body 请求体
 * @return 成功返回发送的字节数，失败返回-1
 */
static int send_http_request(SSL *ssl, const char *method, const char *path, const char *query,
                             const char *headers, const char *body)
{
    char request[MAX_BODY_LENGTH];
    int len = snprintf(request, sizeof(request),
                       "%s %s?%s HTTP/1.1\r\n"
                       "Host: %s\r\n"
                       "%s"
                       "Connection: close\r\n"
                       "Content-Length: %ld\r\n"
                       "\r\n"
                       "%s",
                       method, path, query, api_config.host, headers, body ? strlen(body) : 0,
                       body ? body : "");

    if (len >= sizeof(request)) {
        RTCL_LOGE("Request too large\n");
        return -1;
    }

    int sent = SSL_write(ssl, request, len);
    if (sent <= 0) {
        RTCL_LOGE("Failed to send request\n");
        return -1;
    }
    return sent;
}

/**
 * @brief 解析HTTP响应状态码
 * @param response HTTP响应头
 * @param status_code 返回状态码的缓冲区(至少4字节)
 * @return 成功返回0，失败返回-1
 */
static int parse_http_status_code(const char *response, char *status_code)
{
    // HTTP响应格式示例: "HTTP/1.1 200 OK\r\n..."
    const char *space1 = strchr(response, ' ');
    if (!space1) return -1;

    const char *space2 = strchr(space1 + 1, ' ');
    if (!space2) return -1;

    size_t code_len = space2 - (space1 + 1);
    if (code_len != 3) return -1;

    strncpy(status_code, space1 + 1, 3);
    status_code[3] = '\0';
    return 0;
}

/**
 * @brief 读取HTTP响应
 * @param ssl SSL对象
 * @return 成功返回HTTP状态码(字符串形式，如"200")，失败返回NULL
 */
static char *read_http_response(SSL *ssl)
{
    char buffer[1024];
    int bytes;
    char *response = NULL;
    size_t total_bytes = 0;
    char status_code[HTTP_STATUS_CODE_LEN] = {0};
    int header_end = 0;

    // 读取响应头
    while ((bytes = SSL_read(ssl, buffer, sizeof(buffer) - 1)) > 0) {
        if (bytes <= 0) break;

        // 确保字符串终止
        buffer[bytes] = '\0';

        // 合并响应数据
        char *new_response = realloc(response, total_bytes + bytes + 1);
        if (!new_response) {
            RTCL_LOGE("Memory allocation failed for HTTP response\n");
            free(response);
            return NULL;
        }
        response = new_response;
        memcpy(response + total_bytes, buffer, bytes + 1);
        total_bytes += bytes;

        // 检查是否已经读取完头部
        if (!header_end && strstr(response, "\r\n\r\n")) {
            header_end = 1;
            // 解析状态码
            if (parse_http_status_code(response, status_code) == 0) {
                RTCL_LOGI("HTTP response status code: %s\n", status_code);
            }

            if (strcmp(status_code, "200") != 0)
                printf("Full HTTP response:\n%.*s\n", (int)total_bytes, response);

            break;
        }
    }

    if (response) free(response);
    if (status_code[0] != '\0') {
        return strdup(status_code);
    }
    return NULL;
}

/**
 * @brief 生成请求签名
 * @param action 操作类型 ("StartVoiceChat" 或 "StopVoiceChat")
 * @param config_content 配置内容(JSON格式)
 * @param x_date 当前时间戳(ISO8601格式)
 * @param short_x_date 当前日期(YYYYMMDD格式)
 * @param auth_header 输出授权头信息
 * @param headers 输出完整头信息
 * @return 成功返回0，失败返回-1
 */
static int generate_request_signature(const char *action, const char *config_content,
                                      const char *x_date, const char *short_x_date,
                                      char *auth_header, char *headers)
{
    // 计算请求体的SHA256哈希
    unsigned char body_hash[SHA256_DIGEST_LENGTH];
    sha256(config_content, body_hash);
    char body_hash_hex[SHA256_DIGEST_LENGTH * 2 + 1];
    bin2hex(body_hash, SHA256_DIGEST_LENGTH, body_hash_hex);

    // 构造查询参数
    char query_str[256];
    snprintf(query_str, sizeof(query_str), "Action=%s&Version=%s", action, VERSION);

    // 构造规范请求
    char canonical_request[MAX_BODY_LENGTH];
    snprintf(canonical_request, sizeof(canonical_request),
             "POST\n"
             "/\n"
             "%s\n"
             "host:%s\n"
             "x-content-sha256:%s\n"
             "x-date:%s\n"
             "\n"
             "host;x-content-sha256;x-date\n"
             "%s",
             query_str, api_config.host, body_hash_hex, x_date, body_hash_hex);

    // 计算规范请求的哈希
    unsigned char hashed_canonical_request[SHA256_DIGEST_LENGTH];
    sha256(canonical_request, hashed_canonical_request);
    char hashed_canonical_request_hex[SHA256_DIGEST_LENGTH * 2 + 1];
    bin2hex(hashed_canonical_request, SHA256_DIGEST_LENGTH, hashed_canonical_request_hex);

    // 构造签名字符串
    char credential_scope[256];
    snprintf(credential_scope, sizeof(credential_scope), "%s/%s/%s/request", short_x_date,
             api_config.region, SERVICE);

    char string_to_sign[1024];
    snprintf(string_to_sign, sizeof(string_to_sign),
             "HMAC-SHA256\n"
             "%s\n"
             "%s\n"
             "%s",
             x_date, credential_scope, hashed_canonical_request_hex);

    // 计算签名密钥
    unsigned char k_date[SHA256_DIGEST_LENGTH];
    hmac_sha256((const unsigned char *)api_config.secret_access_key,
                strlen(api_config.secret_access_key), short_x_date, k_date);

    unsigned char k_region[SHA256_DIGEST_LENGTH];
    hmac_sha256(k_date, SHA256_DIGEST_LENGTH, api_config.region, k_region);

    unsigned char k_service[SHA256_DIGEST_LENGTH];
    hmac_sha256(k_region, SHA256_DIGEST_LENGTH, SERVICE, k_service);

    unsigned char k_signing[SHA256_DIGEST_LENGTH];
    hmac_sha256(k_service, SHA256_DIGEST_LENGTH, "request", k_signing);

    // 计算最终签名
    unsigned char signature[SHA256_DIGEST_LENGTH];
    hmac_sha256(k_signing, SHA256_DIGEST_LENGTH, string_to_sign, signature);
    char signature_hex[SHA256_DIGEST_LENGTH * 2 + 1];
    bin2hex(signature, SHA256_DIGEST_LENGTH, signature_hex);

    // 构造授权头
    snprintf(auth_header, 1024,
             "Authorization: HMAC-SHA256 Credential=%s/%s, "
             "SignedHeaders=host;x-content-sha256;x-date, Signature=%s\r\n",
             api_config.access_key_id, credential_scope, signature_hex);

    // 构造完整头信息
    snprintf(headers, 2048,
             "Content-Type: %s\r\n"
             "Host: %s\r\n"
             "X-Content-Sha256: %s\r\n"
             "X-Date: %s\r\n"
             "%s",
             DEFAULT_CONTENT_TYPE, api_config.host, body_hash_hex, x_date, auth_header);

    return 0;
}

/**
 * @brief 执行语音聊天API请求
 * @param action 操作类型 ("StartVoiceChat" 或 "StopVoiceChat")
 * @param config_content 配置内容(JSON格式)
 * @return 成功返回HTTP状态码(字符串形式)，失败返回NULL
 */
static char *execute_voice_chat_request(const char *action, const char *config_content)
{
    if (!config_content || strlen(config_content) == 0) {
        RTCL_LOGE("Invalid config content\n");
        return NULL;
    }

    // 获取当前时间(GMT)
    time_t now;
    time(&now);
    struct tm *tm = gmtime(&now);
    char x_date[20], short_x_date[9];
    strftime(x_date, sizeof(x_date), "%Y%m%dT%H%M%SZ", tm);
    strftime(short_x_date, sizeof(short_x_date), "%Y%m%d", tm);

    // 生成请求签名和头信息
    char auth_header[1024], headers[2048];
    if (generate_request_signature(action, config_content, x_date, short_x_date, auth_header,
                                   headers) != 0) {
        RTCL_LOGE("Failed to generate request signature\n");
        return NULL;
    }

    // 构造查询参数
    char query_str[256];
    snprintf(query_str, sizeof(query_str), "Action=%s&Version=%s", action, VERSION);

    // 创建SSL连接
    SSL_CTX *ctx = NULL;
    SSL *ssl = NULL;
    int sockfd = create_ssl_connection(&ctx, &ssl);
    if (sockfd < 0) {
        return NULL;
    }

    // 发送HTTP请求
    char *status_code = NULL;
    if (send_http_request(ssl, "POST", "/", query_str, headers, config_content) <= 0) {
        RTCL_LOGE("Failed to send request\n");
    } else {
        // 读取并解析响应
        status_code = read_http_response(ssl);
        if (!status_code) {
            RTCL_LOGE("Failed to read HTTP response\n");
        }
    }

    // 清理资源
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(sockfd);
    SSL_CTX_free(ctx);

    return status_code;
}

// Token相关辅助函数
static void pack_uint16(uint16_t x, unsigned char *buf)
{
    buf[0] = x & 0xFF;
    buf[1] = (x >> 8) & 0xFF;
}

static void pack_uint32(uint32_t x, unsigned char *buf)
{
    buf[0] = x & 0xFF;
    buf[1] = (x >> 8) & 0xFF;
    buf[2] = (x >> 16) & 0xFF;
    buf[3] = (x >> 24) & 0xFF;
}

static uint16_t unpack_uint16(const unsigned char *buf) { return buf[0] | (buf[1] << 8); }

static uint32_t unpack_uint32(const unsigned char *buf)
{
    return buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
}

static void pack_string(const char *str, unsigned char **buf, size_t *buf_len)
{
    size_t str_len = strlen(str);
    pack_uint16(str_len, *buf);
    *buf += 2;
    memcpy(*buf, str, str_len);
    *buf += str_len;
    *buf_len += 2 + str_len;
}

static void pack_bytes(const unsigned char *data, size_t data_len, unsigned char **buf,
                       size_t *buf_len)
{
    pack_uint16(data_len, *buf);
    *buf += 2;
    memcpy(*buf, data, data_len);
    *buf += data_len;
    *buf_len += 2 + data_len;
}

static int unpack_string(const unsigned char **buf, size_t *remaining, char *out, size_t out_len)
{
    if (*remaining < 2) return -1;
    uint16_t str_len = unpack_uint16(*buf);
    *buf += 2;
    *remaining -= 2;

    if (*remaining < str_len || str_len >= out_len) return -1;

    memcpy(out, *buf, str_len);
    out[str_len] = '\0';
    *buf += str_len;
    *remaining -= str_len;
    return 0;
}

static int unpack_bytes(const unsigned char **buf, size_t *remaining, unsigned char *out,
                        size_t *out_len)
{
    if (*remaining < 2) return -1;
    uint16_t data_len = unpack_uint16(*buf);
    *buf += 2;
    *remaining -= 2;

    if (*remaining < data_len || data_len > *out_len) return -1;

    memcpy(out, *buf, data_len);
    *out_len = data_len;
    *buf += data_len;
    *remaining -= data_len;
    return 0;
}

// 生成RTC Token
int generate_rtc_token(const rtc_room_info_t *room_info, const char *app_key, rtc_token_t *token)
{
    if (!room_info || !app_key || !token) {
        RTCL_LOGE("Invalid parameters for token generation\n");
        return -1;
    }

    // 初始化token结构
    memset(token, 0, sizeof(rtc_token_t));
    strncpy(token->app_id, room_info->app_id, APP_ID_LENGTH);
    strncpy(token->app_key, app_key, sizeof(token->app_key) - 1);
    strncpy(token->room_id, room_info->room_id, sizeof(token->room_id) - 1);
    strncpy(token->user_id, room_info->uid, sizeof(token->user_id) - 1);

    // 设置时间相关字段
    token->issued_at = (uint32_t)time(NULL);
    token->nonce = (uint32_t)rand();
    token->expire_at = 0;  // 默认不过期
    token->privilege_count = 0;

    RTCL_LOGI("Generated token base info: app_id=%s, room_id=%s, user_id=%s, issued_at=%u\n",
              token->app_id, token->room_id, token->user_id, token->issued_at);

    return 0;
}

// 添加权限
void add_token_privilege(rtc_token_t *token, uint16_t privilege, uint32_t expire_ts)
{
    if (!token || token->privilege_count >= 8) {
        RTCL_LOGE("Cannot add privilege, invalid token or too many privileges\n");
        return;
    }

    // 添加到权限数组
    token->privileges[token->privilege_count * 2] = privilege;
    token->privileges[token->privilege_count * 2 + 1] = expire_ts;
    token->privilege_count++;

    // 如果是发布流权限，自动添加音视频数据权限
    if (privilege == PRIV_PUBLISH_STREAM) {
        if (token->privilege_count < 6) {  // 确保有足够空间
            token->privileges[token->privilege_count * 2] = PRIV_PUBLISH_AUDIO_STREAM;
            token->privileges[token->privilege_count * 2 + 1] = expire_ts;
            token->privilege_count++;

            token->privileges[token->privilege_count * 2] = PRIV_PUBLISH_VIDEO_STREAM;
            token->privileges[token->privilege_count * 2 + 1] = expire_ts;
            token->privilege_count++;

            token->privileges[token->privilege_count * 2] = PRIV_PUBLISH_DATA_STREAM;
            token->privileges[token->privilege_count * 2 + 1] = expire_ts;
            token->privilege_count++;
        }
    }

    RTCL_LOGI("Added privilege: %u with expire_ts=%u, current privilege_count=%d\n", privilege,
              expire_ts, token->privilege_count);
}

// 打包消息
static int pack_token_message(const rtc_token_t *token, unsigned char *buf, size_t buf_size)
{
    if (!token || !buf || buf_size < 1024) {
        RTCL_LOGE("Invalid parameters for pack_token_message\n");
        return -1;
    }

    unsigned char *pos = buf;
    size_t remaining = buf_size;

    // 打包固定长度字段
    pack_uint32(token->nonce, pos);
    pos += 4;
    remaining -= 4;
    pack_uint32(token->issued_at, pos);
    pos += 4;
    remaining -= 4;
    pack_uint32(token->expire_at, pos);
    pos += 4;
    remaining -= 4;

    // 打包字符串字段
    pack_string(token->room_id, &pos, &remaining);
    pack_string(token->user_id, &pos, &remaining);

    // 打包权限字典
    if (remaining < 2 + token->privilege_count * 6) {
        RTCL_LOGE("Buffer too small for privileges\n");
        return -1;
    }

    pack_uint16(token->privilege_count, pos);
    pos += 2;
    remaining -= 2;

    for (int i = 0; i < token->privilege_count; i++) {
        pack_uint16(token->privileges[i * 2], pos);
        pos += 2;
        remaining -= 2;
        pack_uint32(token->privileges[i * 2 + 1], pos);
        pos += 4;
        remaining -= 4;
    }

    size_t msg_len = pos - buf;
    RTCL_LOGI("Packed token message, total length=%zu\n", msg_len);
    return msg_len;
}

// 序列化Token
int serialize_rtc_token(const rtc_token_t *token, char *output, size_t output_len)
{
    if (!token || !output || output_len == 0) {
        RTCL_LOGE("Invalid parameters for token serialization\n");
        return -1;
    }

    // 打包消息
    unsigned char msg_buf[1024];
    int msg_len = pack_token_message(token, msg_buf, sizeof(msg_buf));
    if (msg_len < 0) {
        RTCL_LOGE("Failed to pack token message\n");
        return -1;
    }

    // 计算签名
    unsigned char signature[SHA256_DIGEST_LENGTH];
    unsigned int sig_len = SHA256_DIGEST_LENGTH;
    HMAC(EVP_sha256(), token->app_key, strlen(token->app_key), msg_buf, msg_len, signature,
         &sig_len);

    RTCL_LOGI("Generated HMAC-SHA256 signature, length=%u\n", sig_len);

    // 打包内容和签名
    unsigned char content_buf[2048];
    unsigned char *pos = content_buf;
    size_t content_len = 0;

    pack_bytes(msg_buf, msg_len, &pos, &content_len);
    pack_bytes(signature, sig_len, &pos, &content_len);

    // Base64编码
    uint64_t base64_len;
    char *base64_buf = base64encode(content_buf, content_len, &base64_len);
    if (!base64_buf || base64_len == 0 ||
        base64_len + strlen(TOKEN_VERSION) + APP_ID_LENGTH >= output_len) {
        RTCL_LOGE("Base64 encoding failed or output buffer too small\n");
        if (base64_buf) free(base64_buf);
        return -1;
    }

    // 组合最终token字符串
    int written = snprintf(output, output_len, "%s%s%s", TOKEN_VERSION, token->app_id, base64_buf);
    if (written < 0 || (size_t)written >= output_len) {
        RTCL_LOGE("Failed to compose token string\n");
        free(base64_buf);
        return -1;
    }

    output[written] = '\0';
    RTCL_LOGI("Serialized token: %s (length=%d)\n", output, written);

    free(base64_buf);

    return 0;
}

// 解析Token
int parse_rtc_token(const char *raw, const char *app_key, rtc_token_t *token)
{
    if (!raw || !app_key || !token) {
        RTCL_LOGE("Invalid parameters for token parsing\n");
        return -1;
    }

    // 检查版本和长度
    size_t raw_len = strlen(raw);
    if (raw_len <= TOKEN_VERSION_LENGTH || strncmp(raw, TOKEN_VERSION, TOKEN_VERSION_LENGTH) != 0) {
        RTCL_LOGE("Invalid token version or length\n");
        return -1;
    }

    // Base64解码内容
    const char *base64_content = raw + TOKEN_VERSION_LENGTH + APP_ID_LENGTH;
    size_t base64_content_len = raw_len - TOKEN_VERSION_LENGTH - APP_ID_LENGTH;
    if (base64_content_len == 0) {
        RTCL_LOGE("Invalid base64 content length\n");
        return -1;
    }

    uint64_t content_len;
    unsigned char *content_buf = base64decode(base64_content, base64_content_len, &content_len);
    if (!content_buf || content_len == 0) {
        RTCL_LOGE("Base64 decode failed\n");
        if (content_buf) free(content_buf);
        return -1;
    }

    // 提取app_id
    memset(token, 0, sizeof(rtc_token_t));
    strncpy(token->app_id, raw + TOKEN_VERSION_LENGTH, APP_ID_LENGTH);
    strncpy(token->app_key, app_key, sizeof(token->app_key) - 1);

    // 解析内容和签名
    const unsigned char *pos = content_buf;
    size_t remaining = content_len;

    unsigned char msg_buf[1024];
    size_t msg_len = sizeof(msg_buf);
    if (unpack_bytes(&pos, &remaining, msg_buf, &msg_len) != 0) {
        RTCL_LOGE("Failed to unpack message bytes\n");
        free(content_buf);
        return -1;
    }

    size_t sig_len = remaining;
    if (sig_len != SHA256_DIGEST_LENGTH) {
        RTCL_LOGE("Invalid signature length: %zu\n", sig_len);
        free(content_buf);
        return -1;
    }
    memcpy(token->signature, pos, sig_len);

    // 解析消息字段
    pos = msg_buf;
    remaining = msg_len;

    token->nonce = unpack_uint32(pos);
    pos += 4;
    remaining -= 4;
    token->issued_at = unpack_uint32(pos);
    pos += 4;
    remaining -= 4;
    token->expire_at = unpack_uint32(pos);
    pos += 4;
    remaining -= 4;

    if (unpack_string(&pos, &remaining, token->room_id, sizeof(token->room_id)) != 0 ||
        unpack_string(&pos, &remaining, token->user_id, sizeof(token->user_id)) != 0) {
        RTCL_LOGE("Failed to unpack room_id or user_id\n");
        free(content_buf);
        return -1;
    }

    // 解析权限
    if (remaining < 2) {
        RTCL_LOGE("Invalid remaining length for privileges\n");
        free(content_buf);
        return -1;
    }

    uint16_t privilege_count = unpack_uint16(pos);
    pos += 2;
    remaining -= 2;
    token->privilege_count = privilege_count > 8 ? 8 : privilege_count;

    for (int i = 0; i < token->privilege_count && remaining >= 6; i++) {
        token->privileges[i * 2] = unpack_uint16(pos);
        pos += 2;
        remaining -= 2;
        token->privileges[i * 2 + 1] = unpack_uint32(pos);
        pos += 4;
        remaining -= 4;
    }

    RTCL_LOGI("Parsed token: app_id=%s, room_id=%s, user_id=%s, nonce=%u, issued_at=%u\n",
              token->app_id, token->room_id, token->user_id, token->nonce, token->issued_at);

    free(content_buf);
    return 0;
}

// 验证Token
int verify_rtc_token(const rtc_token_t *token, const char *app_key)
{
    if (!token || !app_key) {
        RTCL_LOGE("Invalid parameters for token verification\n");
        return -1;
    }

    // 检查过期时间
    if (token->expire_at > 0 && token->expire_at < (uint32_t)time(NULL)) {
        RTCL_LOGE("Token expired: expire_at=%u, current_time=%lu\n", token->expire_at,
                  (unsigned long)time(NULL));
        return -1;
    }

    // 重新打包消息
    unsigned char msg_buf[1024];
    int msg_len = pack_token_message(token, msg_buf, sizeof(msg_buf));
    if (msg_len < 0) {
        RTCL_LOGE("Failed to pack token message for verification\n");
        return -1;
    }

    // 计算签名
    unsigned char calculated_sig[SHA256_DIGEST_LENGTH];
    unsigned int sig_len = SHA256_DIGEST_LENGTH;
    HMAC(EVP_sha256(), app_key, strlen(app_key), msg_buf, msg_len, calculated_sig, &sig_len);

    // 比较签名
    if (memcmp(calculated_sig, token->signature, SHA256_DIGEST_LENGTH) != 0) {
        RTCL_LOGE("Token signature verification failed\n");
        return -1;
    }

    RTCL_LOGI("Token verification succeeded\n");
    return 0;
}

/**
 * @brief 启动语音机器人
 * @param room_info 房间信息结构体
 * @return 成功返回0，失败返回-1
 */
int start_voice_bot(rtc_room_info_t *room_info)
{
    // 加载统一配置文件
    cJSON *json_root = load_unified_config();
    if (!json_root) {
        RTCL_LOGE("Failed to load unified configuration\n");
        return -1;
    }

    strncpy(room_info->app_id, api_config.appid, sizeof(room_info->app_id) - 1);
    strncpy(room_info->room_id, api_config.rommid, sizeof(room_info->room_id) - 1);
    strncpy(room_info->uid, api_config.uid, sizeof(room_info->uid) - 1);

    // 获取StartVoiceChat配置
    char *start_chat_config = get_config_section_string(json_root, "StartVoiceChat");
    if (!start_chat_config) {
        RTCL_LOGE("Failed to get StartVoiceChat config\n");
        cJSON_Delete(json_root);
        return -1;
    }

    rtc_token_t token;
    if (generate_rtc_token(room_info, api_config.appkey, &token) != 0) {
        RTCL_LOGE("Failed to generate RTC token\n");
        free(start_chat_config);
        cJSON_Delete(json_root);
        return -1;
    }

    // 添加权限 (示例：发布流权限，1天后过期)
    add_token_privilege(&token, PRIV_PUBLISH_STREAM, (uint32_t)time(NULL) + 86400);
    add_token_privilege(&token, PRIV_SUBSCRIBE_STREAM, (uint32_t)time(NULL) + 86400);

    // 设置Token过期时间 (可选)
    token.expire_at = (uint32_t)time(NULL) + 86400;

    // 序列化Token
    if (serialize_rtc_token(&token, room_info->token, sizeof(room_info->token)) != 0) {
        RTCL_LOGE("Failed to serialize RTC token\n");
        free(start_chat_config);
        cJSON_Delete(json_root);
        return -1;
    }

    int ret = -1;

#if 1
    // 执行API请求
    char *status_code = execute_voice_chat_request("StartVoiceChat", start_chat_config);

    if (status_code) {
        if (status_code[0] == '2') {
            RTCL_LOGI("Voice chat started successfully (HTTP %s)\n", status_code);
            ret = 0;
        } else {
            RTCL_LOGE("Failed to start voice chat (HTTP %s)\n", status_code);
        }
        free(status_code);
    } else {
        RTCL_LOGE("Failed to start voice chat (no valid response)\n");
    }
#endif

    free(start_chat_config);
    cJSON_Delete(json_root);

    return ret;
}

/**
 * @brief 停止语音机器人
 * @return 成功返回0，失败返回-1
 */
int stop_voice_bot()
{
    // 加载统一配置文件
    cJSON *json_root = load_unified_config();
    if (!json_root) {
        RTCL_LOGE("Failed to load unified configuration\n");
        return -1;
    }

    // 获取StopVoiceChat配置
    char *stop_chat_config = get_config_section_string(json_root, "StopVoiceChat");
    if (!stop_chat_config) {
        RTCL_LOGE("Failed to get StopVoiceChat config\n");
        cJSON_Delete(json_root);
        return -1;
    }

    int ret = -1;

#if 1
    // 执行API请求
    char *status_code = execute_voice_chat_request("StopVoiceChat", stop_chat_config);

    if (status_code) {
        // 检查状态码是否为2xx
        if (status_code[0] == '2') {
            RTCL_LOGI("Voice chat stopped successfully (HTTP %s)\n", status_code);
            ret = 0;
        } else {
            RTCL_LOGE("Failed to stop voice chat (HTTP %s)\n", status_code);
        }
        free(status_code);
    } else {
        RTCL_LOGE("Failed to stop voice chat (no valid response)\n");
    }
#endif

    // 清理资源
    free(stop_chat_config);
    cJSON_Delete(json_root);

    return ret;
}
