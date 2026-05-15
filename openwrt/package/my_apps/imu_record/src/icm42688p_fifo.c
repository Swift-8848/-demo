#define _DEFAULT_SOURCE

#include "icm42688p_fifo.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define RD 0x80
#define WHO_AM_I 0x75
#define WHO_VAL 0x47
#define BANK_SEL 0x76
#define FIFO_CONFIG 0x16
#define FIFO_COUNTH 0x2e
#define FIFO_DATA 0x30
#define SIGNAL_PATH_RESET 0x4b
#define INTF_CONFIG0 0x4c
#define PWR_MGMT0 0x4e
#define GYRO_CONFIG0 0x4f
#define ACCEL_CONFIG0 0x50
#define TMST_CONFIG 0x54
#define FIFO_CONFIG1 0x5f
#define FIFO_CONFIG2 0x60
#define FIFO_CONFIG3 0x61
#define FIFO_PKT 16U
#define FRAME 12U

struct regval { uint8_t reg, val; };

struct icm42688p_recorder {
    icm42688p_config_t cfg;
    pthread_t tid;
    volatile int stop;
    icm42688p_stats_t stats;
    int started;
};

static int spi_xfer(int fd, icm42688p_recorder_t *r, const char *tag,
                    uint8_t *tx, uint8_t *rx, size_t len)
{
    struct spi_ioc_transfer tr;
    memset(&tr, 0, sizeof(tr));
    tr.tx_buf = (unsigned long)tx;
    tr.rx_buf = (unsigned long)rx;
    tr.len = len;
    tr.speed_hz = r->cfg.spi_speed_hz;
    tr.bits_per_word = 8;
    if (ioctl(fd, SPI_IOC_MESSAGE(1), &tr) < 0) {
        fprintf(stderr, "%s: SPI_IOC_MESSAGE failed: %s\n", tag, strerror(errno));
        return -1;
    }
    if (r->cfg.verbose) {
        printf("[%s]\n  tx:", tag);
        for (size_t i = 0; i < len; i++) printf(" %02X", tx[i]);
        printf("\n  rx:");
        for (size_t i = 0; i < len; i++) printf(" %02X", rx[i]);
        printf("\n");
    }
    return 0;
}

static int r8(int fd, icm42688p_recorder_t *r, uint8_t reg, uint8_t *val)
{
    uint8_t tx[2] = { reg | RD, 0 }, rx[2] = { 0 };
    char tag[32];
    snprintf(tag, sizeof(tag), "read 0x%02X", reg);
    if (spi_xfer(fd, r, tag, tx, rx, sizeof(tx)) < 0) return -1;
    *val = rx[1];
    return 0;
}

static int rn(int fd, icm42688p_recorder_t *r, uint8_t reg, uint8_t *buf, size_t len)
{
    uint8_t *tx = calloc(len + 1, 1), *rx = calloc(len + 1, 1);
    char tag[32];
    int ret = -1;
    if (!tx || !rx) goto out;
    tx[0] = reg | RD;
    snprintf(tag, sizeof(tag), "burst 0x%02X+%zu", reg, len);
    if (spi_xfer(fd, r, tag, tx, rx, len + 1) == 0) {
        memcpy(buf, rx + 1, len);
        ret = 0;
    }
out:
    free(tx);
    free(rx);
    return ret;
}

static int w8(int fd, icm42688p_recorder_t *r, uint8_t reg, uint8_t val)
{
    uint8_t tx[2] = { reg & ~RD, val }, rx[2] = { 0 };
    char tag[32];
    snprintf(tag, sizeof(tag), "write 0x%02X=0x%02X", reg, val);
    return spi_xfer(fd, r, tag, tx, rx, sizeof(tx));
}

static int write_regs(int fd, icm42688p_recorder_t *r, const struct regval *regs, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (w8(fd, r, regs[i].reg, regs[i].val) < 0) return -1;
    return 0;
}

static int write_all(int fd, const uint8_t *buf, size_t len)
{
    while (len) {
        ssize_t n = write(fd, buf, len);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        buf += n;
        len -= (size_t)n;
    }
    return 0;
}

static uint64_t now_ms(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) < 0) return 0;
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static int write_header(int fd)
{
    uint64_t t = now_ms();
    uint8_t h[8];
    for (int i = 7; i >= 0; i--) h[7 - i] = (uint8_t)(t >> (i * 8));
    return write_all(fd, h, sizeof(h));
}

