#include "demo_volcengine_rtclite.h"

#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

#include "VolcEngineRTCLite.h"
#include "utility/RtcBotUtils.h"
#include "utility/log.h"
#include "volcengine_audio.h"
#ifdef ENABLE_VIDEO
#include "volcengine_video.h"
#endif

struct engine_context_t {
    byte_rtc_engine_t engine;
    rtc_room_info_t* room_info;
    char remote_uid[128];
    Volcengine_AudioContext* audioContext;
    audio_codec_type_e audio_codec;
#ifdef ENABLE_VIDEO
    Volcengine_VideoContext* videoContext;
    video_codec_type_e video_codec;
#endif
    bool joined;
    bool running;
};
typedef struct engine_context_t engine_context_t;

engine_context_t* g_context = NULL;

static void* console_listener(void* arg)
{
    engine_context_t* context = (engine_context_t*)arg;
    printf("Press 'q' and Enter to quit...\n");

    while (context->running) {
        int c = getchar();
        if (c == 'q' || c == 'Q') {
            context->running = false;
            break;
        }
    }
    return NULL;
}

static engine_context_t* get_engine_context() { return g_context; }

static void byte_rtc_on_join_room_success(byte_rtc_engine_t engine, const char* room,
                                          int elapsed_ms, bool rejoin)
{
    RTCL_LOGI("join room success %s elapsed %d ms\n", room, elapsed_ms);
    engine_context_t* context = (engine_context_t*)byte_rtc_get_user_data(engine);
    if (context) {
        context->joined = true;
    }
}

static void byte_rtc_on_user_joined(byte_rtc_engine_t engine, const char* room, const char* uid,
                                    int elapsed_ms)
{
    RTCL_LOGI("remote user joined %s:%s\n", room, uid);
    engine_context_t* context = (engine_context_t*)byte_rtc_get_user_data(engine);
    if (context && uid) {
        strncpy(context->remote_uid, uid, sizeof(context->remote_uid) - 1);
        context->remote_uid[sizeof(context->remote_uid) - 1] = '\0';
    }
}
static void byte_rtc_on_user_offline(byte_rtc_engine_t engine, const char* room, const char* uid,
                                     int reason)
{
    RTCL_LOGI("remote user offline %s:%s reason:%d\n", room, uid, reason);
    engine_context_t* context = (engine_context_t*)byte_rtc_get_user_data(engine);
}
static void byte_rtc_on_user_mute_audio(byte_rtc_engine_t engine, const char* room, const char* uid,
                                        int muted)
{
    RTCL_LOGI("remote user %s audio %s\n", uid, muted ? "muted" : "unmuted");
}
static void byte_rtc_on_user_mute_video(byte_rtc_engine_t engine, const char* room, const char* uid,
                                        int muted)
{
    RTCL_LOGI("remote user %s video %s\n", uid, muted ? "muted" : "unmuted");
}

static void byte_rtc_on_room_error(byte_rtc_engine_t engine, const char* room, int code,
                                   const char* msg)
{
    RTCL_LOGE("room error %s code:%d msg:%s\n", room, code, msg ? msg : "");
}

static void byte_rtc_on_audio_data(byte_rtc_engine_t engine, const char* room, const char* uid,
                                   uint16_t sent_ts, audio_data_type_e codec, const void* data_ptr,
                                   size_t data_len)
{
    engine_context_t* context = (engine_context_t*)byte_rtc_get_user_data(engine);
    if (!context || !context->audioContext || !data_ptr || data_len == 0 || !context->running) {
        return;
    }

    volcengine_audio_callback(codec, data_ptr, data_len);
}

#ifdef ENABLE_VIDEO
static void byte_rtc_on_video_data(byte_rtc_engine_t engine, const char* room, const char* uid,
                                   uint16_t sent_ts, video_data_type_e codec, int is_key_frame,
                                   const void* data_ptr, size_t data_len)
{
    RTCL_LOGI("video data received len:%zu\n", data_len);
}
#endif

static void on_subtitle_message_received(byte_rtc_engine_t engine, const cJSON* root)
{
    if (!root) return;

    cJSON* type_obj = cJSON_GetObjectItem(root, "type");
    if (type_obj && strcmp("subtitle", cJSON_GetStringValue(type_obj)) == 0) {
        cJSON* data_obj_arr = cJSON_GetObjectItem(root, "data");
        if (!data_obj_arr) return;

        cJSON* obji = NULL;
        cJSON_ArrayForEach(obji, data_obj_arr)
        {
            cJSON* user_id_obj = cJSON_GetObjectItem(obji, "userId");
            cJSON* text_obj = cJSON_GetObjectItem(obji, "text");
            if (user_id_obj && text_obj) {
                RTCL_LOGI("subtitle:%s:%s\n", cJSON_GetStringValue(user_id_obj),
                          cJSON_GetStringValue(text_obj));
            }
        }
    }
}

