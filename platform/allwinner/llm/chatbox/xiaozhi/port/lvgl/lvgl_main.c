#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "fonts/include/font_awesome_symbols.h"
#include "fonts/include/font_emoji.h"
#include "log.h"
#include "lv_drivers/display/sunxifb.h"
#include "lv_drivers/indev/evdev.h"
#include "lvgl/demos/lv_demos.h"
#include "lvgl/lvgl.h"
#include "mutex.h"
#include "task.h"

struct DisplayFonts {
    const lv_font_t* text_font;
    const lv_font_t* icon_font;
    const lv_font_t* emoji_font;
};

struct ThemeColors {
    lv_color_t background;
    lv_color_t text;
    lv_color_t chat_background;
    lv_color_t user_bubble;
    lv_color_t assistant_bubble;
    lv_color_t system_bubble;
    lv_color_t system_text;
    lv_color_t border;
    lv_color_t low_battery;
};

struct chatbox_obj {
    // screen
    lv_obj_t* container_;
    //
    lv_obj_t* emotion_label_;
    lv_obj_t* network_label_;
    lv_obj_t* status_label_;
    lv_obj_t* notification_label_;
    lv_obj_t* mute_label_;
    lv_obj_t* battery_label_;
    lv_obj_t* chat_message_label_;
    lv_obj_t* low_battery_popup_;
    struct ThemeColors current_theme;
    struct DisplayFonts fonts_;
};

LV_FONT_DECLARE(font_puhui_14_1);
LV_FONT_DECLARE(font_awesome_14_1);

static struct ch_mutex* lv_mutex;
static struct chatbox_obj* lvgl_obj_priv;
static struct thread* lvgl_app_thread;

static void lvgl_init_freetype(void) {}

static void lvgl_init_style(void) {}

static void lvgl_init_fonts(struct chatbox_obj* obj)
{
    struct DisplayFonts* fonts = &obj->fonts_;
    fonts->text_font = &font_puhui_14_1;
    fonts->icon_font = &font_awesome_14_1;
    fonts->emoji_font = font_emoji_32_init();
}

static void lvgl_init_themecolor(struct chatbox_obj* obj, int is_dark)
{
    struct ThemeColors* theme = &obj->current_theme;
    if (is_dark) {
        theme->background = lv_color_hex(0x121212);
        theme->text = lv_color_white();
        theme->chat_background = lv_color_hex(0x1E1E1E);
        theme->user_bubble = lv_color_hex(0x1A6C37);
        theme->assistant_bubble = lv_color_hex(0x333333);
        theme->system_bubble = lv_color_hex(0x2A2A2A);
        theme->system_text = lv_color_hex(0xAAAAAA);
        theme->border = lv_color_hex(0x333333);
        theme->low_battery = lv_color_hex(0xFF0000);
    } else {
        theme->background = lv_color_white();
        theme->text = lv_color_black();
        theme->chat_background = lv_color_hex(0xEEE9E9);
        theme->user_bubble = lv_color_hex(0x95EC69);
        theme->assistant_bubble = lv_color_white();
        theme->system_bubble = lv_color_hex(0xE0E0E0);
        theme->system_text = lv_color_hex(0x666666);
        theme->border = lv_color_hex(0xE0E0E0);
        theme->low_battery = lv_color_black();
    }
}

static void screen_onclicked_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
}

