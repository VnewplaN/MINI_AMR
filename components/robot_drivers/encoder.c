#include "encoder.h"
#include "bsp.h"
#include "driver/pulse_cnt.h"
#include "esp_timer.h"

#define ENCODER_RPM_INTERVAL_US 100000

static const encoder_config_t encoder_configs[ENCODER_COUNT] = {
    [ENCODER_RIGHT] = { .encoder_pin = BSP_ENCODER_R },
    [ENCODER_LEFT] = { .encoder_pin = BSP_ENCODER_L },
};

static pcnt_unit_handle_t encoder_units[ENCODER_COUNT];

void encoder_init(void)
{
    pcnt_unit_config_t pcnt_encoder_configs = {
        .high_limit = PCNT_HIGH_LIMIT,
        .low_limit = PCNT_LOW_LIMIT,
        .flags.accum_count = 1,
    };
    pcnt_chan_config_t en_chan_config[ENCODER_COUNT] = {0};
    for(int i = 0; i<ENCODER_COUNT; i++){
        ESP_ERROR_CHECK(pcnt_new_unit(&pcnt_encoder_configs, &encoder_units[i]));  
        en_chan_config[i].edge_gpio_num = encoder_configs[i].encoder_pin;       
        en_chan_config[i].level_gpio_num = -1;       
        pcnt_channel_handle_t pcnt_chan = NULL;
        ESP_ERROR_CHECK(pcnt_new_channel(encoder_units[i], &en_chan_config[i], 
                                        &pcnt_chan));
    
    // increase the counter on rising edge, hold the counter on falling edge
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_chan,
                                    PCNT_CHANNEL_EDGE_ACTION_INCREASE, 
                                    PCNT_CHANNEL_EDGE_ACTION_HOLD));
    
    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(encoder_units[i], PCNT_HIGH_LIMIT));
    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(encoder_units[i], PCNT_LOW_LIMIT));
    ESP_ERROR_CHECK(pcnt_unit_enable(encoder_units[i]));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(encoder_units[i]));
    ESP_ERROR_CHECK(pcnt_unit_start(encoder_units[i]));
    }
}

esp_err_t encoder_read_count(encoder_id_t id, int *count)
{
    return pcnt_unit_get_count(encoder_units[id], count);
}

esp_err_t encoder_read_rpm(encoder_id_t id, float *rpm)
{
    static int64_t last_time_us[ENCODER_COUNT];
    static int last_count[ENCODER_COUNT];
    static float last_rpm[ENCODER_COUNT];

    if ((unsigned int)id >= ENCODER_COUNT || rpm == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (encoder_units[id] == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    int count;
    const esp_err_t err = encoder_read_count(id, &count);
    if (err != ESP_OK) {
        return err;
    }
    const int64_t now_us = esp_timer_get_time();

    if (last_time_us[id] == 0) {
        last_time_us[id] = now_us;
        last_count[id] = count;
        *rpm = 0.0f;
        return ESP_OK;
    }

    const int64_t elapsed_us = now_us - last_time_us[id];
    if (elapsed_us >= ENCODER_RPM_INTERVAL_US) {
        const uint32_t delta_count = (uint32_t)count - (uint32_t)last_count[id];
        const float dt_s = (float)elapsed_us / 1000000.0f;
        last_rpm[id] = delta_count * 60.0f / (BSP_ENCODER_PULSES_PER_WHEEL_REV * dt_s);
        last_count[id] = count;
        last_time_us[id] = now_us;
    }

    *rpm = last_rpm[id];
    return ESP_OK;
}