static void on_function_calling_message_received(byte_rtc_engine_t engine, const cJSON* root,
                                                 const char* json_str)
{
    RTCL_LOGD("function calling message received\n");
}

static void on_message_received(byte_rtc_engine_t engine, const char* room, const char* uid,
                                const uint8_t* message, int size, bool binary)
{
    if (!message || size <= 8) {
        RTCL_LOGE("invalid message\n");
        return;
    }

    char message_buffer[4096];
    size_t copy_size = size < sizeof(message_buffer) ? size : sizeof(message_buffer) - 1;
    memcpy(message_buffer, message, copy_size);
    message_buffer[copy_size] = '\0';

    cJSON* root = cJSON_Parse(message_buffer + 8);
    if (!root) {
        RTCL_LOGE("parse message failed\n");
        return;
    }

    if (memcmp(message, "subv", 4) == 0) {
        on_subtitle_message_received(engine, root);
    } else if (memcmp(message, "tool", 4) == 0) {
        on_function_calling_message_received(engine, root, message_buffer + 8);
    } else {
        RTCL_LOGE("unknown message type\n");
    }

    cJSON_Delete(root);
}

static void on_fini_notify(byte_rtc_engine_t engine)
{
    RTCL_LOGD("fini notify\n");
    engine_context_t* context = (engine_context_t*)byte_rtc_get_user_data(engine);
    if (!context) {
        context->joined = false;
        context->running = false;
    }
}

static void on_key_frame_gen_req(byte_rtc_engine_t engine, const char* room, const char* uid) {}

static int rtc_audio_send(uint8_t* audio_data, size_t data_size)
{
    engine_context_t* context = get_engine_context();
    if (!context || !context->running || !context->joined) return -1;

    audio_frame_info_t audio_frame_info = {.data_type = context->audio_codec};

    byte_rtc_send_audio_data(context->engine, context->room_info->room_id, audio_data, data_size,
                             &audio_frame_info);
    return 0;
}

#ifdef ENABLE_VIDEO
static int rtc_video_send(unsigned char* buffer, unsigned int len)
{
    engine_context_t* context = get_engine_context();
    if (!context || !context->joined || !context->running || !buffer || len == 0) return -1;

    video_frame_info_t video_frame_info = {.data_type = VIDEO_DATA_TYPE_H264,
                                           .frame_rate = 10,
                                           .frame_type = VIDEO_FRAME_AUTO_DETECT,
                                           .stream_type = VIDEO_STREAM_LOW};

    byte_rtc_send_video_data(context->engine, context->room_info->room_id, buffer, len,
                             &video_frame_info);
    return 0;
}
#endif

static int init_audio_context(engine_context_t* context)
{
    int ret;
    Volcengine_AudioContext* audioContext =
        (Volcengine_AudioContext*)malloc(sizeof(Volcengine_AudioContext));
    if (!audioContext) {
        RTCL_LOGE("allocate audio context failed\n");
        return -1;
    }

    memset(audioContext, 0, sizeof(Volcengine_AudioContext));
    ret = volcengine_audio_init(audioContext);
    if (ret != 0) {
        RTCL_LOGE("volcengine_audio_init failed\n");
        free(audioContext);
        return -1;
    }

    volcengine_audio_set_stream_cb(rtc_audio_send);
    context->audioContext = audioContext;
#if (AUDIO_USE_STDOPUS == 1)
    context->audio_codec = AUDIO_CODEC_TYPE_OPUS;
#else
    context->audio_codec = AUDIO_CODEC_TYPE_AACLC;
#endif
    RTCL_LOGD("volcengine_audio_init success\n");
    return 0;
}

#ifdef ENABLE_VIDEO
static int init_video_context(engine_context_t* context)
{
    int ret;
    Volcengine_VideoContext* videoContext =
        (Volcengine_VideoContext*)malloc(sizeof(Volcengine_VideoContext));
    if (!videoContext) {
        RTCL_LOGE("allocate video context failed\n");
        return -1;
    }

    memset(videoContext, 0, sizeof(Volcengine_VideoContext));
    ret = volcengine_video_init(videoContext);
    if (ret != 0) {
        RTCL_LOGE("volcengine_video_init failed\n");
        free(videoContext);
        return -1;
    }

    volcengine_video_register_stream_cb(rtc_video_send);
    context->videoContext = videoContext;
    context->video_codec = VIDEO_CODEC_TYPE_H264;
    RTCL_LOGD("volcengine_video_init success\n");
    return 0;
}
#endif

