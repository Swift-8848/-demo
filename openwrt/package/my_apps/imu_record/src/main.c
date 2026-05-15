#define _DEFAULT_SOURCE

#include "icm42688p_fifo.h"

#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include <linux/gpio.h>
#include <linux/input.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/wait.h>

#define DEF_RECORDER "/mnt/extsd/sample_vi2venc2muxer"
#define DEF_CONF "/mnt/extsd/vi2venc2muxer.conf"
#define DEF_KEY_DEV "/dev/input/event0"
#define DEF_KEY_CODE KEY_RECORD
#define DEF_KEY_GPIOCHIP "/dev/gpiochip1"
#define DEF_KEY_GPIO_LINE 7
#define DEF_OUT_DIR "/mnt/extsd"
#define DEF_SPI_DEV "/dev/spidev1.0"
#define DEF_RECORD_GPIOCHIP "/dev/gpiochip1"
#define DEF_GPIO_LINE 6

static volatile sig_atomic_t g_stop;

struct app_cfg {
    const char *recorder;
    const char *conf;
    int use_input_key;
    const char *key_dev;
    int key_code;
    const char *key_gpiochip;
    unsigned int key_gpio_line;
    const char *out_dir;
    const char *spi_dev;
    const char *gpiochip;
    unsigned int gpio_line;
    int record_gpio_enabled;
    int verbose;
};

struct session {
    pid_t video_pid;
    icm42688p_recorder_t *imu;
    char stem[128];
    char video_file[160];
    char imu_file[160];
    char tmp_conf[160];
    int gpio_fd;
};

static void on_signal(int sig) { (void)sig; g_stop = 1; }

static void usage(const char *p)
{
    printf("Usage: %s -path conf [options]\n", p);
    printf("  -path conf       MPP vi2venc2muxer config, default %s\n", DEF_CONF);
    printf("  -recorder path   recorder binary, default %s\n", DEF_RECORDER);
    printf("  -key-gpiochip dev GPIO chip for PL7 key, default %s\n", DEF_KEY_GPIOCHIP);
    printf("  -key-gpio-line n GPIO line offset for PL7 key, default %u\n", DEF_KEY_GPIO_LINE);
    printf("  -key dev         use linux input event device instead of GPIO, example %s\n", DEF_KEY_DEV);
    printf("  -key-code code   linux input key code when using -key, default KEY_RECORD(%d)\n", DEF_KEY_CODE);
    printf("  -out-dir dir     output dir, default %s\n", DEF_OUT_DIR);
    printf("  -spi dev         ICM42688P SPI dev, default %s\n", DEF_SPI_DEV);
    printf("  -gpiochip dev    GPIO chip for record output indicator, default %s\n", DEF_RECORD_GPIOCHIP);
    printf("  -gpio-line n     GPIO line offset, default PL6 line %u\n", DEF_GPIO_LINE);
    printf("  -v               verbose IMU SPI dump\n");
}

static void make_stem(char *buf, size_t len, const char *dir)
{
    time_t t = time(NULL);
    struct tm tmv;
    if (!localtime_r(&t, &tmv)) {
        snprintf(buf, len, "%s/19700101_000000", dir);
        return;
    }
    snprintf(buf, len, "%s/%04d%02d%02d_%02d%02d%02d", dir,
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
             tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
}

static uint64_t monotonic_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) < 0) return 0;
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static int find_rtc_gpiochip(char *path, size_t len)
{
    DIR *dir = opendir("/sys/class/gpio");
    struct dirent *de;

    if (!dir) return -1;
    while ((de = readdir(dir))) {
        char label_path[PATH_MAX], label[64] = {0};
        FILE *fp;

        if (strncmp(de->d_name, "gpiochip", 8)) continue;
        snprintf(label_path, sizeof(label_path), "/sys/class/gpio/%s/label", de->d_name);
        fp = fopen(label_path, "r");
        if (!fp) continue;
        if (fgets(label, sizeof(label), fp) && strstr(label, "rtc")) {
            snprintf(path, len, "/dev/%s", de->d_name);
            fclose(fp);
            closedir(dir);
            return 0;
        }
        fclose(fp);
    }
    closedir(dir);
    return -1;
}

