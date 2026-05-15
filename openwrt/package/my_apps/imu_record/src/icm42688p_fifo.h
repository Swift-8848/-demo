#ifndef ICM42688P_FIFO_H
#define ICM42688P_FIFO_H

#include <stdint.h>

typedef struct {
    const char *spi_dev;
    const char *out_file;
    uint32_t spi_speed_hz;
    uint8_t spi_mode;
    unsigned int batch_packets;
    unsigned int max_packets;
    int verbose;
} icm42688p_config_t;

typedef struct {
    uint64_t frames;
    uint64_t spi_errors;
    uint64_t dropped_packets;
} icm42688p_stats_t;

typedef struct icm42688p_recorder icm42688p_recorder_t;

int icm42688p_start(const icm42688p_config_t *cfg, icm42688p_recorder_t **rec);
int icm42688p_stop(icm42688p_recorder_t *rec, icm42688p_stats_t *stats);

#endif