static void setup_event_handlers(byte_rtc_event_handler_t* handler)
{
    memset(handler, 0, sizeof(byte_rtc_event_handler_t));
    handler->on_join_room_success = byte_rtc_on_join_room_success;
    handler->on_room_error = byte_rtc_on_room_error;
    handler->on_user_joined = byte_rtc_on_user_joined;
    handler->on_user_offline = byte_rtc_on_user_offline;
    handler->on_user_mute_audio = byte_rtc_on_user_mute_audio;
    handler->on_user_mute_video = byte_rtc_on_user_mute_video;
    handler->on_audio_data = byte_rtc_on_audio_data;
#ifdef ENABLE_VIDEO
    handler->on_video_data = byte_rtc_on_video_data;
#endif
    handler->on_key_frame_gen_req = on_key_frame_gen_req;
    handler->on_message_received = on_message_received;
    handler->on_fini_notify = on_fini_notify;
}

static void cleanup_resources(engine_context_t* context)
{
    if (!context) return;

#ifdef ENABLE_VIDEO
    if (context->videoContext) {
        volcengine_video_deinit(context->videoContext);
        RTCL_LOGD("volcengine_video_deinit success\n");
        free(context->videoContext);
    }
#endif

    if (context->audioContext) {
        volcengine_audio_deinit(context->audioContext);
        RTCL_LOGD("volcengine_audio_deinit success\n");
        free(context->audioContext);
    }

    if (context->room_info) {
        free(context->room_info);
    }
}

static int byte_rtc_task(engine_context_t* context)
{
    if (!context) return -1;

    int ret = 0;
    rtc_room_info_t* room_info = NULL;

    room_info = (rtc_room_info_t*)calloc(1, sizeof(rtc_room_info_t));
    if (!room_info) {
        RTCL_LOGE("allocate room info failed\n");
        goto cleanup;
    }

    ret = start_voice_bot(room_info);
    if (ret != 0) {
        RTCL_LOGE("start voice bot failed\n");
        goto cleanup;
    }

    if (init_audio_context(context) != 0) {
        goto cleanup;
    }

#ifdef ENABLE_VIDEO
    if (init_video_context(context) != 0) {
        goto cleanup;
    }
#endif

    context->room_info = room_info;
    context->running = true;

    pthread_t console_thread;
    if (pthread_create(&console_thread, NULL, console_listener, context) != 0) {
        RTCL_LOGE("Failed to create console listener thread\n");
        return -1;
    }

    byte_rtc_event_handler_t handler;
    setup_event_handlers(&handler);

    context->engine = byte_rtc_create(room_info->app_id, &handler);
    byte_rtc_config_log(context->engine, MOUNT_PATH "rtclog/", 1024 * 1000, 10);
    byte_rtc_set_log_level(context->engine, BYTE_RTC_LOG_LEVEL_ERROR);

    byte_rtc_init(context->engine);
    byte_rtc_set_audio_codec(context->engine, context->audio_codec);
#ifdef ENABLE_VIDEO
    byte_rtc_set_video_codec(context->engine, context->video_codec);
#endif
    byte_rtc_set_user_data(context->engine, context);

    byte_rtc_room_options_t options = {
        .auto_subscribe_audio = 1,
        .auto_subscribe_video = 0,
        .auto_publish_audio = 1,
#ifdef ENABLE_VIDEO
        .auto_publish_video = 1,
#else
        .auto_publish_video = 0,
#endif
    };

    RTCL_LOGD("room_id: %s, uid:%s\n", room_info->room_id, room_info->uid);
    byte_rtc_join_room(context->engine, room_info->room_id, room_info->uid, room_info->token,
                       &options);
    RTCL_LOGD("join room ok\n");

    volcengine_audio_start(context->audioContext);
    RTCL_LOGD("audio start ok\n");

#ifdef ENABLE_VIDEO
    volcengine_video_start(context->videoContext);
    RTCL_LOGD("video start ok\n");
#endif

    while (context->running) {
        usleep(100 * 1000);
    }

    pthread_join(console_thread, NULL);

    RTCL_LOGD("... quit\n");
    byte_rtc_leave_room(context->engine, room_info->room_id);
    usleep(200 * 1000);
    byte_rtc_fini(context->engine);
    usleep(200 * 1000);
    byte_rtc_destory(context->engine);

    ret = stop_voice_bot(room_info);
    if (ret != 0) {
        RTCL_LOGE("stop voice bot failed\n");
    }

    volcengine_audio_stop(context->audioContext);

#ifdef ENABLE_VIDEO
    volcengine_video_stop(context->videoContext);
#endif

cleanup:
    cleanup_resources(context);
    if (context) {
        free(context);
    }
    g_context = NULL;

    RTCL_LOGI("... finished\n");
    return ret;
}

int main(int argc, const char* argv[])
{
    RTCL_LOGI("volcengine_rtclite_demo starting...\n");

    g_context = (engine_context_t*)calloc(1, sizeof(engine_context_t));
    if (!g_context) {
        RTCL_LOGE("allocate context failed\n");
        return -1;
    }

    int ret = byte_rtc_task(g_context);

    RTCL_LOGI("volcengine_rtclite_demo exiting with code:%d\n", ret);
    return ret;
}