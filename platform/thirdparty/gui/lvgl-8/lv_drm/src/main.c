#include <drm_fourcc.h>
#include <getopt.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "lv_drivers/display/drm.h"
#include "lv_drivers/indev/evdev.h"
#include "lvgl/lvgl.h"

static lv_style_t rect_style;
static lv_obj_t *rect_obj;
static lv_obj_t *canvas;

static int random_in_range(int low, int high) { return low + random() % (high - low + 1); }

static void ofs_x_anim(void *img, int32_t v) { lv_img_set_offset_x(img, v); }

static void ofs_y_anim(void *img, int32_t v) { lv_img_set_offset_y(img, v); }

static void set_zoom_anim(void *img, int32_t v) { lv_img_set_zoom(img, v); }

static void my_timer(lv_timer_t *timer)
{
    if (rect_obj) {
        lv_obj_set_pos(rect_obj,
                       random_in_range(0, lv_disp_get_hor_res(lv_disp_get_default()) -
                                              lv_obj_get_width(rect_obj)),
                       random_in_range(0, lv_disp_get_ver_res(lv_disp_get_default()) -
                                              lv_obj_get_height(rect_obj)));
        lv_style_set_bg_color(&rect_style,
                              lv_color_make(random_in_range(0, 255), random_in_range(0, 255),
                                            random_in_range(0, 255)));
        lv_obj_invalidate(rect_obj);
    }

    if (canvas) {
        lv_obj_set_pos(canvas,
                       random_in_range(0, lv_disp_get_hor_res(lv_disp_get_default()) -
                                              lv_obj_get_self_width(canvas)),
                       random_in_range(0, lv_disp_get_ver_res(lv_disp_get_default()) -
                                              lv_obj_get_self_height(canvas)));
        lv_obj_invalidate(canvas);
    }
}

static void lv_test_gif(const char *path)
{
    static lv_obj_t *gif_img;
    gif_img = lv_gif_create(lv_scr_act());
    lv_gif_set_src(gif_img, path);
    lv_obj_center(gif_img);
}

static void lv_test_rect(void)
{
    lv_style_init(&rect_style);
    lv_style_set_bg_color(&rect_style, lv_color_hex(0x000000));
    lv_style_set_bg_opa(&rect_style, LV_OPA_50);
    lv_style_set_border_width(&rect_style, 0);
    lv_style_set_radius(&rect_style, 0);

    rect_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(rect_obj, lv_disp_get_hor_res(lv_disp_get_default()) * 0.4,
                    lv_disp_get_ver_res(lv_disp_get_default()) * 0.4);
    lv_obj_add_style(rect_obj, &rect_style, 0);
    lv_obj_align(rect_obj, LV_ALIGN_TOP_LEFT, 0, 0);
}

static void lv_test_bmp(const char *path, const char *base_path)
{
    static lv_obj_t *bmp_img;
    bmp_img = lv_img_create(lv_scr_act());
    lv_img_set_src(bmp_img, path);
    lv_obj_center(bmp_img);

    char no_bmp_path[256];
    snprintf(no_bmp_path, sizeof(no_bmp_path), "A:%s/no.bmp", base_path);

    if (strcmp(lv_img_get_src(bmp_img), no_bmp_path) != 0) {
        static lv_anim_t bmp_anim;
        lv_anim_init(&bmp_anim);
        lv_anim_set_var(&bmp_anim, bmp_img);
        lv_anim_set_time(&bmp_anim, 3000);
        lv_anim_set_playback_time(&bmp_anim, 500);
        lv_anim_set_repeat_count(&bmp_anim, LV_ANIM_REPEAT_INFINITE);

        lv_anim_set_exec_cb(&bmp_anim, ofs_x_anim);
        lv_anim_set_values(&bmp_anim, 0, lv_obj_get_self_width(bmp_img));
        lv_anim_start(&bmp_anim);

        lv_anim_set_exec_cb(&bmp_anim, ofs_y_anim);
        lv_anim_set_values(&bmp_anim, 0, lv_obj_get_self_height(bmp_img));
        lv_anim_start(&bmp_anim);
    }
}

static void lv_test_png(const char *path, const char *base_path)
{
    static lv_obj_t *png_img;
    png_img = lv_img_create(lv_scr_act());
    lv_img_set_src(png_img, path);
    lv_obj_center(png_img);

    char no_png_path[256];
    snprintf(no_png_path, sizeof(no_png_path), "A:%s/no.png", base_path);

    if (strcmp(lv_img_get_src(png_img), no_png_path) != 0) {
        static lv_anim_t png_anim;
        lv_anim_init(&png_anim);
        lv_anim_set_var(&png_anim, png_img);
        lv_anim_set_time(&png_anim, 3000);
        lv_anim_set_playback_time(&png_anim, 500);
        lv_anim_set_repeat_count(&png_anim, LV_ANIM_REPEAT_INFINITE);

        lv_anim_set_exec_cb(&png_anim, set_zoom_anim);
        lv_anim_set_values(&png_anim, 64, 1024);
        lv_anim_start(&png_anim);
    }
}

static void lv_test_canvas(const char *path)
{
    static lv_color_t *cbuf;
    cbuf = (lv_color_t *)sunxifb_mem_alloc(LV_CANVAS_BUF_SIZE_TRUE_COLOR(200, 300),
                                           "lv_drm_test_canvas");

    canvas = lv_canvas_create(lv_scr_act());
    lv_canvas_set_buffer(canvas, cbuf, 200, 300, LV_IMG_CF_TRUE_COLOR_CHROMA_KEYED);
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_draw_img_dsc_t img_dst;
    lv_draw_img_dsc_init(&img_dst);
    lv_canvas_draw_img(canvas, 0, 0, path, &img_dst);
}