static int icm_init(int fd, icm42688p_recorder_t *r)
{
    static const struct regval cfg1[] = {
        { FIFO_CONFIG, 0x00 }, { FIFO_CONFIG1, 0x00 },
        { SIGNAL_PATH_RESET, 0x02 }, { INTF_CONFIG0, 0x30 },
        { GYRO_CONFIG0, 0x07 }, { ACCEL_CONFIG0, 0x47 },
        { TMST_CONFIG, 0x23 }, { FIFO_CONFIG2, 0x00 },
        { FIFO_CONFIG3, 0x00 }, { PWR_MGMT0, 0x0f },
    };
    static const struct regval cfg2[] = {
        { SIGNAL_PATH_RESET, 0x02 }, { FIFO_CONFIG1, 0x07 }, { FIFO_CONFIG, 0x40 },
    };
    uint8_t who = 0;
    if (w8(fd, r, BANK_SEL, 0) < 0 || r8(fd, r, WHO_AM_I, &who) < 0 || who != WHO_VAL) {
        fprintf(stderr, "ICM42688P WHO_AM_I failed: 0x%02X\n", who);
        return -1;
    }
    if (write_regs(fd, r, cfg1, sizeof(cfg1) / sizeof(cfg1[0])) < 0) return -1;
    usleep(50000);
    if (write_regs(fd, r, cfg2, sizeof(cfg2) / sizeof(cfg2[0])) < 0) return -1;
    usleep(10000);
    return 0;
}

static size_t copy_frames(const uint8_t *fifo, unsigned int pkts, uint8_t *out,
                          icm42688p_recorder_t *r)
{
    size_t n = 0;
    for (unsigned int i = 0; i < pkts; i++) {
        const uint8_t *p = fifo + (size_t)i * FIFO_PKT;
        uint8_t h = p[0];
        if ((h & 0x80) || (h & 0x10) || (h & 0x60) != 0x60) {
            r->stats.dropped_packets++;
            continue;
        }
        memcpy(out + n, p + 1, FRAME);
        n += FRAME;
    }
    return n;
}

static void *record_thread(void *arg)
{
    icm42688p_recorder_t *r = arg;
    int spi = -1, out = -1;
    uint8_t *fifo = NULL, *frames = NULL;
    uint8_t bits = 8;

    fifo = malloc((size_t)r->cfg.max_packets * FIFO_PKT);
    frames = malloc((size_t)r->cfg.max_packets * FRAME);
    if (!fifo || !frames) goto out;
    spi = open(r->cfg.spi_dev, O_RDWR);
    out = open(r->cfg.out_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (spi < 0 || out < 0) {
        fprintf(stderr, "ICM open failed: %s\n", strerror(errno));
        goto out;
    }
    if (ioctl(spi, SPI_IOC_WR_MODE, &r->cfg.spi_mode) < 0 ||
        ioctl(spi, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0 ||
        ioctl(spi, SPI_IOC_WR_MAX_SPEED_HZ, &r->cfg.spi_speed_hz) < 0 ||
        icm_init(spi, r) < 0 ||
        write_header(out) < 0) {
        goto out;
    }

    while (!r->stop) {
        uint8_t cnt[2];
        uint16_t count;
        unsigned int pkts;
        size_t out_len;

        if (rn(spi, r, FIFO_COUNTH, cnt, sizeof(cnt)) < 0) {
            r->stats.spi_errors++;
            usleep(5000);
            continue;
        }
        count = ((uint16_t)cnt[0] << 8) | cnt[1];
        if (count < r->cfg.batch_packets * FIFO_PKT) {
            unsigned int sleep_us = (r->cfg.batch_packets - count / FIFO_PKT) * 5000U;
            usleep(sleep_us > 20000U ? 20000U : sleep_us);
            continue;
        }
        pkts = count / FIFO_PKT;
        if (pkts > r->cfg.max_packets) pkts = r->cfg.max_packets;
        if (rn(spi, r, FIFO_DATA, fifo, (size_t)pkts * FIFO_PKT) < 0) {
            r->stats.spi_errors++;
            usleep(5000);
            continue;
        }
        out_len = copy_frames(fifo, pkts, frames, r);
        if (out_len && write_all(out, frames, out_len) < 0) break;
        r->stats.frames += out_len / FRAME;
    }

out:
    if (out >= 0) {
        fsync(out);
        close(out);
    }
    if (spi >= 0) close(spi);
    free(fifo);
    free(frames);
    return NULL;
}

int icm42688p_start(const icm42688p_config_t *cfg, icm42688p_recorder_t **rec)
{
    icm42688p_recorder_t *r;
    if (!cfg || !cfg->spi_dev || !cfg->out_file || !rec) return -1;
    r = calloc(1, sizeof(*r));
    if (!r) return -1;
    r->cfg = *cfg;
    if (!r->cfg.spi_speed_hz) r->cfg.spi_speed_hz = 1000000U;
    if (!r->cfg.batch_packets) r->cfg.batch_packets = 4U;
    if (!r->cfg.max_packets) r->cfg.max_packets = 128U;
    if (pthread_create(&r->tid, NULL, record_thread, r) != 0) {
        free(r);
        return -1;
    }
    r->started = 1;
    *rec = r;
    return 0;
}

int icm42688p_stop(icm42688p_recorder_t *r, icm42688p_stats_t *stats)
{
    if (!r) return 0;
    r->stop = 1;
    if (r->started) pthread_join(r->tid, NULL);
    if (stats) *stats = r->stats;
    free(r);
    return 0;
}