static int open_record_gpio(const struct app_cfg *cfg, int value)
{
    struct gpiohandle_request req;
    char chip_path[64];
    int chip_fd;

    if (!cfg->record_gpio_enabled) return -1;
    if (cfg->gpiochip) {
        snprintf(chip_path, sizeof(chip_path), "%s", cfg->gpiochip);
    } else if (find_rtc_gpiochip(chip_path, sizeof(chip_path)) < 0) {
        fprintf(stderr, "cannot find rtc gpiochip for PL6\n");
        return -1;
    }

    chip_fd = open(chip_path, O_RDONLY);
    if (chip_fd < 0) {
        fprintf(stderr, "open %s failed: %s\n", chip_path, strerror(errno));
        return -1;
    }

    memset(&req, 0, sizeof(req));
    req.lineoffsets[0] = cfg->gpio_line;
    req.flags = GPIOHANDLE_REQUEST_OUTPUT;
    req.default_values[0] = value ? 1 : 0;
    req.lines = 1;
    snprintf(req.consumer_label, sizeof(req.consumer_label), "imu_record");

    if (ioctl(chip_fd, GPIO_GET_LINEHANDLE_IOCTL, &req) < 0) {
        fprintf(stderr, "request PL6 gpio line %u on %s failed: %s\n",
                cfg->gpio_line, chip_path, strerror(errno));
        close(chip_fd);
        return -1;
    }
    close(chip_fd);
    return req.fd;
}

static int set_record_gpio(int fd, int value)
{
    struct gpiohandle_data data;
    if (fd < 0) return 0;
    memset(&data, 0, sizeof(data));
    data.values[0] = value ? 1 : 0;
    return ioctl(fd, GPIOHANDLE_SET_LINE_VALUES_IOCTL, &data);
}

static int rewrite_video_file(const char *src, const char *dst, const char *video_file)
{
    FILE *in = fopen(src, "r");
    FILE *out = fopen(dst, "w");
    char line[512];
    int replaced = 0;

    if (!in || !out) {
        fprintf(stderr, "open config failed: %s\n", strerror(errno));
        if (in) fclose(in);
        if (out) fclose(out);
        return -1;
    }
    while (fgets(line, sizeof(line), in)) {
        if (!strncmp(line, "video_dst_file", 14)) {
            fprintf(out, "video_dst_file = \"%s\"\n", video_file);
            replaced = 1;
        } else {
            fputs(line, out);
        }
    }
    if (!replaced) fprintf(out, "video_dst_file = \"%s\"\n", video_file);
    fclose(in);
    fclose(out);
    return 0;
}

static pid_t start_video(const char *recorder, const char *conf)
{
    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "fork recorder failed: %s\n", strerror(errno));
        return -1;
    }
    if (pid == 0) {
        execl(recorder, recorder, "-path", conf, NULL);
        fprintf(stderr, "exec %s failed: %s\n", recorder, strerror(errno));
        _exit(127);
    }
    return pid;
}