void print_usage(const char *prog_name)
{
    printf("Usage: %s [options]\n", prog_name);
    printf("Options:\n");
    printf("  -g <num>    GIF index, range is 0~11, 11 is no show gif\n");
    printf("  -b <num>    BMP index, range is 0~2, 2 is no show bmp\n");
    printf("  -p <num>    PNG index, range is 0~3, 3 is no show png\n");
    printf("  -f <num>    Format, range is 0~3 (0=ARGB8888, 1=ARGB4444, 2=ARGB5555, 3=RGB565)\n");
    printf("  -d <path>   Base directory path for files (default: /usr/share/)\n");
    printf("\nExample:\n");
    printf("  %s -g 5 -b 0 -p 1 -f 0 -d /custom/path/\n", prog_name);
}

int main(int argc, char *argv[])
{
    lv_disp_drv_t disp_drv;
    lv_indev_drv_t indev_drv;

    uint32_t rotated = LV_DISP_ROT_NONE;
    uint32_t gif_index = 5, bmp_index = 0, png_index = 1, format_index = 0;
    const char *base_path = "/usr/share/";

    // Process command line arguments
    int opt;
    while ((opt = getopt(argc, argv, "g:b:p:f:d:h")) != -1) {
        switch (opt) {
        case 'g':
            gif_index = atoi(optarg);
            break;
        case 'b':
            bmp_index = atoi(optarg);
            break;
        case 'p':
            png_index = atoi(optarg);
            break;
        case 'f':
            format_index = atoi(optarg);
            break;
        case 'd':
            base_path = optarg;
            break;
        case 'h':
        default:
            print_usage(argv[0]);
            return 0;
        }
    }

    // Build file paths
    char gif_path[256], bmp_path[256], png_path[256], canvas_path[256];

    const char *gif_files[] = {"240x320.gif",  "313x235.gif",  "320x480.gif",   "409x409.gif",
                               "658x494.gif",  "800x480.gif",  "800x600.gif",   "800x1280.gif",
                               "1280x720.gif", "1280x800.gif", "1920x1080.gif", "no.gif"};
    const char *bmp_files[] = {"512x352.bmp", "800x480.bmp", "no.bmp"};
    const char *png_files[] = {"47x48.png", "225x111.png", "241x148.png", "no.png"};

    snprintf(gif_path, sizeof(gif_path), "A:%s%s", base_path, gif_files[gif_index]);
    snprintf(bmp_path, sizeof(bmp_path), "A:%s%s", base_path, bmp_files[bmp_index]);
    snprintf(png_path, sizeof(png_path), "A:%s%s", base_path, png_files[png_index]);
    snprintf(canvas_path, sizeof(canvas_path), "A:%s%s", base_path, "200x300.png");

    lv_disp_drv_init(&disp_drv);

#ifndef USE_SUNXIFB_G2D_ROTATE
    if (rotated != LV_DISP_ROT_NONE) disp_drv.sw_rotate = 1;
#endif

    unsigned int pic_format = 0;
    switch (format_index) {
    case 0:
        pic_format = DRM_FORMAT_ARGB8888;
        break;
    case 1:
        pic_format = DRM_FORMAT_ARGB4444;
        break;
    case 2:
        pic_format = DRM_FORMAT_ARGB1555;
        break;
    case 3:
        pic_format = DRM_FORMAT_RGB565;
        break;
    }

    /*LittlevGL init*/
    lv_init();

    /*Linux frame buffer device init*/
    sunxifb_g2d_init(LV_COLOR_DEPTH);
    sunxifb_mem_init();
    drm_init(pic_format);

    /*A buffer for LittlevGL to draw the screen's content*/
    lv_coord_t width, height;
    uint32_t lcd_dpi;
    drm_get_sizes(&width, &height, &lcd_dpi);

    static lv_color_t *buf;
    buf = (lv_color_t *)sunxifb_mem_alloc(width * height * sizeof(lv_color_t), "lv_drm");

    if (buf == NULL) {
        drm_exit();
        printf("malloc draw buffer fail\n");
        return 0;
    }

    /*Initialize a descriptor for the buffer*/
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, width * height);

    /*Initialize and register a display driver*/
    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = drm_flush;
    disp_drv.hor_res = width;
    disp_drv.ver_res = height;
    disp_drv.rotated = rotated;
    disp_drv.screen_transp = 0;

    lv_disp_drv_register(&disp_drv);

    evdev_init();
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = evdev_read;
    lv_indev_t *evdev_indev = lv_indev_drv_register(&indev_drv);

    lv_test_gif(gif_path);
    lv_test_bmp(bmp_path, base_path);
    lv_test_rect();
    lv_test_png(png_path, base_path);
    lv_test_canvas(canvas_path);

    lv_timer_create(my_timer, 500, NULL);

    /*Handle LitlevGL tasks (tickless mode)*/
    while (1) {
        lv_task_handler();
        usleep(1000);
    }

    return 0;
}

/*Set in lv_conf.h as `LV_TICK_CUSTOM_SYS_TIME_EXPR`*/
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
    uint64_t now_ms;
    now_ms = ((uint64_t)tv_now.tv_sec * 1000000 + (uint64_t)tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}