static void lvgl_app_obj_setting(void)
{
    lvgl_obj_priv = (struct chatbox_obj*)malloc(sizeof(struct chatbox_obj));
    if (!lvgl_obj_priv) {
        CHATBOX_ERROR("Failed to allocate memory for chatbox object");
        return;
    }

    lvgl_init_freetype();
    lvgl_init_style();
    lvgl_init_themecolor(lvgl_obj_priv, 0);
    lvgl_init_fonts(lvgl_obj_priv);

    lv_obj_t* screen = lv_scr_act();
    lv_obj_set_style_text_font(screen, lvgl_obj_priv->fonts_.text_font, 0);
    lv_obj_set_style_text_color(screen, lvgl_obj_priv->current_theme.text, 0);
    lv_obj_set_style_bg_color(screen, lvgl_obj_priv->current_theme.background, 0);

    lvgl_obj_priv->container_ = lv_obj_create(screen);
    lv_obj_set_size(lvgl_obj_priv->container_, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_flex_flow(lvgl_obj_priv->container_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(lvgl_obj_priv->container_, 0, 0);
    lv_obj_set_style_border_width(lvgl_obj_priv->container_, 0, 0);
    lv_obj_set_style_pad_row(lvgl_obj_priv->container_, 0, 0);
    lv_obj_set_style_bg_color(lvgl_obj_priv->container_, lvgl_obj_priv->current_theme.background,
                              0);
    lv_obj_set_style_border_color(lvgl_obj_priv->container_, lvgl_obj_priv->current_theme.border,
                                  0);

    lv_obj_t* status_bar_ = lv_obj_create(lvgl_obj_priv->container_);
    lv_obj_set_size(status_bar_, LV_HOR_RES, lvgl_obj_priv->fonts_.icon_font->line_height);
    lv_obj_set_style_radius(status_bar_, 0, 0);
    lv_obj_set_style_bg_color(status_bar_, lvgl_obj_priv->current_theme.background, 0);
    lv_obj_set_style_text_color(status_bar_, lvgl_obj_priv->current_theme.text, 0);
    lv_obj_set_flex_flow(status_bar_, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_all(status_bar_, 0, 0);
    lv_obj_set_style_border_width(status_bar_, 0, 0);
    lv_obj_set_style_pad_column(status_bar_, 0, 0);
    lv_obj_set_style_pad_left(status_bar_, 2, 0);
    lv_obj_set_style_pad_right(status_bar_, 2, 0);

    lvgl_obj_priv->network_label_ = lv_label_create(status_bar_);
    lv_label_set_text(lvgl_obj_priv->network_label_, FONT_AWESOME_WIFI);
    lv_obj_set_style_text_font(lvgl_obj_priv->network_label_, lvgl_obj_priv->fonts_.icon_font, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->network_label_, lvgl_obj_priv->current_theme.text,
                                0);

    lvgl_obj_priv->notification_label_ = lv_label_create(status_bar_);
    lv_obj_set_flex_grow(lvgl_obj_priv->notification_label_, 1);
    lv_obj_set_style_text_align(lvgl_obj_priv->notification_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->notification_label_,
                                lvgl_obj_priv->current_theme.text, 0);
    lv_label_set_text(lvgl_obj_priv->notification_label_, "");
    lv_obj_add_flag(lvgl_obj_priv->notification_label_, LV_OBJ_FLAG_HIDDEN);

    lvgl_obj_priv->status_label_ = lv_label_create(status_bar_);
    lv_obj_set_flex_grow(lvgl_obj_priv->status_label_, 1);
    lv_label_set_long_mode(lvgl_obj_priv->status_label_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(lvgl_obj_priv->status_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->status_label_, lvgl_obj_priv->current_theme.text, 0);
    lv_label_set_text(lvgl_obj_priv->status_label_, "初始化...");

    lvgl_obj_priv->mute_label_ = lv_label_create(status_bar_);
    lv_label_set_text(lvgl_obj_priv->mute_label_, "");
    lv_obj_set_style_text_font(lvgl_obj_priv->mute_label_, lvgl_obj_priv->fonts_.icon_font, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->mute_label_, lvgl_obj_priv->current_theme.text, 0);

    lvgl_obj_priv->battery_label_ = lv_label_create(status_bar_);
    lv_label_set_text(lvgl_obj_priv->battery_label_, FONT_AWESOME_BATTERY_FULL);
    lv_obj_set_style_text_font(lvgl_obj_priv->battery_label_, lvgl_obj_priv->fonts_.icon_font, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->battery_label_, lvgl_obj_priv->current_theme.text,
                                0);

    lv_obj_t* content_ = lv_obj_create(lvgl_obj_priv->container_);
    lv_obj_set_scrollbar_mode(content_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_radius(content_, 0, 0);
    lv_obj_set_width(content_, LV_HOR_RES);
    //lv_obj_set_height(content_, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(content_, 1);
    lv_obj_set_style_pad_all(content_, 5, 0);
    lv_obj_set_style_bg_color(content_, lvgl_obj_priv->current_theme.chat_background, 0);
    lv_obj_set_style_border_color(content_, lvgl_obj_priv->current_theme.border, 0);
    lv_obj_set_flex_flow(content_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_SPACE_EVENLY);

    lvgl_obj_priv->emotion_label_ = lv_label_create(content_);
    lv_obj_set_style_text_font(lvgl_obj_priv->emotion_label_, &font_awesome_14_1, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->emotion_label_, lvgl_obj_priv->current_theme.text,
                                0);
    lv_label_set_text(lvgl_obj_priv->emotion_label_, FONT_AWESOME_AI_CHIP);

    lvgl_obj_priv->chat_message_label_ = lv_label_create(content_);
    lv_label_set_text(lvgl_obj_priv->chat_message_label_, "");
    lv_obj_set_style_text_font(lvgl_obj_priv->emotion_label_, &font_awesome_14_1, 0);
    lv_obj_set_width(lvgl_obj_priv->chat_message_label_, LV_HOR_RES * 0.9);
    lv_label_set_long_mode(lvgl_obj_priv->chat_message_label_, LV_LABEL_LONG_SCROLL);
    lv_obj_set_style_text_align(lvgl_obj_priv->chat_message_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(lvgl_obj_priv->chat_message_label_,
                                lvgl_obj_priv->current_theme.text, 0);

    lvgl_obj_priv->low_battery_popup_ = lv_obj_create(screen);
    lv_obj_set_scrollbar_mode(lvgl_obj_priv->low_battery_popup_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_size(lvgl_obj_priv->low_battery_popup_, LV_HOR_RES * 0.9,
                    lvgl_obj_priv->fonts_.text_font->line_height * 2);
    lv_obj_align(lvgl_obj_priv->low_battery_popup_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(lvgl_obj_priv->low_battery_popup_,
                              lvgl_obj_priv->current_theme.low_battery, 0);
    lv_obj_set_style_radius(lvgl_obj_priv->low_battery_popup_, 10, 0);

    lv_obj_t* low_battery_label = lv_label_create(lvgl_obj_priv->low_battery_popup_);
    lv_label_set_text(low_battery_label, "Low battery, please charge");
    lv_obj_set_style_text_color(low_battery_label, lv_color_white(), 0);
    lv_obj_center(low_battery_label);
    lv_obj_add_flag(lvgl_obj_priv->low_battery_popup_, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(screen, screen_onclicked_event_cb, LV_EVENT_CLICKED, NULL);
}

uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if (start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = ((uint64_t)tv_start.tv_sec * 1000000 + (uint64_t)tv_start.tv_usec) / 1000;
    }

    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms = ((uint64_t)tv_now.tv_sec * 1000000 + (uint64_t)tv_now.tv_usec) / 1000;

    return (uint32_t)(now_ms - start_ms);
}

static void app_lvgl_main(void* data)
{
    (void)data;

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    uint32_t rotated = LV_DISP_ROT_90;

    lv_init();
    sunxifb_init(rotated);

    static uint32_t width, height;
    sunxifb_get_sizes(&width, &height);

    static lv_color_t* buf;
#ifdef USE_SUNXIFB_DIRECT_MODE
    buf = (lv_color_t*)sunxifb_get_buf();
#else
    buf = (lv_color_t*)sunxifb_alloc(width * height * sizeof(lv_color_t), "lv_chatbox");
#endif

    if (buf == NULL) {
        sunxifb_exit();
        CHATBOX_ERROR("Failed to allocate display buffer");
        return;
    }

    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, width * height);

    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = sunxifb_flush;
    disp_drv.hor_res = width;
    disp_drv.ver_res = height;
    disp_drv.rotated = rotated;
    disp_drv.screen_transp = 0;
#ifdef USE_SUNXIFB_DIRECT_MODE
    disp_drv.direct_mode = 1;
    disp_drv.full_refresh = 1;
#endif
#ifndef USE_SUNXIFB_G2D_ROTATE
    if (rotated != LV_DISP_ROT_NONE) disp_drv.sw_rotate = 1;
#endif
    lv_disp_drv_register(&disp_drv);

    evdev_init();
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = evdev_read;
    lv_indev_t* evdev_indev = lv_indev_drv_register(&indev_drv);
    (void)evdev_indev;

    lvgl_app_obj_setting();

    while (1) {
        mutex_lock(lv_mutex);
        lv_task_handler();
        mutex_unlock(lv_mutex);
        usleep(5000);
    }
}

int app_lvgl_start(void)
{
    CHATBOX_INFO("Starting LVGL application");
    lv_mutex = mutex_init();
    if (!lv_mutex) {
        CHATBOX_ERROR("Failed to initialize mutex");
        return -1;
    }

    lvgl_app_thread = thread_create(app_lvgl_main, NULL, "lvgl_main_loop", 4096, 18);
    if (!lvgl_app_thread) {
        CHATBOX_ERROR("Failed to create LVGL thread");
        mutex_deinit(lv_mutex);
        return -1;
    }

    return 0;
}

void app_lvgl_stop(void)
{
    CHATBOX_INFO("Stopping LVGL application");

    if (lvgl_app_thread) {
        thread_stop(lvgl_app_thread);
        lvgl_app_thread = NULL;
    }

    if (lvgl_obj_priv) {
        lv_obj_del_async(lvgl_obj_priv->container_);
        free(lvgl_obj_priv);
        lvgl_obj_priv = NULL;
    }

    if (lv_mutex) {
        mutex_deinit(lv_mutex);
        lv_mutex = NULL;
    }
}

void SetStateString(const char* str)
{
    if (!lvgl_obj_priv || !str) return;

    mutex_lock(lv_mutex);
    lv_label_set_text(lvgl_obj_priv->status_label_, str);
    mutex_unlock(lv_mutex);
}

void SetText(const char* str)
{
    if (!lvgl_obj_priv || !str) return;

    mutex_lock(lv_mutex);
    lv_label_set_text(lvgl_obj_priv->chat_message_label_, str);
    mutex_unlock(lv_mutex);
}

typedef struct {
    const char* icon;
    const char* text;
} Emotion;

static const Emotion emotions[] = {{"😶", "neutral"},   {"🙂", "happy"},   {"😆", "laughing"},
                                   {"😂", "funny"},     {"😔", "sad"},     {"😠", "angry"},
                                   {"😭", "crying"},    {"😍", "loving"},  {"😳", "embarrassed"},
                                   {"😯", "surprised"}, {"😱", "shocked"}, {"🤔", "thinking"},
                                   {"😉", "winking"},   {"😎", "cool"},    {"😌", "relaxed"},
                                   {"🤤", "delicious"}, {"😘", "kissy"},   {"😏", "confident"},
                                   {"😴", "sleepy"},    {"😜", "silly"},   {"🙄", "confused"}};

void SetEmotion(const char* emotion)
{
    if (!lvgl_obj_priv || !emotion) return;

    mutex_lock(lv_mutex);
    const char* found_icon = emotions[0].icon;
    const size_t emotions_count = sizeof(emotions) / sizeof(emotions[0]);

    for (size_t i = 0; i < emotions_count; i++) {
        if (strcmp(emotions[i].text, emotion) == 0) {
            found_icon = emotions[i].icon;
            break;
        }
    }

    lv_obj_set_style_text_font(lvgl_obj_priv->emotion_label_, lvgl_obj_priv->fonts_.emoji_font, 0);
    lv_label_set_text(lvgl_obj_priv->emotion_label_, found_icon);

    mutex_unlock(lv_mutex);
}