static int start_session(const struct app_cfg *cfg, struct session *s)
{
    icm42688p_config_t imu_cfg;

    memset(s, 0, sizeof(*s));
    s->video_pid = -1;
    s->gpio_fd = -1;
    make_stem(s->stem, sizeof(s->stem), cfg->out_dir);
    snprintf(s->video_file, sizeof(s->video_file), "%s.mp4", s->stem);
    snprintf(s->imu_file, sizeof(s->imu_file), "%s.imu.bin", s->stem);
    snprintf(s->tmp_conf, sizeof(s->tmp_conf), "/tmp/imu_record_%ld.conf", (long)getpid());

    if (rewrite_video_file(cfg->conf, s->tmp_conf, s->video_file) < 0) return -1;
    memset(&imu_cfg, 0, sizeof(imu_cfg));
    imu_cfg.spi_dev = cfg->spi_dev;
    imu_cfg.out_file = s->imu_file;
    imu_cfg.spi_speed_hz = 1000000U;
    imu_cfg.batch_packets = 4;
    imu_cfg.max_packets = 128;
    imu_cfg.verbose = cfg->verbose;

    if (icm42688p_start(&imu_cfg, &s->imu) < 0) {
        fprintf(stderr, "start ICM42688P recorder failed\n");
        return -1;
    }
    s->video_pid = start_video(cfg->recorder, s->tmp_conf);
    if (s->video_pid < 0) {
        icm42688p_stop(s->imu, NULL);
        s->imu = NULL;
        return -1;
    }
    s->gpio_fd = open_record_gpio(cfg, 0);
    if (s->gpio_fd >= 0) set_record_gpio(s->gpio_fd, 1);
    printf("recording started:\n  video: %s\n  imu:   %s\n", s->video_file, s->imu_file);
    return 0;
}

static void stop_session(const struct app_cfg *cfg, struct session *s)
{
    icm42688p_stats_t st;

    (void)cfg;
    if (s->video_pid > 0) {
        kill(s->video_pid, SIGINT);
        waitpid(s->video_pid, NULL, 0);
        s->video_pid = -1;
    }
    icm42688p_stop(s->imu, &st);
    s->imu = NULL;
    set_record_gpio(s->gpio_fd, 0);
    if (s->gpio_fd >= 0) close(s->gpio_fd);
    s->gpio_fd = -1;
    unlink(s->tmp_conf);
    printf("recording stopped: imu_frames=%llu spi_errors=%llu dropped=%llu\n",
           (unsigned long long)st.frames, (unsigned long long)st.spi_errors,
           (unsigned long long)st.dropped_packets);
}

static int wait_key_press(int fd, int key_code)
{
    struct pollfd pfd = { .fd = fd, .events = POLLIN };
    struct input_event ev;
    int ret = poll(&pfd, 1, 500);

    if (ret < 0 && errno == EINTR) return 0;
    if (ret <= 0) return ret;
    if (!(pfd.revents & POLLIN)) return 0;

    if (read(fd, &ev, sizeof(ev)) == sizeof(ev) &&
        ev.type == EV_KEY && ev.code == key_code && ev.value == 1)
        return 1;
    return 0;
}

static int open_gpio_key(const struct app_cfg *cfg)
{
    struct gpioevent_request req;
    int chip_fd;

    chip_fd = open(cfg->key_gpiochip, O_RDONLY);
    if (chip_fd < 0) {
        fprintf(stderr, "open key gpiochip %s failed: %s\n",
                cfg->key_gpiochip, strerror(errno));
        return -1;
    }

    memset(&req, 0, sizeof(req));
    req.lineoffset = cfg->key_gpio_line;
    req.handleflags = GPIOHANDLE_REQUEST_INPUT;
    req.eventflags = GPIOEVENT_REQUEST_FALLING_EDGE;
    snprintf(req.consumer_label, sizeof(req.consumer_label), "imu_record_key");

    if (ioctl(chip_fd, GPIO_GET_LINEEVENT_IOCTL, &req) < 0) {
        fprintf(stderr, "request key GPIO line %u on %s failed: %s\n",
                cfg->key_gpio_line, cfg->key_gpiochip, strerror(errno));
        close(chip_fd);
        return -1;
    }
    close(chip_fd);
    return req.fd;
}

static int wait_gpio_key_press(int fd)
{
    struct pollfd pfd = { .fd = fd, .events = POLLIN };
    struct gpioevent_data ev;
    int ret = poll(&pfd, 1, 500);

    if (ret < 0 && errno == EINTR) return 0;
    if (ret <= 0) return ret;
    if (!(pfd.revents & POLLIN)) return 0;
    if (read(fd, &ev, sizeof(ev)) == sizeof(ev)) return 1;
    return 0;
}

