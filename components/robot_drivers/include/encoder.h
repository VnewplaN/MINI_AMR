/*
 * Single-channel wheel encoders and their GPIO configuration.
 */
#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

#define PCNT_HIGH_LIMIT 30000
#define PCNT_LOW_LIMIT  -30000

typedef enum {
    ENCODER_RIGHT,
    ENCODER_LEFT,
    ENCODER_COUNT
} encoder_id_t;

typedef struct {
    gpio_num_t encoder_pin;
} encoder_config_t;

void encoder_init(void);
esp_err_t encoder_read_count(encoder_id_t id, int *count);
// First call captures the baseline. Updates at intervals of at least 100 ms.
esp_err_t encoder_read_rpm(encoder_id_t id, float *rpm);

#endif