static int parse_args(int argc, char **argv, struct app_cfg *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->recorder = DEF_RECORDER;
    cfg->conf = DEF_CONF;
    cfg->use_input_key = 0;
    cfg->key_dev = DEF_KEY_DEV;
    cfg->key_code = DEF_KEY_CODE;
    cfg->key_gpiochip = DEF_KEY_GPIOCHIP;
    cfg->key_gpio_line = DEF_KEY_GPIO_LINE;
    cfg->out_dir = DEF_OUT_DIR;
    cfg->spi_dev = DEF_SPI_DEV;
    cfg->gpiochip = DEF_RECORD_GPIOCHIP;
    cfg->gpio_line = DEF_GPIO_LINE;
    cfg->record_gpio_enabled = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-path") && i + 1 < argc) cfg->conf = argv[++i];
        else if (!strcmp(argv[i], "-recorder") && i + 1 < argc) cfg->recorder = argv[++i];
        else if (!strcmp(argv[i], "-key") && i + 1 < argc) {
            cfg->key_dev = argv[++i];
            cfg->use_input_key = 1;
        }
        else if (!strcmp(argv[i], "-key-code") && i + 1 < argc) cfg->key_code = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-key-gpiochip") && i + 1 < argc) cfg->key_gpiochip = argv[++i];
        else if (!strcmp(argv[i], "-key-gpio-line") && i + 1 < argc) cfg->key_gpio_line = (unsigned int)atoi(argv[++i]);
        else if (!strcmp(argv[i], "-out-dir") && i + 1 < argc) cfg->out_dir = argv[++i];
        else if (!strcmp(argv[i], "-spi") && i + 1 < argc) cfg->spi_dev = argv[++i];
        else if (!strcmp(argv[i], "-gpiochip") && i + 1 < argc) {
            cfg->gpiochip = argv[++i];
            cfg->record_gpio_enabled = 1;
        }
        else if (!strcmp(argv[i], "-gpio-line") && i + 1 < argc) {
            cfg->gpio_line = (unsigned int)atoi(argv[++i]);
            cfg->record_gpio_enabled = 1;
        }
        else if (!strcmp(argv[i], "-v")) cfg->verbose = 1;
        else if (!strcmp(argv[i], "-h")) { usage(argv[0]); exit(0); }
        else { usage(argv[0]); return -1; }
    }
    return 0;
}

int main(int argc, char **argv)
{
    struct app_cfg cfg;
    struct session s;
    int key_fd, recording = 0;
    uint64_t last_press_ms = 0;
    struct sigaction sa;

    if (parse_args(argc, argv, &cfg) < 0) return 1;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    if (cfg.use_input_key) {
        key_fd = open(cfg.key_dev, O_RDONLY);
        if (key_fd < 0) {
            fprintf(stderr, "open key device %s failed: %s\n", cfg.key_dev, strerror(errno));
            return 1;
        }
        printf("waiting key code %d on %s; press once to start, press again to stop\n",
               cfg.key_code, cfg.key_dev);
    } else {
        key_fd = open_gpio_key(&cfg);
        if (key_fd < 0) return 1;
        printf("waiting falling edge on %s line %u (PL7 active low); press once to start, press again to stop\n",
               cfg.key_gpiochip, cfg.key_gpio_line);
    }

    while (!g_stop) {
        int ret = cfg.use_input_key ? wait_key_press(key_fd, cfg.key_code) :
                                      wait_gpio_key_press(key_fd);
        if (ret < 0) break;
        if (recording && waitpid(s.video_pid, NULL, WNOHANG) == s.video_pid) {
            s.video_pid = -1;
            stop_session(&cfg, &s);
            recording = 0;
        }
        if (ret == 0) continue;
        {
            uint64_t now = monotonic_ms();
            if (last_press_ms && now - last_press_ms < 300) continue;
            last_press_ms = now;
        }
        if (!recording) {
            if (start_session(&cfg, &s) == 0) recording = 1;
        } else {
            stop_session(&cfg, &s);
            recording = 0;
        }
    }
    if (recording) stop_session(&cfg, &s);
    close(key_fd);
    return 0;
}
